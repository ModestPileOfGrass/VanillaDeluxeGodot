// Inside nsmb_ngx only: what vk_hook.h does not show to others.
#pragma once
#include "../vk_hook.h"
void ngx_folders(const wchar_t *library_folder, const wchar_t *data);  // before the first question
void ngx_begin(void);                                                  // on a thread: starting can take seconds
bool ngx_starting(void);
void ngx_shutdown(void);
const char *ngx_result_text(uint32_t result);
