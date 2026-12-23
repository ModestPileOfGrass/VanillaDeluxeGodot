// Opens the adapter on Windows, with whatever driver it has:
//   WinUSB    winusb.dll, part of Windows
//   libusbK, libusb-win32    libusbK.dll, which those drivers install and which has the same calls
//   the normal HID driver    ReadFile and WriteFile
// Only a device that reports the adapter's own USB id is ever opened.
#include "gc_adapter.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <winusb.h>
#include <usb100.h>

namespace gc {
namespace {

const wchar_t DEVICE_ID[] = L"VID_057E&PID_0337";
// Reads in flight, so the adapter is asked again without a gap. Measured on another project with a 1000 Hz adapter: read one
// report at a time it falls back to 500 per second until it is plugged in again; with 4 reads waiting it stays at 1000.
enum { READS = 4, BUFFER = 256 };

// Overlapped writes: one at a time. A write that is still running after 50 ms is cancelled.
bool finish_write(HANDLE file, OVERLAPPED *ov, DWORD *done) {
    if (WaitForSingleObject(ov->hEvent, 50) != WAIT_OBJECT_0) CancelIoEx(file, ov);
    return GetOverlappedResult(file, ov, done, TRUE) != 0;
}

// Shared by both kinds of link: a ring of overlapped reads.
class RingLink : public Link {
public:
    void *read_event() override { return event_; }

    int take(uint8_t *buffer, int size) override {
        if (lost_) return -1;
        Read &r = reads_[next_];
        if (!r.pending) return start(r) ? 0 : -1;
        DWORD got = 0;
        if (!result(r, &got)) {
            const DWORD e = GetLastError();
            if (e == ERROR_IO_INCOMPLETE) {
                // Nothing yet. Clear the shared event, then look once more so that a report arriving now is not missed.
                ResetEvent(event_);
                if (!result(r, &got)) return GetLastError() == ERROR_IO_INCOMPLETE ? 0 : fail(r);
            } else {
                return fail(r);
            }
        }
        r.pending = false;
        const int n = (int) got < size ? (int) got : size;
        memcpy(buffer, r.data, (size_t) n);
        if (!start(r)) return -1;
        next_ = (next_ + 1) % READS;
        return n;
    }

protected:
    struct Read {
        OVERLAPPED ov;
        uint8_t data[BUFFER];
        bool pending;
    };

    RingLink() { event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr); }
    ~RingLink() override { CloseHandle(event_); }

    virtual bool submit(Read &r, DWORD size) = 0;  // true = running or finished
    virtual bool result(Read &r, DWORD *got) = 0;

    bool start_all(DWORD size) {
        read_size_ = size < BUFFER ? size : (DWORD) BUFFER;
        for (Read &r : reads_)
            if (!start(r)) return false;
        return true;
    }

    // The buffers must stay alive until Windows has finished with them.
    void drain(HANDLE file) {
        CancelIoEx(file, nullptr);
        for (Read &r : reads_) {
            DWORD got;
            for (int i = 0; r.pending && i < 100; i++) {
                if (result(r, &got) || GetLastError() != ERROR_IO_INCOMPLETE) r.pending = false;
                else Sleep(1);
            }
        }
    }

    bool lost_ = false;

private:
    bool start(Read &r) {
        memset(&r.ov, 0, sizeof r.ov);
        r.ov.hEvent = event_;
        r.pending = submit(r, read_size_);
        if (!r.pending) lost_ = true;
        return r.pending;
    }
    int fail(Read &r) {
        r.pending = false;
        const DWORD e = GetLastError();
        // A cancelled or stalled read is started again. Anything else means the device is gone.
        if (e == ERROR_OPERATION_ABORTED || e == ERROR_SEM_TIMEOUT) {
            next_ = (next_ + 1) % READS;
            return start(r) ? 0 : -1;
        }
        lost_ = true;
        return -1;
    }

    HANDLE event_;
    Read reads_[READS] = {};
    int next_ = 0;
    DWORD read_size_ = REPORT_SIZE;
};

// ---------------------------------------------------------------- WinUSB and libusbK
struct UsbApi {
    decltype(&WinUsb_Initialize) initialize;
    decltype(&WinUsb_Free) free;
    decltype(&WinUsb_QueryInterfaceSettings) query_interface;
    decltype(&WinUsb_QueryPipe) query_pipe;
    decltype(&WinUsb_SetPipePolicy) set_policy;
    decltype(&WinUsb_ReadPipe) read;
    decltype(&WinUsb_WritePipe) write;
    decltype(&WinUsb_GetOverlappedResult) result;
    decltype(&WinUsb_AbortPipe) abort;
    decltype(&WinUsb_ResetPipe) reset;
};

bool load_api(const wchar_t *dll, const char *prefix, UsbApi *api) {
    HMODULE m = LoadLibraryExW(dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!m) return false;
    const char *const names[] = {"Initialize", "Free", "QueryInterfaceSettings", "QueryPipe", "SetPipePolicy",
                                 "ReadPipe", "WritePipe", "GetOverlappedResult", "AbortPipe", "ResetPipe"};
    FARPROC *out = (FARPROC *) api;
    for (int i = 0; i < (int) (sizeof names / sizeof *names); i++) {
        char full[64];
        snprintf(full, sizeof full, "%s%s", prefix, names[i]);
        out[i] = GetProcAddress(m, full);
        if (!out[i]) return false;
    }
    return true;  // the DLL stays loaded for the life of the program
}

class UsbLink : public RingLink {
public:
    static UsbLink *open(HANDLE file, const UsbApi &api) {
        UsbLink *l = new UsbLink(file, api);
        if (l->setup()) return l;
        delete l;
        return nullptr;
    }
    ~UsbLink() override {
        if (usb_) {
            if (in_) api_.abort(usb_, in_);
            drain(file_);
            api_.free(usb_);
        }
        CloseHandle(file_);
        CloseHandle(write_event_);
    }
    bool send(const uint8_t *data, int size) override {
        OVERLAPPED ov = {};
        ov.hEvent = write_event_;
        ResetEvent(write_event_);
        DWORD done = 0;
        if (!api_.write(usb_, out_, const_cast<uint8_t *>(data), (ULONG) size, nullptr, &ov) && GetLastError() != ERROR_IO_PENDING)
            return false;
        return finish_write(file_, &ov, &done) && (int) done == size;
    }
    void restart() override {
        api_.abort(usb_, in_);
        api_.reset(usb_, in_);
        api_.reset(usb_, out_);
    }

protected:
    bool submit(Read &r, DWORD size) override {
        return api_.read(usb_, in_, r.data, size, nullptr, &r.ov) || GetLastError() == ERROR_IO_PENDING;
    }
    bool result(Read &r, DWORD *got) override { return api_.result(usb_, &r.ov, got, FALSE) != 0; }

private:
    UsbLink(HANDLE file, const UsbApi &api) : file_(file), api_(api) { write_event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr); }

    bool setup() {
        if (!api_.initialize(file_, &usb_)) {
            usb_ = nullptr;
            return false;
        }
        USB_INTERFACE_DESCRIPTOR d;
        if (!api_.query_interface(usb_, 0, &d)) return false;
        // The pipe numbers differ between brands, so they are read from the device.
        ULONG packet = REPORT_SIZE;
        for (UCHAR i = 0; i < d.bNumEndpoints; i++) {
            WINUSB_PIPE_INFORMATION p;
            if (!api_.query_pipe(usb_, 0, i, &p) || p.PipeType != UsbdPipeTypeInterrupt) continue;
            if (USB_ENDPOINT_DIRECTION_IN(p.PipeId)) {
                if (!in_) {
                    in_ = p.PipeId;
                    packet = p.MaximumPacketSize;
                }
            } else if (!out_) {
                out_ = p.PipeId;
            }
        }
        if (!in_ || !out_ || packet < REPORT_SIZE) return false;
        UCHAR on = 1;
        api_.set_policy(usb_, in_, RAW_IO, sizeof on, &on);  // lets both reads wait at the device at the same time
        api_.set_policy(usb_, in_, AUTO_CLEAR_STALL, sizeof on, &on);
        return start_all(packet);
    }

    HANDLE file_, write_event_;
    UsbApi api_;
    WINUSB_INTERFACE_HANDLE usb_ = nullptr;
    UCHAR in_ = 0, out_ = 0;
};

// ---------------------------------------------------------------- HID
class HidLink : public RingLink {
public:
    static HidLink *open(HANDLE file) {
        HidLink *l = new HidLink(file);
        if (l->setup()) return l;
        delete l;
        return nullptr;
    }
    ~HidLink() override {
        drain(file_);
        CloseHandle(file_);
        CloseHandle(write_event_);
    }
    // The report id is the command byte itself, so the bytes are the same as over WinUSB. Windows wants them padded to
    // the longest output report the device declares.
    bool send(const uint8_t *data, int size) override {
        uint8_t padded[BUFFER] = {};
        memcpy(padded, data, (size_t) size);
        OVERLAPPED ov = {};
        ov.hEvent = write_event_;
        ResetEvent(write_event_);
        DWORD done = 0;
        const DWORD full = out_size_ > (DWORD) size ? out_size_ : (DWORD) size;
        if (!WriteFile(file_, padded, full, nullptr, &ov) && GetLastError() != ERROR_IO_PENDING) return false;
        return finish_write(file_, &ov, &done);
    }
    void restart() override {}

protected:
    bool submit(Read &r, DWORD size) override {
        return ReadFile(file_, r.data, size, nullptr, &r.ov) || GetLastError() == ERROR_IO_PENDING;
    }
    bool result(Read &r, DWORD *got) override { return GetOverlappedResult(file_, &r.ov, got, FALSE) != 0; }

private:
    explicit HidLink(HANDLE file) : file_(file) { write_event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr); }

    bool setup() {
        PHIDP_PREPARSED_DATA data = nullptr;
        if (!HidD_GetPreparsedData(file_, &data)) return false;
        HIDP_CAPS caps = {};
        const bool ok = HidP_GetCaps(data, &caps) == HIDP_STATUS_SUCCESS;
        HidD_FreePreparsedData(data);
        if (!ok || caps.InputReportByteLength < REPORT_SIZE || caps.OutputReportByteLength > BUFFER) return false;
        out_size_ = caps.OutputReportByteLength;
        HidD_SetNumInputBuffers(file_, READS);  // keep only the newest reports
        return start_all(caps.InputReportByteLength);
    }

    HANDLE file_, write_event_;
    DWORD out_size_ = 0;
};

// ---------------------------------------------------------------- finding the device
bool contains_id(const wchar_t *text) {
    for (; *text; text++)
        if (_wcsnicmp(text, DEVICE_ID, (sizeof DEVICE_ID / sizeof *DEVICE_ID) - 1) == 0) return true;
    return false;
}

// Opens the first interface of the adapter with this interface id. HID and USB paths both contain the USB id.
HANDLE open_interface(const GUID &guid, bool *present, DWORD *error) {
    HDEVINFO set = SetupDiGetClassDevsW(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return set;
    HANDLE file = INVALID_HANDLE_VALUE;
    SP_DEVICE_INTERFACE_DATA itf = {};
    itf.cbSize = sizeof itf;
    for (DWORD i = 0; file == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(set, nullptr, &guid, i, &itf); i++) {
        union {
            SP_DEVICE_INTERFACE_DETAIL_DATA_W d;
            uint8_t bytes[1024];
        } detail;
        detail.d.cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(set, &itf, &detail.d, sizeof detail, nullptr, nullptr)) continue;
        if (!contains_id(detail.d.DevicePath)) continue;
        *present = true;
        file = CreateFileW(detail.d.DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        if (file == INVALID_HANDLE_VALUE) *error = GetLastError();
    }
    SetupDiDestroyDeviceInfoList(set);
    return file;
}

struct Found {
    bool present;
    bool has_guid;
    GUID guid;              // the interface id the driver was installed with
    wchar_t service[64];    // name of the driver
};

Found find_device() {
    Found f = {};
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) return f;
    SP_DEVINFO_DATA dev = {};
    dev.cbSize = sizeof dev;
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &dev); i++) {
        wchar_t id[256];
        if (!SetupDiGetDeviceInstanceIdW(set, &dev, id, 256, nullptr) || !contains_id(id)) continue;
        f.present = true;
        memset(f.service, 0, sizeof f.service);
        SetupDiGetDeviceRegistryPropertyW(set, &dev, SPDRP_SERVICE, nullptr, (BYTE *) f.service, sizeof f.service - 2, nullptr);
        if (_wcsicmp(f.service, L"usbccgp") == 0) continue;  // a device with several parts: look at the parts instead
        HKEY key = SetupDiOpenDevRegKey(set, &dev, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
        if (key != INVALID_HANDLE_VALUE) {
            const wchar_t *const names[] = {L"DeviceInterfaceGUIDs", L"DeviceInterfaceGUID"};
            for (const wchar_t *name : names) {
                wchar_t text[128] = {};
                DWORD size = sizeof text - 2, type = 0;
                if (RegQueryValueExW(key, name, nullptr, &type, (BYTE *) text, &size) != ERROR_SUCCESS) continue;
                if (SUCCEEDED(IIDFromString(text, &f.guid))) {
                    f.has_guid = true;
                    break;
                }
            }
            RegCloseKey(key);
        }
        break;
    }
    SetupDiDestroyDeviceInfoList(set);
    return f;
}

bool in_use(DWORD error) { return error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION; }

}  // namespace

Link *open_usb(State *state) {
    *state = SEARCHING;
    const Found f = find_device();
    if (!f.present) return nullptr;
    *state = NO_DRIVER;
    bool present = false;
    DWORD error = 0;

    if (_wcsicmp(f.service, L"HidUsb") == 0) {
        GUID hid;
        HidD_GetHidGuid(&hid);
        HANDLE file = open_interface(hid, &present, &error);
        if (file != INVALID_HANDLE_VALUE) return HidLink::open(file);
        if (in_use(error)) *state = BUSY;
        return nullptr;
    }

    static UsbApi winusb, libusbk;
    static int have_winusb = -1, have_libusbk = -1;  // -1 = not tried yet; only the service thread comes here
    const bool is_winusb = _wcsicmp(f.service, L"WinUSB") == 0;
    int &have = is_winusb ? have_winusb : have_libusbk;
    UsbApi &api = is_winusb ? winusb : libusbk;
    if (have < 0) have = is_winusb ? load_api(L"winusb.dll", "WinUsb_", &api) : load_api(L"libusbK.dll", "UsbK_", &api);
    if (!have) return nullptr;

    HANDLE file = INVALID_HANDLE_VALUE;
    if (f.has_guid) file = open_interface(f.guid, &present, &error);
    if (file == INVALID_HANDLE_VALUE && !in_use(error)) {
        // Every USB device also has this general interface.
        static const GUID usb_device = {0xa5dcbf10, 0x6530, 0x11d2, {0x90, 0x1f, 0x00, 0xc0, 0x4f, 0xb9, 0x51, 0xed}};
        file = open_interface(usb_device, &present, &error);
    }
    if (file == INVALID_HANDLE_VALUE) {
        if (in_use(error)) *state = BUSY;
        return nullptr;
    }
    Link *link = UsbLink::open(file, api);
    if (!link) *state = BUSY;  // the device opened but its interface is taken
    return link;
}

}  // namespace gc
