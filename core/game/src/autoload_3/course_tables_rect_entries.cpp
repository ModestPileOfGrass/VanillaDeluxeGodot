#include "autoload_3/course_tables_rect_entries.h"
#include "main/file_slot.h"
#include "main/course_table.h"
#include "types.h"

u8 gItemSeqIds[4];
u32 gTableRecordCounts[14];
CourseTablePointer gCourseTables[14];
ObjectEntry *gRectFirstEntry[32];
u32 gTableSizes[14];
u32 gRectEntryCount[32];
u32 gRectFirstEntryIndex[32];
