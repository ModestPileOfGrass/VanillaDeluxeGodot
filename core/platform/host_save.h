// Reads save memory without running the game: file summaries for a menu, and import of save files made elsewhere.
// Plain C interface without pointers inside, so the 64-bit side can compile host_save.cpp, too.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { SAVE_BYTES = 0x2000 };  // the save chip: 8 KB
enum { SAVE_EMPTY = 0, SAVE_USED = 1, SAVE_DAMAGED = 2 };

// What the original file menu shows, and a little more.
typedef struct SaveSummary {
    int state;           // SAVE_*. The other fields are only filled for SAVE_USED
    int world;           // 0..7
    int lives, coins, score;
    int star_coins;      // the number the file menu shows: collected minus spent
    int star_coins_all;  // collected
    int power;           // 0 small, 1 big, 2 fire, 3 mega, 4 mini, 5 shell
    int finished;        // 1 = the last boss is beaten (first star of the file)
    int all_levels;      // 1 = second star
    int complete;        // 1 = third star
} SaveSummary;

// file: 0..2. save: the 8 KB of hw_save_get(), or a .sav file after save_import(). Returns out->state.
int save_summary(const uint8_t *save, uint32_t size, int file, SaveSummary *out);

// Takes the 8 KB out of a save file of a flash card or an emulator: .sav (with or without padding), .dsv, .duc, and the
// two NO$GBA forms. Returns 0 = ok, 1 = not a save file of this game (out is not touched).
int save_import(const uint8_t *data, uint32_t size, uint8_t out[SAVE_BYTES]);

// One file as short text (SaveVault.file_text): each zero is followed by the length of its run, then base64 with - and _.
// Puts it into a save chip as this file, in both halves. 0 = ok, 1 = not a file (save is not touched).
enum { SAVE_TEXT = 1200 };
int save_put_file(uint8_t save[SAVE_BYTES], int file, const char *text);

#ifdef __cplusplus
}
#endif
