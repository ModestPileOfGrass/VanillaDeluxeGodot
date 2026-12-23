// See snd_out.h. Windows: WASAPI in shared mode, driven by the sound card's events.
//
// The device lives on its own thread. When it goes away or the default device changes, the thread opens the new one.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <initguid.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <stdlib.h>
#include <string.h>
#include "snd_out.h"

template <typename T> static void drop(T *&p) {
    if (p) p->Release();
    p = nullptr;
}

static SndOutQueue sQueue;
static HANDLE sThread, sQuit, sEvent;
static volatile LONG sChanged;  // the default device is another one now
static wchar_t sName[128];
static SRWLOCK sLock = SRWLOCK_INIT;  // guards the numbers below
static float sPeriodMs, sDeviceMs;
static int sRate;
static unsigned sOpened;

// Told by Windows on one of its threads.
struct Watcher : IMMNotificationClient {
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }  // static, never deleted
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override {
        *out = id == __uuidof(IUnknown) || id == __uuidof(IMMNotificationClient) ? this : nullptr;
        return *out ? S_OK : E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR) override {
        if (flow == eRender && role == eConsole) InterlockedExchange(&sChanged, 1);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { return S_OK; }
};
static Watcher sWatcher;

struct Device {
    IAudioClient *client = nullptr;
    IAudioRenderClient *render = nullptr;
    WAVEFORMATEX *format = nullptr;
    UINT32 size = 0, period = 0, queue = 0;  // frames: whole buffer, one event, how much we keep in it
    bool floats = false;

    bool open(IMMDeviceEnumerator *all);
    bool open_with_period(void);
    void close(void);
    bool feed(void);
};

static IMMDevice *find_device(IMMDeviceEnumerator *all) {
    IMMDevice *device = nullptr;
    if (!sName[0]) {
        all->GetDefaultAudioEndpoint(eRender, eConsole, &device);
        return device;
    }
    IMMDeviceCollection *list = nullptr;
    UINT count = 0;
    if (FAILED(all->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &list))) return nullptr;
    list->GetCount(&count);
    for (UINT i = 0; i < count && !device; i++) {
        IPropertyStore *props = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);
        if (FAILED(list->Item(i, &device))) continue;
        const bool match = SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props)) &&
                           SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &name)) && name.vt == VT_LPWSTR &&
                           wcsstr(name.pwszVal, sName);
        PropVariantClear(&name);
        drop(props);
        if (!match) drop(device);
    }
    drop(list);
    return device;
}

// Windows 10 and later can run the sound engine in smaller pieces than 10 ms when the driver allows it.
bool Device::open_with_period(void) {
    IAudioClient3 *three = nullptr;
    if (FAILED(client->QueryInterface(__uuidof(IAudioClient3), (void **) &three))) return false;
    UINT32 normal = 0, unit = 0, least = 0, most = 0;
    bool ok = SUCCEEDED(three->GetSharedModeEnginePeriod(format, &normal, &unit, &least, &most)) && least > 0;
    if (ok) {
        // Below 3 ms a normal program is woken up too late too often.
        period = least;
        while (period * 1000 < format->nSamplesPerSec * 3 && period + unit <= most && unit > 0) period += unit;
        ok = SUCCEEDED(three->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK, period, format, nullptr));
    }
    three->Release();
    return ok;
}

bool Device::open(IMMDeviceEnumerator *all) {
    IMMDevice *device = find_device(all);
    if (!device) return false;
    bool ok = SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **) &client)) &&
              SUCCEEDED(client->GetMixFormat(&format));
    if (ok && !open_with_period()) {
        // A client whose start failed cannot be used again.
        drop(client);
        REFERENCE_TIME normal = 0;
        ok = SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **) &client)) &&
             SUCCEEDED(client->GetDevicePeriod(&normal, nullptr)) &&
             SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, format, nullptr));
        period = (UINT32) (normal * format->nSamplesPerSec / 10000000);
    }
    drop(device);
    if (!ok) return false;
    const WORD bits = format->wBitsPerSample;
    WORD tag = format->wFormatTag;
    if (tag == WAVE_FORMAT_EXTENSIBLE) tag = (WORD) ((WAVEFORMATEXTENSIBLE *) format)->SubFormat.Data1;
    floats = tag == WAVE_FORMAT_IEEE_FLOAT && bits == 32;
    if (!floats && !(tag == WAVE_FORMAT_PCM && bits == 16)) return false;  // the mix format is float on every Windows we know
    BYTE *data;
    REFERENCE_TIME behind = 0;
    if (FAILED(client->GetBufferSize(&size)) || FAILED(client->SetEventHandle(sEvent)) ||
        FAILED(client->GetService(__uuidof(IAudioRenderClient), (void **) &render)) || period == 0)
        return false;
    // One period is played while we sleep. With short periods a second one covers a late wake-up.
    queue = period * 1000 >= format->nSamplesPerSec * 6 ? period : period * 2;
    if (queue > size) queue = size;
    if (FAILED(render->GetBuffer(queue, &data)) || FAILED(render->ReleaseBuffer(queue, AUDCLNT_BUFFERFLAGS_SILENT))) return false;
    client->GetStreamLatency(&behind);
    sQueue.reset(format->nSamplesPerSec);
    AcquireSRWLockExclusive(&sLock);
    sRate = (int) format->nSamplesPerSec;
    sPeriodMs = period * 1000.0f / sRate;
    sDeviceMs = queue * 1000.0f / sRate + behind / 10000.0f;
    sOpened++;
    ReleaseSRWLockExclusive(&sLock);
    return SUCCEEDED(client->Start());
}

void Device::close(void) {
    if (client) client->Stop();
    drop(render);
    drop(client);
    CoTaskMemFree(format);
    format = nullptr;
    AcquireSRWLockExclusive(&sLock);
    sRate = 0;
    ReleaseSRWLockExclusive(&sLock);
}

// After an event: fills the buffer up to our mark. False when the device is gone.
bool Device::feed(void) {
    UINT32 waiting = 0;
    if (FAILED(client->GetCurrentPadding(&waiting))) return false;
    if (waiting >= queue) return true;
    UINT32 count = queue - waiting;
    BYTE *data;
    if (FAILED(render->GetBuffer(count, &data))) return false;
    const int channels = format->nChannels;
    float part[256][2];
    for (UINT32 at = 0; at < count;) {
        const int n = (int) (count - at < 256 ? count - at : 256);
        sQueue.pull(part, n);
        for (int i = 0; i < n; i++, at++) {
            if (floats) {
                float *to = (float *) data + (size_t) at * channels;
                for (int c = 0; c < channels; c++) to[c] = c < 2 ? part[i][c] : 0;
                if (channels == 1) to[0] = (part[i][0] + part[i][1]) * 0.5f;
            } else {
                int16_t *to = (int16_t *) data + (size_t) at * channels;
                for (int c = 0; c < channels; c++) {
                    const float v = c < 2 ? part[i][c] * 32767.0f : 0;
                    to[c] = (int16_t) (v > 32767 ? 32767 : v < -32768 ? -32768 : v);
                }
            }
        }
    }
    return SUCCEEDED(render->ReleaseBuffer(count, 0));
}

static DWORD WINAPI run(void *) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    HMODULE avrt = LoadLibraryW(L"avrt.dll");
    typedef HANDLE(WINAPI * Raise)(LPCWSTR, LPDWORD);
    DWORD index = 0;
    if (Raise raise = avrt ? (Raise) (void *) GetProcAddress(avrt, "AvSetMmThreadCharacteristicsW") : nullptr) raise(L"Pro Audio", &index);
    IMMDeviceEnumerator *all = nullptr;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void **) &all);
    if (all) all->RegisterEndpointNotificationCallback(&sWatcher);
    HANDLE wait[2] = {sQuit, sEvent};
    while (all) {
        Device device;
        InterlockedExchange(&sChanged, 0);
        bool ok = device.open(all);
        while (ok) {
            const DWORD why = WaitForMultipleObjects(2, wait, FALSE, 1000);
            if (why == WAIT_OBJECT_0) break;
            // No event for a second: the driver hangs or the device went to sleep. Opening it again helps.
            ok = why == WAIT_OBJECT_0 + 1 && device.feed() && !(sChanged && !sName[0]);
        }
        device.close();
        if (WaitForSingleObject(sQuit, ok ? 0 : sChanged ? 20 : 300) == WAIT_OBJECT_0) break;
    }
    if (all) all->UnregisterEndpointNotificationCallback(&sWatcher);
    drop(all);
    CoUninitialize();
    return 0;
}

int snd_out_open(const wchar_t *name) {
    if (GetEnvironmentVariableW(L"VD_MUTE", nullptr, 0)) return 1;
    snd_out_close();
    sName[0] = 0;
    if (name) wcsncpy_s(sName, name, _TRUNCATE);
    sQuit = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    sEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    sThread = CreateThread(nullptr, 0, run, nullptr, 0, nullptr);
    if (sThread) return 0;
    snd_out_close();
    return 2;
}

void snd_out_close(void) {
    if (sThread) {
        SetEvent(sQuit);
        WaitForSingleObject(sThread, 3000);
        CloseHandle(sThread);
    }
    if (sQuit) CloseHandle(sQuit);
    if (sEvent) CloseHandle(sEvent);
    sThread = sQuit = sEvent = nullptr;
}

void snd_out_push(const int16_t (*frames)[2], int count) { sQueue.push(frames, count); }
void snd_out_volume(float volume) { sQueue.set_volume(volume < 0 ? 0 : volume > 1 ? 1 : volume); }

void snd_out_get_stats(SndOutStats *out) {
    sQueue.get_stats(out);
    AcquireSRWLockExclusive(&sLock);
    out->rate = sRate;
    out->period_ms = sPeriodMs;
    out->device_ms = sDeviceMs;
    out->opened = sOpened;
    ReleaseSRWLockExclusive(&sLock);
}
