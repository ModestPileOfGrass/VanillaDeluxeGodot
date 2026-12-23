#include "ov054/region_part_marker.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "ov000/tile_map_view_ov000.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"

ProcessKindRecord gRegionPartMarkerRecord = {{CreateRegionPartMarker, 0x11d, 0x121}, 0};
ProcessKindRecord gRegionPartEntryMarkerRecord = {{CreateRegionPartEntryMarker, 0x11e, 0x122}, 0};

Process *CreateRegionPartMarker(void) {
    return new RegionPartMarker;
}

Process *CreateRegionPartEntryMarker(void) {
    return new RegionPartMarker;
}

s32 RegionPartMarker::TryInitOnCreate() {
    RegionPartBounds partBounds;
    u32 parameter = mCreationParam;
    if (mKindNumber == PROCESS_KIND_REGION_PART_MARKER) {
        s32 negatedY = -mPos.y;
        partBounds.mNegatedVerticalMax = negatedY;
        partBounds.mNegatedVerticalMin = negatedY - ((parameter & 0xff000) << 4);
        u8 extendsLeft;
        if ((parameter & 0x800) == 0) {
            s32 posX = mPos.x;
            partBounds.mHorizontalMin = posX;
            partBounds.mHorizontalMax = posX + ((parameter & 0xff0) << 12);
            extendsLeft = 0;
        } else {
            s32 widthComplement = ((parameter & 0xff0) | -0x1000) * -1;
            s32 posX = mPos.x;
            extendsLeft = 1;
            partBounds.mHorizontalMax = posX;
            partBounds.mHorizontalMin = posX - (widthComplement << 12);
        }
        gTileMapView->AddRegionPart(&partBounds, mPos.x, mContainingRectId, extendsLeft, parameter & 0xf);
    } else {
        s32 negatedY = -mPos.y;
        partBounds.mNegatedVerticalMax = negatedY;
        partBounds.mNegatedVerticalMin = negatedY - ((parameter & 0xf0) << 12);
        s32 posX = mPos.x;
        partBounds.mHorizontalMax = posX + 0x10000;
        partBounds.mHorizontalMin = posX;
        gTileMapView->AddRegionPartEntry(&partBounds, mContainingRectId, parameter & 0xf);
    }
    if (gLastEntryFlagsPointer != NULL) {
        *gLastEntryFlagsPointer |= 1;
    }
    return 0;
}

