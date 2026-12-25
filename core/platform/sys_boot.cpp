// Start-up and the frame loop.
#include "platform.h"
#include "coop.h"
#include "state.h"
#include "types.h"
#include "registers.h"
#include "wireless_system_commands.h"

int game_main(void);  // the game's main(), renamed by build.py
extern "C" {
void NopBeforeRunInitFunction(void);
void *memset(void *dst, int value, __SIZE_TYPE__ size);
extern u8 gMenuCommonArchiveMemory[0xb99c], gMessageCommonArchiveMemory[0x4dd4], gSoundArchiveMemory[0x1d20];
void MIi_UncompressBackward(u8 *end);
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
}
void RunInitFunctionByIndex(void);

// Three blocks of read-only data that the source refers to but does not contain. hw_boot takes them from the ROM.
u8 gMenuCommonArchiveMemory[0xb99c];
u8 gMessageCommonArchiveMemory[0x4dd4];
u8 gSoundArchiveMemory[0x1d20];
// The free main memory of the DS: 0x021901e0 to 0x023e0000.
extern "C" {
// 0x24fe20 bytes on the DS. The game gets 384 KB more in every mode: two players with all they wake up did not fit into every level,
// and nothing should be missing for want of memory. No rule of the game reads how much is free.
alignas(32) u8 hw_main_arena[0x2afe20];
}

uint32_t hw_frame;
uint32_t hw_screen[2][192][256];
int hw_top_is_main;
int hw_no_draw;
int hw_line;

extern "C" {
uint32_t hw_screen3d[192][256];  // the 3D picture of this frame, an output like hw_screen
}
static BOOL sBooted;
static BOOL sRestart;
static u32 sTickExtra;

enum { LINES = 263, IRQ_VBLANK = 1, IRQ_HBLANK = 2, IRQ_VCOUNT = 4 };

// ---------------------------------------------------------------- time
// 355 dots of 6 bus cycles in a line, 263 lines in a picture, one tick = 64 bus cycles. The game's own work takes no
// time, so every call moves the tick on by one: loops that wait for a tick end.
extern "C" uint64_t hw_ticks(void) {
    u64 lines = (u64) hw_frame * LINES + (hw_line >= 192 ? hw_line - 192 : hw_line + LINES - 192);
    return lines * (355 * 6) / 64 + sTickExtra++;
}

// ---------------------------------------------------------------- start
static u32 rom_word(u32 offset) { return *(const u32 *) (hw_rom + offset); }

extern "C" BOOL romdata_load(const u8 *main, u32 base, u32 size);  // sys_romdata.cpp
static BOOL load_program_data(void) {
    u32 offset = rom_word(0x20), size = rom_word(0x2c), base = rom_word(0x28);
    if (offset + size > hw_rom_size || size < 0x4000) return FALSE;
    u8 *image = (u8 *) malloc(0x100000);
    if (image == NULL) return FALSE;
    memset(image, 0, 0x100000);
    hw_rom_read(offset, image, size);
    u32 packedEnd = *(u32 *) (image + 0xb48 + 0x14);  // module parameters
    if (packedEnd != 0) MIi_UncompressBackward(image + (packedEnd - base));
    // The first block of the list is the one for the fast memory at 0x01ff8000, which is also at 0.
    u32 list = *(u32 *) (image + 0xb48), first = *(u32 *) (image + 0xb48 + 8);
    memset(hw_low_memory, 0, sizeof hw_low_memory);
    if (list - base + 12 <= 0x100000 && first - base < 0x100000) {
        const u32 *block = (const u32 *) (image + (list - base));
        for (u32 i = 0; block[0] == 0x01ff8000 && i < block[1] && i < 0x8000; i++) hw_low_memory[i] = image[first - base + i];
    }
    for (u32 i = 0; i < sizeof gMenuCommonArchiveMemory; i++) gMenuCommonArchiveMemory[i] = image[0x26ce0 + i];
    for (u32 i = 0; i < sizeof gMessageCommonArchiveMemory; i++) gMessageCommonArchiveMemory[i] = image[0x3267c + i];
    for (u32 i = 0; i < sizeof gSoundArchiveMemory; i++) gSoundArchiveMemory[i] = image[0x37450 + i];
    const BOOL good = romdata_load(image, base, 0x100000);
    free(image);
    return good;
}

// What the DS firmware leaves in shared memory before a game starts.
static void fill_shared_memory(void) {
    OSSystemWork *w = SYSTEM_WORK_PTR;
    w->mUnk_000 = 0x00000fc2;  // card id. GUESS: any value works, it is only compared with itself
    w->mUnk_010 = 0x5835;
    w->mWmBootBuf.mBootType = 1;  // started from the card
    hw_rom_read(0, &w->mRomHeader, 0x160);
    NvramUserInfo *u = &w->mNvramUserInfo;
    u->mUnk_00[0] = 5;
    u->mFavoriteColor = 0;
    u->mBirthdayMonth = 1;
    u->mBirthdayDay = 1;
    static const char name[] = "Mario";
    for (u32 i = 0; i < sizeof name - 1; i++) u->mNickName[i * 2] = name[i];
    u->mNickNameLength = sizeof name - 1;
    // Touch calibration: 16 steps per pixel, see write_touch in sys_services.cpp.
    u->mRawX1 = 0x200;
    u->mRawY1 = 0x200;
    u->mDx1 = 0x20;
    u->mDy1 = 0x20;
    u->mRawX2 = 0xe00;
    u->mRawY2 = 0xa00;
    u->mDx2 = 0xe0;
    u->mDy2 = 0xa0;
    u->mOption = 1;  // English
    static const u8 mac[6] = {0x00, 0x09, 0xbf, 0x01, 0x02, 0x03};
    for (u32 i = 0; i < 6; i++) u->mMacAddress[i] = mac[i];
}

// The program entry of the original: set-up, static constructors, main.
static void game_entry(void *unused) {
    NopBeforeRunInitFunction();
    RunInitFunctionByIndex();
    overlay_run_constructors(-1);
    game_main();
    hw_panic("main() returned");
}

extern "C" int hw_boot(const uint8_t *rom, uint32_t rom_size) {
    if (rom == NULL || rom_size < 0x8000) return 1;
    hw_rom = rom;
    hw_rom_size = rom_size;
    if (rom_word(0xc) != 0x45443241) return 2;  // "A2DE"
    host_reserve_hardware_range();
    overlays_boot();
    if (!load_program_data()) return 3;
    memset(hw_io, 0, sizeof hw_io);
    memset(hw_pal, 0, sizeof hw_pal);
    memset(hw_vram, 0, sizeof hw_vram);
    vram_reset();
    dma_reset();
    hw_idle_yields = 0;
    memset(hw_shared, 0, sizeof hw_shared);
    memset(hw_main_arena, 0, sizeof hw_main_arena);
    for (u32 i = 0; i < sizeof hw_oam; i += 4) *(u32 *) (hw_oam + i) = 0x200;
    if (!hw_save_ready) hw_save_set(NULL, 0);  // a new chip
    fill_shared_memory();
    reg_PAD_KEYINPUT = 0x3ff;
    SYSTEM_WORK_PTR->mButtonXY = 0x2c00;
    reg_OS_PAUSE = 1;
    hw_frame = 0;
    hw_line = 192;
    sTickExtra = 0;
    sRestart = FALSE;
    hw_g3_write(0x600, 0x04000000);
    gfx3d_reset();
    draw3d_connect();
    host_install_division_fix();
    host_fibers_begin();
    services_reset();
    start_reset();
    coop_start(NULL);  // one player, until the host says otherwise
    game_start(game_entry);
    sBooted = TRUE;
    return 0;
}

// ---------------------------------------------------------------- restart
// The game restarts the console when it changes between the main game and the minigames: they are two programs in one.
// Which one comes next is a number in the shared memory (SYSTEM_WORK_PTR->mUnk_020), read by main(). As on the DS, the
// program is loaded again, and the hardware, the shared memory and the pictures stay as they are.
extern "C" void game_restart(void) {
    if (!start_takes_reset()) sRestart = TRUE;
    for (;;) hw_wait_vblank();
}

extern "C" int core_wants_restart(void) { return sRestart; }

extern "C" void core_restart(void) {
    if (!sRestart) return;
    sRestart = FALSE;
    overlays_boot();
    memset(hw_main_arena, 0, sizeof hw_main_arena);
    // OSi_DoBoot clears these two blocks and keeps one word.
    u32 kept = *(u32 *) (hw_shared + 0xd9c);
    memset(hw_shared + 0xd80, 0, 0x80);
    *(u32 *) (hw_shared + 0xd9c) = kept;
    memset(hw_shared + 0xf80, 0, 0x80);
    reg_OS_IME = 0;
    services_reset();
    game_start(game_entry);
    game_run();  // start-up, until the game waits for the first time
}

// ---------------------------------------------------------------- one picture
static void begin_line(int line) {
    hw_line = line;
    reg_GX_VCOUNT = line;
    u16 stat = reg_GX_DISPSTAT & ~7;
    if (line >= 192 && line < 262) stat |= 1;
    s32 match = (stat >> 8) | (stat & 0x80) << 1;
    if (match == line) stat |= 4;
    reg_GX_DISPSTAT = stat;
    if ((stat & 4) != 0 && (stat & 0x20) != 0) hw_irq(IRQ_VCOUNT);
}

static void end_line(void) {
    if (hw_line < 192) dma_on_hblank();
    reg_GX_DISPSTAT |= 2;
    if ((reg_GX_DISPSTAT & 0x10) != 0) hw_irq(IRQ_HBLANK);
}

extern "C" void wide_frame_done(int pictures);  // sys_wide.cpp

// A picture starts at the vertical blank: the game sees the new input, does its work and sleeps again. Then the lines
// of the blank and the 192 visible lines follow, with the game's line interrupts in between.
extern "C" int wide_wanted;  // wide.h
struct HwStepArgs { uint32_t pad_bits; int touch_x, touch_y; };
static void hw_step_inner(void *context) {
    const HwStepArgs &args = *(const HwStepArgs *) context;
    uint32_t pad_bits = args.pad_bits;
    const int touch_x = args.touch_x, touch_y = args.touch_y;
    if (!sBooted) return;
    if (sRestart && !state_is_open()) core_restart();
    if (hw_frame == 0) game_run();  // start-up, until the game waits for the first time
    start_options(pad_bits);
    pad_bits &= 0xffff;
    hw_frame++;
    begin_line(192);
    services_frame(pad_bits, touch_x, touch_y);
    gfx3d_vblank();
    dma_on_vblank();
    SYSTEM_WORK_PTR->mVblankCount++;
    if ((reg_GX_DISPSTAT & 8) != 0) irq_raise(IRQ_VBLANK);
    game_run();
    hw_top_is_main = reg_GX_POWCNT >> 15 & 1;
    for (s32 i = snd_ticks_this_frame(); i > 0; i--) snd_tick();
    end_line();
    for (s32 line = 193; line < LINES; line++) {
        begin_line(line);
        end_line();
    }
    // A picture that goes into video memory is part of the game: 3D on both screens shows the one of the step before.
    BOOL draw = !hw_no_draw || (reg_GX_DISPCAPCNT & 0x80000000) != 0;
    BOOL lists = wide_wanted >= 256;  // the lists of wide.h need the registers of every line, also without a picture
    BOOL has3d = (reg_GX_DISPCNT & 8) != 0 || (reg_GX_DISPCAPCNT & 0x80000000) != 0;
    if (draw || lists) gfx2d_frame_begin();
    if (draw) {
        if (has3d) gfx3d_render(&hw_screen3d[0][0], 1);
    }
    for (s32 line = 0; line < 192; line++) {
        begin_line(line);
        if (draw) {
            gfx2d_line(0, line, has3d ? hw_screen3d[line] : NULL, hw_screen[0][line]);
            gfx2d_line(1, line, NULL, hw_screen[1][line]);
        } else if (lists) {
            for (s32 engine = 0; engine < 2; engine++) gfx2d_line(engine, line, NULL, NULL);
        }
        end_line();
    }
    if (draw || lists) gfx2d_frame_end();
    wide_frame_done(!hw_no_draw);
}

extern "C" void hw_step(uint32_t pad_bits, int touch_x, int touch_y) {
    HwStepArgs args = {pad_bits, touch_x, touch_y};
#ifdef __wasm__
    host_run(hw_step_inner, &args);
#else
    hw_step_inner(&args);
#endif
}

extern "C" int game_is_booted(void) { return sBooted; }

extern "C" void hw_shutdown(void) {
    if (!sBooted) return;
    game_shutdown();
    gfx3d_shutdown();
    host_fibers_end();
    sBooted = FALSE;
}
