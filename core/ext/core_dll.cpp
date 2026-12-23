// The only file of nsmb_game.dll that is not in core.lib. Its exports are listed in core.def.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
