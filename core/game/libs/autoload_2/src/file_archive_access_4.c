#include "file_archive_access_4.h"
#include "file_handle_setup.h"
#include "file_archive_access_8.h"

#include "autoload_3/sound_shared_work.h"
#include "autoload_3/file_archive_list_and_fifo_flag.h"
#include "sound_archive_stream.h"

u32 FS_ChangeDir(const u8 *path) {
    FSFile b;
    FileCommandData c;

    FS_InitFile(&b);
    if (FSi_FindPath(&b, path, 0, &c) == 0) {
        return 0;
    }
    current_dir_pos = c;
    return 1;
}
