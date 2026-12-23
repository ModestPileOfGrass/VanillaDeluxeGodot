#include "ov000/tile_contact.h"
#include "types.h"
#include "main/save_blocks.h"
#include "main/sound_requests.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "main/file_slot.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov011/slot_player_state.h"
#include "main/smoothed_value.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/collider.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov010/common.h"
#include "neighbor_slope_rules.h"
#include "main/sound_ids.h"

enum {
    HANDLER_NOP_HANDLER,
    HANDLER_NOP_HANDLER3,
    HANDLER_NOP_HANDLER2,
};

enum {
    HANDLER_ADVANCE_CRAWL_TOP,
    HANDLER_ADVANCE_CRAWL_RIGHT,
};

static inline BOOL IsTileStrikeAllowedByFlags(u32 tileValue, u32 flags) {
    if (!(tileValue & TILE_VALUE_STRIKE_ALLOWED)) {
        return FALSE;
    }
    if (!(flags & 0x2000000)) {
        return FALSE;
    }
    if ((tileValue & 0x100) && !(flags & 0x8000000)) {
        return FALSE;
    }
    return TRUE;
}

static inline BOOL IsPowerGiant(s8 power) {
    return power == SLOT_PLAYER_STATE_POWER_GIANT;
}

static inline BOOL IsTinyPower(s8 power) {
    return power == SLOT_PLAYER_STATE_POWER_TINY;
}

static inline BOOL IsTileStrikeAllowedByMasks(u32 tileValue, u32 strikeRequestBits, u32 flaggedTileRequestBits) {
    if (!(tileValue & TILE_VALUE_STRIKE_ALLOWED)) {
        return FALSE;
    }
    if (strikeRequestBits == 0) {
        return FALSE;
    }
    if ((tileValue & 0x100) && flaggedTileRequestBits == 0) {
        return FALSE;
    }
    return TRUE;
}

static inline s32 ComputeTopSlopeDepth(u32 tileValue, s32 posX) {
    return gTopSlopeProfiles[tileValue & 0xff].mLeftDepth +
           (s32) ((s64) (posX & 0xffff) * gTopSlopeProfiles[tileValue & 0xff].mDepthSlope + 0x800 >> 12);
}

inline TileContactVoidNoArgFn TileContact::HandlerForGroup1(s32 use) {
    return use == HANDLER_NOP_HANDLER2  ? &TileContact::NopHandler
           : use == HANDLER_NOP_HANDLER ? &TileContact::NopHandler
                                        : &TileContact::NopHandler;
}
s32 gContactStamp;
u16 gLastTileBlockRow;
extern "C" const NeighborSlopeRule gNeighborSlopeRules[8][2] = {
    {{0x8000, 0x3, 0x2}, {0x8000, 0x4, 0x5}},   {{0x8000, 0xc, 0xb}, {0x8000, 0x11, 0x12}},
    {{0x8000, 0xd, 0xc}, {0x8000, 0x10, 0x11}}, {{0x8000, 0xe, 0xd}, {0x8000, 0xf, 0x10}},
    {{0xa57e, 0x0, 0x0}, {0x5a82, 0x1, 0x1}},   {{0x8000, 0x2, 0x3}, {0x8000, 0x5, 0x4}},
    {{0xb619, 0x6, 0x7}, {0x49e7, 0x8, 0x9}},   {{0x8000, 0xb, 0xe}, {0x8000, 0x12, 0xf}}};
TileContactVoidNoArgFn gTileRankFunctions[17] = {
    &TileContact::ApplyRightDrift,
    &TileContact::ApplyLeftDrift,
    &TileContact::NopHandler,
    TileContact::HandlerForGroup1(HANDLER_NOP_HANDLER3),
    &TileContact::ApplySinkDrift,
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    TileContact::HandlerForGroup1(HANDLER_NOP_HANDLER2),
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    TileContact::HandlerForGroup1(HANDLER_NOP_HANDLER),
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    &TileContact::NopHandler,
    &TileContact::NopHandler,
};
const s32 gSlopeClassScales[5] = {0x1000, 0x1a00, 0x2b00, 0x3000, 0x1a00};  // PORT: C++ linkage, as in the header
const s32 gSlopeAccelerationScales[19][2] = {  // PORT: C++ linkage, as in the header
    {0x500, 0x1100},  {0x1100, 0x500}, {0x800, 0x1100}, {0x800, 0x1100}, {0x1100, 0x800},
    {0x1100, 0x800},  {0x200, 0x1100}, {0x200, 0x1100}, {0x1100, 0x200}, {0x1100, 0x200},
    {0x1000, 0x1000}, {0x800, 0x1100}, {0x800, 0x1100}, {0x800, 0x1100}, {0x800, 0x1100},
    {0x1100, 0x800},  {0x1100, 0x800}, {0x1100, 0x800}, {0x1100, 0x800}};
const s32 gSlopeRunScales[19][6] = {  // PORT: C++ linkage, as in the header
    {0x800, 0x1700, 0x800, 0x1700, 0x800, 0x1d00},    {0x1700, 0x800, 0x1700, 0x800, 0x1d00, 0x800},
    {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},    {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},
    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00},    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00},
    {0x0, 0x1a00, 0x0, 0x1a00, 0x400, 0x2b00},        {0x0, 0x1a00, 0x0, 0x1a00, 0x400, 0x2b00},
    {0x1a00, 0x0, 0x1a00, 0x0, 0x2b00, 0x400},        {0x1a00, 0x0, 0x1a00, 0x0, 0x2b00, 0x400},
    {0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000}, {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},
    {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},    {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},
    {0xb00, 0x1400, 0xb00, 0x1400, 0xb00, 0x1800},    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00},
    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00},    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00},
    {0x1400, 0xb00, 0x1400, 0xb00, 0x1800, 0xb00}};
const s32 gSlopeBrakeScales[19][2] = {{0x800, 0x500},  {0x500, 0x800},  {0x1100, 0x800},  {0x1100, 0x800},  // PORT: C++ linkage, as in the header
                                                 {0x800, 0x1100}, {0x800, 0x1100}, {0x1100, 0x200},  {0x1100, 0x200},
                                                 {0x200, 0x1100}, {0x200, 0x1100}, {0x1000, 0x1000}, {0x1100, 0x800},
                                                 {0x1100, 0x800}, {0x1100, 0x800}, {0x1100, 0x800},  {0x800, 0x1100},
                                                 {0x800, 0x1100}, {0x800, 0x1100}, {0x800, 0x1100}};
const SlopeAngles gSlopeAnglesByShape[19] = {  // PORT: C++ linkage, as in the header
    {0x2000, -0x2000}, {-0x2000, 0x2000}, {0x12ea, -0x12ea}, {0x12ea, -0x12ea}, {-0x12ea, 0x12ea},
    {-0x12ea, 0x12ea}, {0x2d16, -0x2d16}, {0x2d16, -0x2d16}, {-0x2d16, 0x2d16}, {-0x2d16, 0x2d16},
    {0x0, 0x0},        {0x9fb, -0x9fb},   {0x9fb, -0x9fb},   {0x9fb, -0x9fb},   {0x9fb, -0x9fb},
    {-0x9fb, 0x9fb},   {-0x9fb, 0x9fb},   {-0x9fb, 0x9fb},   {-0x9fb, 0x9fb}};
TileContactU32NoArgFn gCrawlAdvanceBySide[4] = {
    TileContact::HandlerForGroup2(HANDLER_ADVANCE_CRAWL_TOP),
    TileContact::HandlerForGroup2(HANDLER_ADVANCE_CRAWL_RIGHT),
    &TileContact::AdvanceCrawlUnderside,
    &TileContact::AdvanceCrawlLeft,
};
TileContactU32NoArgFn gCornerAdvanceBySide[4] = {
    &TileContact::AdvanceCornerTop,
    &TileContact::AdvanceCornerRight,
    &TileContact::AdvanceCornerUnderside,
    &TileContact::AdvanceCornerLeft,
};
u32 gCornerRightNeighborMasks[2] = {0x48d90000, 0x88b90000};
u32 gCornerRightOwnTileMasks[2] = {0x200000, 0x400000};
u32 gCornerLeftNeighborMasks[2] = {0x88b90000, 0x48d90000};
// PORT: C++ linkage, as in the header. The original has 20 numbers and looks up the low byte of any tile here, so it also
// reads the tables behind this one. They are elsewhere on the PC: the same 256 bytes as in the original.
const u8 gSlopeSideByShape[256] = {
    0x1, 0x0, 0x1, 0x1, 0x0, 0x0, 0x1, 0x1, 0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0x1, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x1a, 0x0, 0x0, 0x0, 0x2b, 0x0, 0x0,
    0x0, 0x30, 0x0, 0x0, 0x0, 0x1a, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0,
    0x0, 0x8, 0x0, 0x0, 0x0, 0x10, 0x0, 0x0, 0x0, 0x20, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x80, 0x0, 0x0, 0x0, 0x80, 0x1, 0x0, 0x0, 0x80, 0x0, 0x0,
    0x0, 0x80, 0xff, 0xff, 0x0, 0x20, 0x0, 0xe0, 0x0, 0xe0, 0x0, 0x20, 0xea, 0x12, 0x16, 0xed,
    0xea, 0x12, 0x16, 0xed, 0x16, 0xed, 0xea, 0x12, 0x16, 0xed, 0xea, 0x12, 0x16, 0x2d, 0xea, 0xd2,
    0x16, 0x2d, 0xea, 0xd2, 0xea, 0xd2, 0x16, 0x2d, 0xea, 0xd2, 0x16, 0x2d, 0x0, 0x0, 0x0, 0x0,
    0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6,
    0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9, 0x5, 0xf6, 0xfb, 0x9,
    0x0, 0x60, 0x0, 0xe0, 0x0, 0xa0, 0x0, 0x20, 0x16, 0x6d, 0x16, 0xed, 0x16, 0x6d, 0x16, 0xed,
    0xea, 0x92, 0xea, 0x12, 0xea, 0x92, 0xea, 0x12, 0xea, 0x52, 0xea, 0xd2, 0xea, 0x52, 0xea, 0xd2,
    0x16, 0xad, 0x16, 0x2d, 0x16, 0xad, 0x16, 0x2d, 0x0, 0x80, 0x0, 0x0, 0x5, 0x76, 0x5, 0xf6,
    0x5, 0x76, 0x5, 0xf6, 0x5, 0x76, 0x5, 0xf6, 0x5, 0x76, 0x5, 0xf6, 0xfb, 0x89, 0xfb, 0x9,
    0xfb, 0x89, 0xfb, 0x9, 0xfb, 0x89, 0xfb, 0x9, 0xfb, 0x89, 0xfb, 0x9, 0x0, 0x80, 0x0, 0x0,
    0x3, 0x2, 0x0, 0x0, 0x0, 0x80, 0x0, 0x0, 0x4, 0x5, 0x0, 0x0, 0x0, 0x80, 0x0, 0x0,
};
s32 gIsTileProbeBitsMasked;
const s32 gOffsetXByTileValue[6] = {0x10000, 0x0, 0x8000, 0x18000, 0x8000, -0x8000};  // PORT: C++ linkage, as in the header
u16 gLastTileBlockColumn;
u32 gCornerLeftOwnTileMasks[2] = {0x400000, 0x200000};
const u8 gTileRankByKind[20] = {0x3, 0x5, 0xd, 0x4, 0x0, 0x1, 0x2,  0x6, 0x7, 0x8,  // PORT: C++ linkage, as in the header
                                           0x9, 0xa, 0xb, 0xc, 0xe, 0xf, 0x10, 0x0, 0x0, 0x0};
const TopSlopeProfile gTopSlopeProfiles[19] = {{0x10000, -0x1000, 0x1000},  // PORT: C++ linkage, as in the header
                                                          {0x0, 0x1000, 0x1000},
                                                          {0x10000, -0x800, 0x1000},
                                                          {0x8000, -0x800, 0x1000},
                                                          {0x0, 0x800, 0x1000},
                                                          {0x8000, 0x800, 0x1000},
                                                          {0x10000, -0x2000, 0x1000},
                                                          {0x20000, -0x2000, 0x1000},
                                                          {-0x10000, 0x2000, 0x1000},
                                                          {0x0, 0x2000, 0x1000},
                                                          {0x0, 0x0, 0x0},
                                                          {0x10000, -0x400, 0x1000},
                                                          {0xc000, -0x400, 0x1000},
                                                          {0x8000, -0x400, 0x1000},
                                                          {0x4000, -0x400, 0x1000},
                                                          {0x0, 0x400, 0x1000},
                                                          {0x4000, 0x400, 0x1000},
                                                          {0x8000, 0x400, 0x1000},
                                                          {0xc000, 0x400, 0x1000}};
const u8 gSlopeClassByShape[20] = {0x3, 0x3, 0x2, 0x2, 0x2, 0x2, 0x4, 0x4, 0x4, 0x4,  // PORT: C++ linkage, as in the header
                                              0x0, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x0};
const s16 gUndersideSlopeAngles[38] = {  // PORT: C++ linkage, as in the header
    0x6000,  -0x2000, -0x6000, 0x2000,  0x6d16,  -0x12ea, 0x6d16,  -0x12ea, -0x6d16, 0x12ea, -0x6d16, 0x12ea, 0x52ea,
    -0x2d16, 0x52ea,  -0x2d16, -0x52ea, 0x2d16,  -0x52ea, 0x2d16,  -0x8000, 0x0,     0x7605, -0x9fb,  0x7605, -0x9fb,
    0x7605,  -0x9fb,  0x7605,  -0x9fb,  -0x7605, 0x9fb,   -0x7605, 0x9fb,   -0x7605, 0x9fb,  -0x7605, 0x9fb};
inline TileContactU32NoArgFn TileContact::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_CRAWL_TOP ? &TileContact::AdvanceCrawlTop : &TileContact::AdvanceCrawlRight;
}
extern "C" const SlopeOrigin gSlopeOrigins[19] = {{0x0, -0x10000}, {0x0, 0x0},     {0x0, -0x10000}, {0x0, -0x8000},
                                                  {0x0, 0x0},      {0x0, -0x8000}, {0x0, -0x10000}, {0x8000, -0x10000},
                                                  {0x8000, 0x0},   {0x0, 0x0},     {0x0, 0x0},      {0x0, -0x10000},
                                                  {0x0, -0xc000},  {0x0, -0x8000}, {0x0, -0x4000},  {0x0, 0x0},
                                                  {0x0, -0x4000},  {0x0, -0x8000}, {0x0, -0xc000}};
const s32 gFixedScaleFactors[5] = {0x0, 0x400, 0x800, 0x1000, 0x2000};  // PORT: C++ linkage, as in the header
const UndersideSlopeProfile gForcedUndersideProfiles[19] = {  // PORT: C++ linkage, as in the header
    {0x0, 0x1000, 0x1000},      {0x10000, -0x1000, 0x1000}, {0x0, 0x800, 0x1000},    {0x8000, 0x800, 0x1000},
    {0x10000, -0x800, 0x1000},  {0x8000, -0x800, 0x1000},   {0x0, 0x2000, 0x1000},   {-0x10000, 0x2000, 0x1000},
    {0x20000, -0x2000, 0x1000}, {0x10000, -0x2000, 0x1000}, {0x10000, 0x0, 0x0},     {0x0, 0x400, 0x1000},
    {0x4000, 0x400, 0x1000},    {0x8000, 0x400, 0x1000},    {0xc000, 0x400, 0x1000}, {0x10000, -0x400, 0x1000},
    {0xc000, -0x400, 0x1000},   {0x8000, -0x400, 0x1000},   {0x4000, -0x400, 0x1000}};
const UndersideSlopeProfile gUndersideProfiles[19] = {  // PORT: C++ linkage, as in the header
    {0x0, 0x1000, 0x1000},      {0x10000, -0x1000, 0x1000}, {0x0, 0x800, 0x1000},    {0x8000, 0x800, 0x1000},
    {0x10000, -0x800, 0x1000},  {0x8000, -0x800, 0x1000},   {0x0, 0x2000, 0x1000},   {-0x10000, 0x2000, 0x1000},
    {0x20000, -0x2000, 0x1000}, {0x10000, -0x2000, 0x1000}, {0x0, 0x0, 0x0},         {0x0, 0x400, 0x1000},
    {0x4000, 0x400, 0x1000},    {0x8000, 0x400, 0x1000},    {0xc000, 0x400, 0x1000}, {0x10000, -0x400, 0x1000},
    {0xc000, -0x400, 0x1000},   {0x8000, -0x400, 0x1000},   {0x4000, -0x400, 0x1000}};
TileContact::TileContact() {
    ResetBounds();
    mLineAttachment = NULL;
    gIsTileProbeBitsMasked = 0;
}

TileContact::~TileContact() {}

void TileContact::ResetBounds() {
    mTopBounds = NULL;
    mUndersideBounds = NULL;
    mSideBounds = NULL;
    mOwnerSlot = -1;
    ResetResult();
}

void TileContact::ResetResult() {
    mContactFlags = 0;
    mDeferredContactFlags = 0;
    mSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
    mUndersideSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
    mUphillKind = TILE_CONTACT_UPHILL_KIND_NO_SLOPE;
    mBestTileRank = 3;
    mUndersideTileRank = 3;
    mSideTileRanks[0] = 3;
    mSideTileRanks[1] = 3;
    mDamageFlags = 0;
    mSlopeFollowActive = 0;
    mUnk_b4 = 0;
    mUnk_b5 = 0;
    mSurfaceVelocity.x = 0;
    mSurfaceVelocity.y = 0;
    mSurfaceVelocity.z = 0;
}

void TileContact::SetBoundsFromObject(ColliderObject *owner, const TileBoundsRecord *topBounds,
                                      const TileBoundsRecord *undersideBounds, const TileBoundsRecord *sideBounds,
                                      const TileBoundsRecord *bodyBounds) {
    mOwner = owner;
    mTopBounds = topBounds;
    mUndersideBounds = undersideBounds;
    mSideBounds = sideBounds;
    mBodyBounds = bodyBounds;
    mPosition = &owner->mPos;
    mVelocity = &owner->mVelocity;
    mOwnerSlotPtr = &owner->mOwnerSlot;
    mOwnerSlot = *mOwnerSlotPtr;
}

void TileContact::SetBoundsFromPointers(Vector *position, Vector *velocity, s8 *ownerSlotPtr,
                                        const TileBoundsRecord *topBounds, const TileBoundsRecord *undersideBounds,
                                        const TileBoundsRecord *sideBounds, const TileBoundsRecord *bodyBounds) {
    mOwner = NULL;
    mTopBounds = topBounds;
    mUndersideBounds = undersideBounds;
    mSideBounds = sideBounds;
    mBodyBounds = bodyBounds;
    mPosition = position;
    mVelocity = velocity;
    mOwnerSlotPtr = ownerSlotPtr;
    mOwnerSlot = *mOwnerSlotPtr;
}

BOOL TryGetTopBounds(TileContact *tileContactPtr, Vector *out) {
    TileContact *tileContact = tileContactPtr;
    const TileBoundsRecord *topBounds = tileContact->mTopBounds;
    if (topBounds != NULL) {
        switch (topBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
            case 0:
                out->x = topBounds->mFirst;
                out->y = tileContact->mTopBounds->mFirst;
                out->z = tileContact->mTopBounds->mSecond;
                break;
            case TILE_BOUNDS_RECORD_FLAG_SPAN:
                if (topBounds->mFirst < topBounds->mSecond) {
                    out->x = topBounds->mFirst;
                    out->y = tileContact->mTopBounds->mSecond;
                } else {
                    out->x = topBounds->mSecond;
                    out->y = tileContact->mTopBounds->mFirst;
                }
                out->z = tileContact->mTopBounds->mThirdValues[0];
                break;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL TileContact::TryGetUndersideBounds(Vector *out) {
    const TileBoundsRecord *undersideBounds = mUndersideBounds;
    if (undersideBounds != NULL) {
        switch (undersideBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
            case 0:
                out->x = undersideBounds->mFirst;
                out->y = mUndersideBounds->mFirst;
                out->z = mUndersideBounds->mSecond;
                break;
            case TILE_BOUNDS_RECORD_FLAG_SPAN:
                if (undersideBounds->mFirst < undersideBounds->mSecond) {
                    out->x = undersideBounds->mFirst;
                    out->y = mUndersideBounds->mSecond;
                } else {
                    out->x = undersideBounds->mSecond;
                    out->y = mUndersideBounds->mFirst;
                }
                out->z = mUndersideBounds->mThirdValues[0];
                break;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL TileContact::TryGetSideBounds(Vector *out, u32 mirrorX) {
    const TileBoundsRecord *sideBounds = mSideBounds;
    if (sideBounds != NULL) {
        switch (sideBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
            case 0:
                out->x = sideBounds->mFirst;
                out->y = mSideBounds->mSecond;
                out->z = mSideBounds->mSecond;
                break;
            case TILE_BOUNDS_RECORD_FLAG_SPAN:
                out->x = sideBounds->mThirdValues[0];
                if (mSideBounds->mFirst < mSideBounds->mSecond) {
                    out->y = mSideBounds->mFirst;
                    out->z = mSideBounds->mSecond;
                } else {
                    out->y = mSideBounds->mSecond;
                    out->z = mSideBounds->mFirst;
                }
                break;
        }
        if (mirrorX != 0) {
            out->x = -0x1000 - out->x;
        }
        return TRUE;
    }
    return FALSE;
}

void TileContact::CollectCoinTile(u16 column, u16 row, s32 tileValue, Vector *position) {
    BOOL showsCount = gLinkSessionKind != 0;
    if (showsCount) {
        s8 slot = mOwnerSlot;
        AddCoinTransient(position, GetCoinCount(slot), slot);
    }
    TryAddCoin(mOwnerSlot);
    AddScore(mOwnerSlot, 100);
    if (tileValue != 0) {
        gTileMapView->WriteTileValueFromTable(column, row, 0, 0);
    }
    CreateCoinTileEmitter(*position, tileValue);
    StartSoundId(SE_OBJ_GET_COIN, position);
}

void CreateCoinTileEmitter(Vector &pos, u32 tileValue) {
    if (tileValue == 0x20004) {
        CreateEmitterAt(149, &pos);
        return;
    }
    KeepEmitter156At(pos.x, pos.y, pos.z);
}

u32 TileContact::GetSlopeSnapSkipBits(u32 tileValue, u32 requestFlags) {
    u32 slopeShape = tileValue & 0xff;
    s32 speedX = mVelocity->x;
    u32 movesLeft = 0;
    if (speedX < 0) {
        movesLeft = 1;
    }
    if (mContactFlags & TILE_CONTACT_FLAG_SLOPE) {
        if ((requestFlags & 0x8000) && mUphillKind == TILE_CONTACT_UPHILL_KIND_UPHILL &&
            movesLeft == mMoveDirectionIndex) {
            if (mPrevBestTileRank == 7) {
                return 0x8000000;
            }
            if (LookupShapeUphill(movesLeft, slopeShape) != TILE_CONTACT_UPHILL_KIND_UPHILL) {
                return 0x100;
            }
        }
        return 0;
    }
    if (gSlopeClassByShape[slopeShape] != 4) {
        return 0;
    }
    if (speedX < 0) {
        speedX = -speedX;
    }
    if (speedX <= 0x1800) {
        return 0;
    }
    if (movesLeft != 0) {
        if (gSlopeSideByShape[slopeShape] == 0) {
            return 0;
        }
    } else {
        if (gSlopeSideByShape[slopeShape] == 1) {
            return 0;
        }
    }
    return 0x100;
}

BOOL TileContact::TryStoreBestTileSevenAsZero(u32 tileValue) {
    if ((tileValue & 0xf000) == 0x7000) {
        tileValue &= ~0xf000;
    }
    return TryStoreBestTile(tileValue);
}

BOOL TileContact::TryStoreBestTile(u32 tileValue) {
    u32 maskedValue = tileValue & 0xf0ff;
    u8 tileRank = gTileRankByKind[maskedValue >> 12];
    if (mBestTileRank > tileRank) {
        mBestTileRank = tileRank;
        mBestTileValue = maskedValue;
    }
    if (mBestTileRank == 4) {
        return FALSE;
    }
    return TRUE;
}

BOOL TrySetBestTileType(TileContact *tileContactPtr, s32 tileType) {
    TileContact *tileContact = tileContactPtr;
    u32 tileValue = (tileType << 12) & 0xf0ff;
    tileContact->mBestTileRank = gTileRankByKind[tileValue >> 12];
    tileContact->mBestTileValue = tileValue;
    return tileContact->mBestTileRank != 4;
}

void TileContact::NopHandler() {}

void TileContact::ApplySinkDrift() {
    if (mTopBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_NO_SINK_DRIFT) {
        return;
    }
    if (mVelocity->y <= 0) {
        mSurfaceVelocity.y = -0x360;
    }
}

void TileContact::ApplyRightDrift() {
    if (mTopBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_NO_SIDE_DRIFT) {
        return;
    }
    if (mTopTileValue & 1) {
        mSurfaceVelocity.x = 0x1000;
    } else {
        mSurfaceVelocity.x = 0x800;
    }
}

void TileContact::ApplyLeftDrift() {
    if (mTopBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_NO_SIDE_DRIFT) {
        return;
    }
    if (mTopTileValue & 1) {
        mSurfaceVelocity.x = -0x1000;
    } else {
        mSurfaceVelocity.x = -0x800;
    }
}

u32 TileContact::RefreshContactFlags(u32 requestFlags) {
    u32 contactBits;
    u32 probeFlags;
    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    mPrevUndersideTileRank = mUndersideTileRank;
    mUndersideTileRank = 16;
    contactBits = 0;
    mUndersideTileValue = 0;
    mDamageFlags &= ~TILE_CONTACT_DAMAGE_FLAG_UNDERSIDE;
    mAttachedTo[1] = NULL;
    if (mUndersideBounds != NULL) {
        probeFlags = mUndersideBounds->mFlags;
        if (gIsTileProbeBitsMasked != 0) {
            probeFlags &= ~0x1800;
        }
        if (requestFlags & 0x1f40) {
            probeFlags |= 0x80000000;
        }
        contactBits = SnapToUndersideSlope(probeFlags);
        if (contactBits == 0) {
            mUndersideSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
            switch (probeFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
                case 0:
                    contactBits = ProbeTilePoint(mUndersideBounds, probeFlags);
                    break;
                case TILE_BOUNDS_RECORD_FLAG_SPAN:
                    contactBits = ProbeTileSpan(mUndersideBounds, probeFlags);
                    break;
            }
            if (!(probeFlags & 0x200)) {
                u32 undersideContacts = (this->*gFindUndersideContactsFunc)(probeFlags, 0);
                if (undersideContacts != 0) {
                    contactBits = (contactBits & ~TILE_CONTACT_UNDERSIDE_MASK) | undersideContacts;
                }
            }
        }
    }
    if (mDamageFlags & TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE) {
        mDamageFlags &= ~(TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE | TILE_CONTACT_DAMAGE_FLAG_UNDERSIDE);
    }
    mContactFlags &= TILE_CONTACT_REFRESH_KEEP_MASK;
    mContactFlags |= contactBits;
    return contactBits;
}

u32 TileContact::ProbeTilePoint(const TileBoundsRecord *bounds, u32 flags) {
    u32 contactBits = ProbeUndersideTile(bounds->mFirst, bounds->mSecond, flags) & 0x7fffffff;
    UndersideStrikeRecord strikeRecord;
    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    strikeRecord.mStrikeTileBits = 0;
    contactBits |= ProbeUndersideBumpTile(bounds->mFirst, bounds->mSecond, flags, &strikeRecord);
    if (strikeRecord.mStrikeTileBits != 0 && (strikeRecord.mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK)) {
        ResolveTileStrike(strikeRecord.mStrikePosX, strikeRecord.mStrikePosY,
                          strikeRecord.mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK, 0, 2, 0, mOwnerSlot,
                          GetOwnerGroup());
    }
    SnapBelowUndersideTile(contactBits, bounds->mSecond, flags);
    return contactBits;
}

u32 TileContact::ProbeTileSpan(const TileBoundsRecord *bounds, u32 flags) {
    s32 undersideHitCount;
    u32 contactBits;
    s32 spanCursorX;
    s32 spanEndX;
    s32 probeCount;
    s32 first;
    s32 offsetY;
    s32 i;
    UndersideStrikeRecord strikeRecord;
    contactBits = 0;
    spanEndX = bounds->mSecond;
    first = bounds->mFirst;
    if (first < spanEndX) {
        spanCursorX = first;
    } else {
        spanCursorX = spanEndX;
        spanEndX = first;
    }
    offsetY = bounds->mThirdValues[0];
    undersideHitCount = 0;
    probeCount = 0;
    for (i = spanCursorX; i < spanEndX; i += 0x10000) {
        contactBits |= ProbeUndersideTile(i, offsetY, flags);
        if (contactBits & 0x100000) {
            probeCount++;
        }
        if (contactBits & TILE_CONTACT_UNDERSIDE_MASK) {
            undersideHitCount++;
        }
    }
    contactBits |= ProbeUndersideTile(spanEndX, offsetY, flags);
    if (contactBits & 0x100000) {
        probeCount++;
    }
    if (contactBits & TILE_CONTACT_UNDERSIDE_MASK) {
        undersideHitCount++;
    }
    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    offsetY = bounds->mThirdValues[0];
    if (contactBits & 0x80000000) {
        spanCursorX -= 0x1000;
        spanEndX += 0x1000;
        contactBits &= ~0x80000000;
    }
    strikeRecord.mStrikeTileBits = 0;
    for (; spanCursorX < spanEndX; spanCursorX += 0x10000) {
        contactBits |= ProbeUndersideBumpTile(spanCursorX, offsetY, flags, &strikeRecord);
        if (contactBits & 0x100000) {
            probeCount++;
        }
    }
    contactBits |= ProbeUndersideBumpTile(spanEndX, offsetY, flags, &strikeRecord);
    if (contactBits & 0x100000) {
        probeCount++;
    }
    if (strikeRecord.mStrikeTileBits != 0 && (strikeRecord.mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK)) {
        ResolveTileStrike(strikeRecord.mStrikePosX, strikeRecord.mStrikePosY,
                          strikeRecord.mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK, 0, 2, 0, mOwnerSlot,
                          GetOwnerGroup());
    }
    SnapBelowUndersideTile(contactBits, offsetY, flags);
    if (undersideHitCount != probeCount) {
        contactBits &= ~0x100000;
    }
    return contactBits;
}

u32 TileContact::ProbeUndersideTile(s32 offsetX, s32 offsetY, u32 flags) {
    u32 contactBits;
    u16 tileColumn;
    u16 tileRow;
    u32 tileValue;
    s32 blockY;
    u32 blockX;
    s32 y = mPosition->y;
    s32 x = mPosition->x;
    tileColumn = (x + offsetX) >> 12;
    tileRow = -(y + offsetY) >> 12;
    blockX = (tileColumn & 0xfff0) << 12;
    blockY = -((tileRow & 0xfff0) << 12);
    contactBits = 0;
    if (TrySetTileBlock(tileColumn, tileRow)) {
        tileValue = GetTileValueAt(tileColumn, tileRow);
        if (gIsTileProbeBitsMasked != 0) {
            if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                tileValue &= ~0x10000;
            }
            tileValue &= ~0x1c0000;
        }
        Vector tilePos;
        tilePos.x = blockX + 0x8000;
        tilePos.y = blockY - 0x8000;
        tilePos.z = 0;
        if (tileValue >= 0x28 && tileValue < 0x2b) {
            if (flags & 0x200000) {
                gTileMapView->QueueTileWriteWithTimer(tileValue, tileColumn, tileRow);
            }
        } else if (tileValue & TILE_VALUE_COIN) {
            if (flags & 0x100000) {
                CollectCoinTile(tileColumn, tileRow, tileValue, &tilePos);
            } else if (flags & 0x80000) {
                ClearTileCreateCoin(blockX, blockY, mOwnerSlot);
            }
        } else {
            if ((tileValue & 0x10000000) && ((tileValue & 4) || (tileValue & 3) == 3)) {
                mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_UNDERSIDE;
                if (mDamageKind < (s8) (u8) tileValue) {
                    mDamageKind = (u8) tileValue;
                }
            } else if (tileValue & 0x48990000) {
                mDamageFlags |= TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE;
            }
            if ((flags & 0x2000) && (tileValue & 0x1c0000) && (!(tileValue & 0x20000000) || mVelocity->y > 0)) {
                s32 tableKind = 1;
                if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                    tableKind = 0;
                }
                if (tileValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                    tableKind = 2;
                }
                WriteTileAndBreakBlock(blockX, blockY, tileValue & 0xff, tableKind, 2, mOwnerSlot, GetOwnerGroup());
                if (GetOwnerGroup() == 1) {
                    AddGaugeValueClamped(mOwnerSlot, 10);
                }
                if (flags & 0x4000000) {
                    StartSoundId(SE_PLY_STAR_ATTACK, &tilePos);
                }
                contactBits |= 0x100000;
            } else if (tileValue & 0x48990000) {
                if (tileValue & 0x140000) {
                    contactBits |= 0x80000000;
                }
                if (tileValue & TILE_VALUE_STRIKE_ALLOWED) {
                    if (flags & 0x10000000) {
                        tileValue = 0;
                    }
                } else if (tileValue & 0x1000000) {
                    if (flags & 0x1800) {
                        CreateTileRun(tileValue, tileColumn, tileRow, 3, mOwnerSlot);
                    }
                }
                if (!(tileValue & 0x20000000) || mVelocity->y > 0) {
                    if (tileValue != 0 && (tileValue & 0x8000000)) {
                        if ((tileValue & 0xf) & (1 << (((tileColumn & 8) >> 3) + ((tileRow & 8) >> 2)))) {
                            contactBits |= 0x8000;
                            KeepBestUndersideTile(tileValue);
                        }
                    } else {
                        contactBits |= 0x2000;
                        KeepBestUndersideTile(tileValue);
                    }
                }
            }
        }
    }
    return contactBits;
}

u32 TileContact::ProbeUndersideBumpTile(s32 offsetX, s32 offsetY, u32 flags, UndersideStrikeRecord *strikeRecord) {
    u32 contactBits;
    u16 tileColumn;
    u16 tileRow;
    u32 tileValue;
    u32 blockX;
    s32 blockY;
    s32 y = mPosition->y;
    s32 x = mPosition->x;
    tileColumn = (x + offsetX) >> 12;
    tileRow = -(y + offsetY) >> 12;
    blockX = (tileColumn & 0xfff0) << 12;
    blockY = -((tileRow & 0xfff0) << 12);
    contactBits = 0;
    if (TrySetTileBlock(tileColumn, tileRow)) {
        BOOL canStrike;
        tileValue = GetTileValueAt(tileColumn, tileRow);
        if (gIsTileProbeBitsMasked != 0) {
            if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                tileValue &= ~0x10000;
            }
            tileValue &= ~0x1c0000;
        }
        Vector tilePos;
        tilePos.x = tileColumn << 12;
        tilePos.y = -(tileRow << 12);
        tilePos.z = 0;
        canStrike = FALSE;
        if (tileValue & 0x20000000) {
            if (mVelocity->y > 0 && (tileRow & 15) >= 8) {
                canStrike = TRUE;
            }
        } else {
            canStrike = TRUE;
        }
        if (canStrike) {
            if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                if (flags & 0x400000) {
                    ResolveTileStrike(blockX, blockY, tileValue & 0x3f, 0, 2, 0, mOwnerSlot, GetOwnerGroup());
                    contactBits |= 0x80002000;
                }
            } else if (tileValue & TILE_VALUE_STRIKE_ALLOWED) {
                BOOL isBlockFlagAllowed = IsTileStrikeAllowedByFlags(tileValue, flags);
                if (isBlockFlagAllowed) {
                    if (ResolveTileStrike(blockX, blockY, tileValue & 0xff, 1, 2, 0, mOwnerSlot, GetOwnerGroup())) {
                        contactBits |= 0x80000000;
                    } else {
                        contactBits |= 0x100000;
                    }
                    if (flags & 0x4000000) {
                        StartSoundId(SE_PLY_STAR_ATTACK, &tilePos);
                    }
                } else if (flags & 0x1000000) {
                    ResolveTileStrike(blockX, blockY, tileValue & 0xff, 1, 2, 1, mOwnerSlot, GetOwnerGroup());
                    contactBits |= 0x80000000;
                }
            }
        }
    }
    if (strikeRecord != NULL && strikeRecord->mStrikeTileBits != 0) {
        if (strikeRecord->mStrikeTileBits & TILE_VALUE_STRIKE_BLOCK) {
            ResolveTileStrike(strikeRecord->mStrikePosX, strikeRecord->mStrikePosY,
                              strikeRecord->mStrikeTileBits & TILE_STRIKE_RESOLVE_MASK, 0, 2, 0, mOwnerSlot,
                              GetOwnerGroup());
        }
        strikeRecord->mStrikeTileBits = 0;
    }
    return contactBits;
}

void TileContact::SnapBelowUndersideTile(u32 contactBits, s32 offsetY, u32 flags) {
    s32 y = mPosition->y;
    s32 probeY = -(y + offsetY);
    s32 snapDelta;
    s32 negatedY;
    if (flags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS) {
        return;
    }
    if (contactBits & 0x8000) {
        snapDelta = 0x7000 - (probeY & 0x7000);
        negatedY = -y;
        if (snapDelta > 0) {
            negatedY = (negatedY + snapDelta) & -0x1000;
        }
        mPosition->y = -negatedY;
        return;
    }
    if (contactBits != 0) {
        snapDelta = 0xf000 - (probeY & 0xf000);
        negatedY = -y;
        if (snapDelta > 0) {
            negatedY = (negatedY + snapDelta) & -0x1000;
        }
        mPosition->y = -negatedY;
    }
}

u32 TileContact::SnapToUndersideSlope(u32 flags) {
    s32 tileColumn;
    u32 contactBits;
    s32 x;
    s32 y;
    s32 probeY;
    u32 tileValue;
    u16 tileColumn16;
    y = mPosition->y;
    probeY = -y;
    x = mPosition->x;
    contactBits = 0;
    switch (mUndersideBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
        case 0:
            probeY -= mUndersideBounds->mSecond;
            break;

        case TILE_BOUNDS_RECORD_FLAG_SPAN:
            probeY -= mUndersideBounds->mThirdValues[0];
            break;
    }

    tileColumn = x >> 12;
    tileColumn16 = (u16) tileColumn;
    tileValue = GetTileValueAt(tileColumn16, probeY >> 12);
    if (tileValue & 0x400000) {
        s32 nextRowY;
        s32 slopeDepth;
        u32 i;
        if ((tileValue & 0x4000ff) == 0x40000a) {
            u32 nextTileValue;
            nextRowY = probeY + 0x1000 & -0x10000;
            nextTileValue = GetTileValueAt((u16) tileColumn, nextRowY >> 12);
            if (nextTileValue & 0x400000) {
                tileValue = nextTileValue;
                probeY = nextRowY;
            }
        }
        i = tileValue & 0xff;
        x &= 0xffff;
        slopeDepth = gUndersideProfiles[i].mLeftDepth +
                     (nextRowY = (s32) ((s64) x * gUndersideProfiles[i].mDepthSlope + 0x800 >> 12));
        if ((probeY & 0xffff) <= slopeDepth - 1) {
            if (!(flags & TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS)) {
                mPosition->y = y + (probeY - ((probeY & -0x10000) + slopeDepth + 1));
                mUndersideSlopeIndex = i;
            }
            contactBits = 0x4000;
            if (tileValue == 0x40000a) {
                contactBits = 0x2000;
            }
            KeepBestUndersideTile(tileValue);
        }
    }
    return contactBits;
}

u32 TileContact::ForceSnapToUndersideSlope(u32) {
    u32 contactBits;
    s32 x;
    s32 y;
    s32 probeY;
    u32 tileValue;
    s32 tileColumn;
    s32 originalProbeY;
    s32 tileColumn16;
    y = mPosition->y;
    probeY = -y;
    x = mPosition->x;
    contactBits = 0;
    switch (mUndersideBounds->mFlags & TILE_BOUNDS_RECORD_FLAG_SPAN) {
        case 0:
            probeY -= mUndersideBounds->mSecond;
            break;

        case TILE_BOUNDS_RECORD_FLAG_SPAN:
            probeY -= mUndersideBounds->mThirdValues[0];
            break;
    }

    tileColumn = x >> 12;
    originalProbeY = probeY;
    tileValue = GetTileValueAt((u16) tileColumn, probeY >> 12);
    if (tileValue & 0x400000) {
        s32 depth;
        s32 slopeDepth;
        u32 i;
        if ((tileValue & 0x4000ff) == 0x40000a) {
            u32 nextTileValue;
            contactBits = probeY + 0x1000 & -0x10000;
            tileColumn16 = (u16) tileColumn;
            nextTileValue = GetTileValueAt(tileColumn16, contactBits >> 12);
            if (nextTileValue & 0x400000) {
                tileValue = nextTileValue;
                probeY = contactBits;
            }
        }
        i = tileValue & 0xff;
        depth = (s64) gForcedUndersideProfiles[i].mDepthSlope * (x & 0xffff) + 0x800 >> 12;
        slopeDepth = gForcedUndersideProfiles[i].mLeftDepth + (depth = depth);
        mPosition->y = y + (originalProbeY - ((probeY & -0x10000) + slopeDepth + 1));
        mUndersideSlopeIndex = i;
        contactBits = 0x4000;
        if (tileValue == 0x40000a) {
            contactBits = 0x2000;
        }
        KeepBestUndersideTile(tileValue);
    }
    return contactBits;
}

void TileContact::KeepBestUndersideTile(u32 tileValue) {
    u32 maskedValue = tileValue & 0xf0ff;
    u8 tileRank = gTileRankByKind[maskedValue >> 12];
    if (mUndersideTileRank > tileRank) {
        mUndersideTileRank = tileRank;
        mUndersideTileValue = maskedValue;
    }
}

BOOL TileContact::TrySetTileBlock(s32 tileColumn, s32 tileRow) {
    u32 x = tileColumn & 0xfff0;
    if (gLastTileBlockColumn != (u16) x || gLastTileBlockRow != (u16) (tileRow & 0xfff0)) {
        gLastTileBlockColumn = x;
        gLastTileBlockRow = tileRow & 0xfff0;
        return TRUE;
    }
    return FALSE;
}

u32 GetTileValueAt(u32 coordColumn, u16 coordRow) {
    return gTileMapView->GetTileFlagsForSlot(coordColumn & ((s32) gWrapMask >> 12), coordRow, gCurrentSlot);
}

u32 TileContact::ClearDeltaRefreshTopContactWithLine() {
    u32 contactBits = 0;
    mDamageKind = -1;
    mPosDelta.mX = 0;
    mPosDelta.mY = 0;
    contactBits |= RefreshTopContactFlags(0);
    if (mLineAttachment != NULL) {
        if (mLineAttachment->TryFindLine(contactBits, 0, 0) != 0) {
            mContactFlags |= TILE_CONTACT_FLAG_LINE_FOUND;
            contactBits |= TILE_CONTACT_FLAG_LINE_FOUND;
        }
    }
    return contactBits;
}

u32 TileContact::RefreshPlayerTopContacts(SlotPlayer *player) {
    u32 topResult;
    u32 lineFlags;
    const TileBoundsRecord *bounds;
    PointLine *lineRecord;
    u8 lineTileType;
    s32 spanCursorX;
    u32 useNeighbor;
    s32 rowOffset;
    u32 result;
    s32 highX;

    BOOL hasPowerThree;

    result = 0;
    hasPowerThree = player->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    useNeighbor = 0;
    if (hasPowerThree) {
        useNeighbor = 1;
    }
    topResult = RefreshTopContactFlags(useNeighbor);
    result |= topResult;
    if (mAttachedTo[0] != NULL) {
        if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
            mAttachedTo[0]->mScanFlags |= 1;
        }
    }
    if (mLineAttachment != NULL) {
        lineFlags = mLineAttachment->mAttachFlags;
        if (mVelocity->y > 0) {
            lineFlags |= 1;
        }
        if (mLineAttachment->TryFindLine(topResult, lineFlags, useNeighbor)) {
            if ((lineFlags & 1) == 0) {
                mContactFlags |= TILE_CONTACT_FLAG_LINE_FOUND;
                result |= TILE_CONTACT_FLAG_LINE_FOUND;
                if (mLineAttachment->mLineKind == 4) {
                    result |= 0x04000800;
                    mContactFlags |= 0x04000800;
                }
                if (GetSlopeClass()) {
                    result |= TILE_CONTACT_FLAG_SLOPE;
                    mContactFlags |= TILE_CONTACT_FLAG_SLOPE;
                }
                lineRecord = mLineAttachment->GetLineOrFoundLine();
                if (lineRecord != NULL) {
                    if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
                        lineRecord->mGroundPoundDiveFlags |= 1;
                    }
                    lineTileType = lineRecord->mTileType;
                    if (lineTileType != 0) {
                        TryStoreBestTile(lineTileType << 12);
                    }
                    if ((u16) (lineRecord->mLineFlags & POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY)) {
                        result &= ~(TILE_CONTACT_FLAG_SLOPE | TILE_CONTACT_FLAG_LINE_FOUND);
                        mContactFlags &= ~(TILE_CONTACT_FLAG_SLOPE | TILE_CONTACT_FLAG_LINE_FOUND);
                    }
                }
            }
        }
    }
    if ((mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
        bounds = mTopBounds;
        result |= 0x800000;
        rowOffset = bounds->mThirdValues[0];
        if (bounds->mFirst < bounds->mSecond) {
            spanCursorX = bounds->mFirst;
            highX = bounds->mSecond;
        } else {
            spanCursorX = bounds->mSecond;
            highX = bounds->mFirst;
        }
        for (; spanCursorX < highX; spanCursorX += 0x10000) {
            if (GetTileValueAt((u16) ((mPosition->x + spanCursorX) >> 12), -(mPosition->y + rowOffset) >> 12) !=
                0xa000) {
                result &= ~0x800000;
            }
        }
        if (GetTileValueAt((u16) ((mPosition->x + highX) >> 12), -(mPosition->y + rowOffset) >> 12) != 0xa000) {
            result &= ~0x800000;
        }
    }
    topResult = result & ~0x400;
    hasPowerThree = player->mPower == SLOT_PLAYER_STATE_POWER_TINY;
    if (hasPowerThree) {
        topResult &= ~0x1000;
    }
    return result | RefreshContactFlags(topResult);
}

u32 TileContact::RefreshPlayerSideContacts(SlotPlayer *player) {
    s32 firstProbeX;
    u32 z;
    u32 side;
    const TileBoundsRecord *sideBounds;
    u32 sideContacts;
    u32 mirroredSideContacts;
    s32 firstProbeCount;
    s32 i;
    u32 solidSides;
    s32 sideProbeCount;
    s32 secondProbeCount;
    s32 mirroredColumnOffset;
    s32 columnOffset;
    s32 secondProbeX;
    u32 flippedSide;
    s32 wallSide;
    s32 probeY;
    s32 spanStart;
    s32 spanEnd;
    s32 maxProbeY;
    s32 probeOffset;
    u32 probeFlags;
    u32 solidBits;
    u32 hitCount;
    u32 probeResult;

    z = 0;
    sideBounds = mSideBounds;
    mSideTileRanks[2] = mSideTileRanks[0];
    mSideTileRanks[3] = mSideTileRanks[1];
    mSideTileRanks[0] = 16;
    mSideTileRanks[1] = 16;
    mSideTileValues[0] = z;
    mSideTileValues[1] = z;
    sideContacts = 0;
    mirroredSideContacts = 0;
    solidBits = 0;
    probeFlags = sideBounds->mFlags;
    if (gIsTileProbeBitsMasked != 0) {
        probeFlags &= ~0x1800;
    }
    spanEnd = sideBounds->mSecond;
    if (sideBounds->mFirst < spanEnd) {
        spanStart = sideBounds->mFirst;
    } else {
        spanStart = spanEnd;
        spanEnd = sideBounds->mFirst;
    }
    firstProbeX = mPosition->x + sideBounds->mThirdValues[0] - 0x1000;
    s32 yy = mPosition->y;
    probeY = yy + spanStart;
    maxProbeY = yy + spanEnd;
    hitCount = 0;
    firstProbeCount = 0;
    for (; probeY < maxProbeY; probeY += 0x10000) {
        if (GetSolidBitsAtPosition(firstProbeX, probeY)) {
            solidBits |= 1;
            hitCount++;
        }
        firstProbeCount++;
    }
    if (GetSolidBitsAtPosition(firstProbeX, maxProbeY)) {
        hitCount++;
        solidBits |= 1;
    }
    if (firstProbeCount + 1 == hitCount) {
        solidBits |= 0x10;
    }
    hitCount = 0;
    probeY = mPosition->y + spanStart;
    secondProbeX = mPosition->x - sideBounds->mThirdValues[0];
    secondProbeCount = 0;
    for (; probeY < maxProbeY; probeY += 0x10000) {
        if (GetSolidBitsAtPosition(secondProbeX, probeY)) {
            solidBits |= 2;
            hitCount++;
        }
        secondProbeCount++;
    }
    if (GetSolidBitsAtPosition(secondProbeX, maxProbeY)) {
        hitCount++;
        solidBits |= 2;
    }
    if (secondProbeCount + 1 == hitCount) {
        solidBits |= 0x20;
    }
    if (IsTinyPower(player->mPower)) {
        solidBits = (solidBits & 0x30) >> 4;
    }
    solidSides = solidBits & 3;
    if (solidSides == 3 || (mContactFlags & TILE_CONTACT_FLAG_BOTH_SIDES_SOLID)) {
        if (!IsPowerGiant(player->mPower)) {
            if (!(player->mExtraFlags & PLAYER_FLAG_POWER_SCALING)) {
                probeFlags |= 0x80000000;
                player->mPos.x += 0x1000;
            }
        }
    }
    columnOffset = sideBounds->mThirdValues[0];
    probeOffset = spanStart;
    wallSide = 0;
    side = 0;
    i = 8;
    hitCount = 0;
    sideProbeCount = 0;
    if (mPosDelta.mX < 0) {
        columnOffset = -0x1000 - columnOffset;
        wallSide = 1;
        side = 1;
        i = 4;
    } else if (mPosDelta.mX == 0) {
        wallSide = 2;
    }
    while (probeOffset < spanEnd) {
        probeResult = ProbeSideTile(columnOffset, probeOffset, probeFlags, side, wallSide);
        sideContacts |= probeResult;
        probeOffset += 0x10000;
        sideProbeCount++;
        if (probeResult & 12) {
            hitCount++;
        }
    }
    probeResult = ProbeSideTile(columnOffset, spanEnd, probeFlags, side, wallSide);
    if (probeResult & 12) {
        hitCount++;
    }
    sideContacts |= probeResult;
    if (sideProbeCount + 1 == hitCount) {
        sideContacts |= 16 << side;
    }
    if (sideContacts & 0x10000000) {
        sideContacts = (sideContacts & ~0x10000000) | 0x20000000;
    }
    probeResult = (this->*gFindSideContactsFunc)(probeFlags, side, 0);
    if (probeResult != 0) {
        sideContacts = probeResult;
    }
    if (mDamageFlags & TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE) {
        mDamageFlags &= ~(i | TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE);
    }
    if (mDamageFlags & i) {
        sideContacts = 0;
    }
    mirroredColumnOffset = -0x1000 - columnOffset;
    flippedSide = wallSide ^ 1;
    if (sideContacts != 0) {
        probeFlags |= 0x80000000;
    }
    probeOffset = 0;
    hitCount = 0;
    for (; spanStart < spanEnd; spanStart += 0x10000) {
        probeResult = ProbeSideTile(mirroredColumnOffset, spanStart, probeFlags, flippedSide, wallSide);
        mirroredSideContacts |= probeResult;
        if (probeResult & 12) {
            probeOffset++;
        }
        hitCount++;
    }
    probeResult = ProbeSideTile(mirroredColumnOffset, spanEnd, probeFlags, flippedSide, wallSide);
    mirroredSideContacts |= probeResult;
    if (probeResult & 12) {
        probeOffset++;
    }
    if (hitCount + 1 == probeOffset) {
        mirroredSideContacts |= 16 << flippedSide;
    }
    probeResult = (this->*gFindSideContactsFunc)(probeFlags, flippedSide, 0);
    if (probeResult != 0) {
        mirroredSideContacts = probeResult;
    }
    if (mDamageFlags & TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE) {
        mDamageFlags &= ~(((i ^ 12) & 0xff) | TILE_CONTACT_DAMAGE_FLAG_CLEARS_DAMAGE);
    }
    if (mDamageFlags & ((i ^ 12) & 0xff)) {
        mirroredSideContacts = 0;
    }
    if (solidSides == 3 && !IsPowerGiant(player->mPower) && !(player->mExtraFlags & PLAYER_FLAG_POWER_SCALING)) {
        mContactFlags |= TILE_CONTACT_FLAG_BOTH_SIDES_SOLID;
    } else if (solidBits == 0) {
        mContactFlags &= ~TILE_CONTACT_FLAG_BOTH_SIDES_SOLID;
    }
    sideContacts |= mirroredSideContacts;
    mContactFlags = mContactFlags & 0xdfdfffc0;
    z |= sideContacts & ~0x80000000;
    mContactFlags |= z;
    return z;
}

u32 TileContact::RefreshPlayerContacts(SlotPlayer *player) {
    s32 bodyMaxOffset;
    u32 result;
    u32 lineFlags;
    s32 posX;
    s32 bodyOffsetX;
    s32 posY;
    s32 t;
    u32 cornerContacts;
    mDamageKind = -1;
    result = 0;
    mDamageFlags = 0;
    mUnk_a8 &= ~2;
    if ((u32) (gCourseFrames - gContactStamp) > 1) {
        mPrevPos.mX = player->mPrevPos.x;
        mPrevPos.mY = player->mPrevPos.y;
    }
    mPosDelta.mX = mPosition->x - mPrevPos.mX;
    mPosDelta.mY = mPosition->y - mPrevPos.mY;
    t = mPosDelta.mY;
    if (t > 0) {
        if (t < 0x1000) {
            mPosDelta.mY = 0x1000;
        }
    } else {
        if (t > -0x1000) {
            mPosDelta.mY = -0x1000;
        }
    }
    mSlopeAngle = 0;
    result |= RefreshPlayerTopContacts(player);
    result |= RefreshPlayerSideContacts(player);
    if (mContactFlags & 3) {
        if (mLineAttachment != NULL) {
            lineFlags = 0;
            if (mVelocity->y > 0) {
                lineFlags |= 1;
            }
            if (mLineAttachment->TryKeepFoundLine(result & TILE_CONTACT_TOP_MASK, lineFlags, 0) == 0) {
                mContactFlags &= ~TILE_CONTACT_FLAG_LINE_FOUND;
            }
        }
    }
    mBodyOnNet = 0;
    bodyMaxOffset = mBodyBounds->mSecond;
    posX = mBodyBounds->mFirst;
    if (posX >= bodyMaxOffset) {
        bodyMaxOffset = posX;
    }
    posY = mPosition->y;
    bodyOffsetX = mBodyBounds->mThirdValues[0];
    posX = mPosition->x;
    t = posY + bodyMaxOffset;
    cornerContacts =
        ProbeBodyCornerTiles(t, posY + 0x1000, posX + bodyOffsetX, posX - (bodyOffsetX + 0x1000));
    if ((u8) (mUnk_a8 & 1) && cornerContacts != 0) {
        if (mVelocity->y > 0) {
            if ((cornerContacts & 0x30000) == 0) {
                mPosition->y = -((0xf000 - t & -0x10000) + bodyMaxOffset);
                cornerContacts |= 0x30000;
            }
        }
    }
    result |= cornerContacts;
    mContactFlags &= ~0xf0000;
    mContactFlags |= cornerContacts;
    mPrevPos.mX = mPosition->x;
    t = mPosition->y;
    mPrevPos.mY = t;
    SetContactStamp();
    return result;
}

u32 TileContact::ProbeBodyCornerTiles(s32 rowTop, s32 rowBottom, s32 columnRight, s32 columnLeft) {
    s32 leftColumnCopy;
    u32 result;
    s32 tileColumnRight;
    s32 tileRowBottom;
    s32 tileColumnLeft;
    u32 tileValue;
    s32 tileRowTop;
    s32 tileBit;
    tileRowTop = -(rowTop >> 12);
    tileColumnRight = columnRight >> 12;
    result = 0;
    tileValue = GetTileValueAt((u16) tileColumnRight, (u16) tileRowTop);
    if (tileValue & 0x4000000) {
        result |= 0x20000;
        if (tileValue >= 0x4000002) {
            mBodyOnNet = 1;
        }
    }
    tileRowBottom = -(rowBottom >> 12);
    tileValue = GetTileValueAt((s64) ((u16) tileColumnRight), (u16) tileRowBottom);
    if (tileValue & 0x4000000) {
        result |= 0x80000;
        if (tileValue >= 0x4000002) {
            mBodyOnNet = 1;
        }
    }
    tileColumnLeft = columnLeft >> 12;
    tileValue = GetTileValueAt((u16) tileColumnLeft, (u16) tileRowTop);
    if (tileValue & 0x4000000) {
        result |= 0x10000;
        if (tileValue >= 0x4000002) {
            mBodyOnNet = 1;
        }
    }
    leftColumnCopy = (u16) tileColumnLeft;
    tileValue = GetTileValueAt(leftColumnCopy, (u16) tileRowBottom);
    tileBit = tileValue & 0x4000000;
    if (tileBit) {
        result |= 0x40000;
        if (tileValue >= 0x4000002) {
            mBodyOnNet = 1;
        }
    }
    return result;
}

u32 TileContact::RefreshTopContactWithLine() {
    u32 contactBits;

    contactBits = 0;
    mDamageKind = -1;
    contactBits |= RefreshTopContactFlags(0);
    if (mLineAttachment != NULL) {
        if (mLineAttachment->TryFindLine(contactBits, 0, 0)) {
            contactBits |= TILE_CONTACT_FLAG_LINE_FOUND;
            mContactFlags |= TILE_CONTACT_FLAG_LINE_FOUND;
        }
    }
    return contactBits;
}

u32 TileContact::RefreshSideContactFlagsAndStorePrev(s32 *velocityPtr, u32 extraFlags) {
    u32 result = 0;
    result |= RefreshSideContactFlags(velocityPtr, extraFlags);
    mPrevPos.mX = mPosition->x;
    return result;
}

u32 TileContact::SetupFromPointers(Vector *position, Vector *velocity, s8 *ownerSlotPtr,
                                   const TileBoundsRecord *topBounds, const TileBoundsRecord *undersideBounds,
                                   const TileBoundsRecord *sideBounds, LineAttachment *lineAttachment, u8 layer) {
    u32 contactBits;

    mLineAttachment = lineAttachment;
    lineAttachment->SetupPosition(position, layer);
    lineAttachment->mTileContact = this;
    SetBoundsFromPointers(position, velocity, ownerSlotPtr, topBounds, undersideBounds, sideBounds, NULL);
    mDamageKind = -1;
    contactBits = 0;
    contactBits |= RefreshTopContactFlags(0);
    if (mLineAttachment != NULL) {
        if (mLineAttachment->TryFindLine(contactBits, 0, 0)) {
            mContactFlags |= TILE_CONTACT_FLAG_LINE_FOUND;
        }
    }
    RefreshContactFlags(0);
    RefreshSideContactFlags(NULL, 0);
    return mContactFlags;
}

void TileContact::SetSlopeFollowAndDirection(u8 followActive, u8 direction) {
    if (mSlopeFollowActive == 0 && followActive != 0) {
        SetCrawlSideAndDirection(0, direction);
    }
    mCrawlDirection = direction;
    mSlopeFollowActive = followActive;
}

void TileContact::SetCrawlSideAndDirection(u8 crawlSide, u8 crawlDirection) {
    mCrawlSide = crawlSide;
    mCrawlDirection = crawlDirection;
    mSlopeAngle = crawlSide << 14;
    SetCrawlTileFromPosition(this, mPosition->x, mPosition->y);
}

void TileContact::ReverseCrawlAt(PlaneVector *target) {
    PlaneVector newPos(*target);
    PlaneVector oldPos(*(PlaneVector *) mPosition);
    switch (mCrawlSide) {
        case TILE_CONTACT_CRAWL_SIDE_TOP:
            if (oldPos.mY != newPos.mY) {
                if (oldPos.mY > newPos.mY) {
                    if ((oldPos.mX & 0xffff) < 0x8000) {
                        if (oldPos.mX >= newPos.mX) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                        }
                    } else {
                        if (oldPos.mX > newPos.mX) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                        }
                    }
                } else {
                    if (oldPos.mX > newPos.mX) {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                    } else {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                    }
                }
            }
            break;
        case TILE_CONTACT_CRAWL_SIDE_RIGHT:
            if (oldPos.mX != newPos.mX) {
                if (oldPos.mX > newPos.mX) {
                    if (oldPos.mY > newPos.mY) {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                    } else {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                    }
                } else {
                    if (((-oldPos.mY) & 0xffff) < 0x8000) {
                        if (oldPos.mY > newPos.mY) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                        }
                    } else {
                        if (oldPos.mY >= newPos.mY) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                        }
                    }
                }
            }
            break;
        case TILE_CONTACT_CRAWL_SIDE_UNDERSIDE:
            if (oldPos.mY != newPos.mY) {
                if (oldPos.mY < newPos.mY) {
                    if ((oldPos.mX & 0xffff) < 0x8000) {
                        if (oldPos.mX >= newPos.mX) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                        }
                    } else {
                        if (oldPos.mX > newPos.mX) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                        }
                    }
                } else {
                    if (oldPos.mX > newPos.mX) {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
                    } else {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
                    }
                }
            }
            break;
        case TILE_CONTACT_CRAWL_SIDE_LEFT:
            if (oldPos.mX != newPos.mX) {
                if (oldPos.mX < newPos.mX) {
                    if (oldPos.mY >= newPos.mY) {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                    } else {
                        mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                    }
                } else {
                    if (((-oldPos.mY) & 0xffff) < 0x8000) {
                        if (oldPos.mY > newPos.mY) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                        }
                    } else {
                        if (oldPos.mY >= newPos.mY) {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                        } else {
                            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                        }
                    }
                }
            }
            break;
    }
    mPosition->x = newPos.mX;
    mPosition->y = newPos.mY;
    mCrawlDirection ^= 1;
    SetCrawlSideAndDirection(mCrawlSide, mCrawlDirection);
}

u32 TileContact::AdvanceCrawl() {
    u32 result;
    u32 positionX;
    u32 positionY;
    u16 tileColumn;
    u16 tileRow;

    mDamageKind = -1;
    positionY = mPosition->y;
    positionX = mPosition->x;
    tileColumn = (positionX & ~0xffff) >> 12;
    tileRow = (-positionY & ~0xffff) >> 12;
    result = 0;
    if (tileColumn != mCrawlTileColumn || tileRow != mCrawlTileRow) {
        result = (this->*gCornerAdvanceBySide[mCrawlSide])();
    }
    if (result != 0) {
        return result;
    }
    return (this->*gCrawlAdvanceBySide[mCrawlSide])();
}

u32 TileContact::AdvanceCrawlTop() {
    u32 requestFlags;
    u32 result;

    mDamageFlags &= ~TILE_CONTACT_DAMAGE_FLAG_TOP;
    requestFlags = mTopBounds->mFlags & ~0x7c00000;
    result = SnapToTopSlope(requestFlags, 0);
    if (result == 0) {
        mSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
        result = ProbeTopTile(0, 0, requestFlags);
    }
    mContactFlags &= 0x6fffe0bf;
    mContactFlags |= result;
    if (result != 0) {
        mSlopeAngle = gSlopeAnglesByShape[mSlopeIndex].mAngle;
        SetCrawlTileFromPosition(this, mPosition->x, mPosition->y);
    }
    return result;
}

u32 TileContact::AdvanceCornerTop() {
    u32 result;
    s32 savedY;
    u16 x;
    u16 y;
    u32 tileValue;
    u32 posX;
    u32 posY;

    posY = mPosition->y;
    posX = mPosition->x;
    x = (posX & ~0xffff) >> 12;
    y = (-posY & ~0xffff) >> 12;
    result = 0;
    if (y < mCrawlTileRow) {
        tileValue = GetTileValueAt(x, y);
    } else {
        tileValue = GetTileValueAt(x, y - 16);
    }
    if (tileValue & 0x08190000) {
        if (mCrawlDirection != 0) {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
            mPosition->x = 0xffff + (x << 12);
            mSlopeAngle = -0x4000;
            result = 2;
        } else {
            result = 1;
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
            mPosition->x = 0xfff + (x << 12);
            mSlopeAngle = 0x4000;
        }
        if (y < mCrawlTileRow) {
            SetCrawlTile(this, x, y);
        } else {
            mPosition->y = -((y << 12) - 1);
            SetCrawlTile(this, x, y - 1);
        }
    } else if (y < mCrawlTileRow && (GetTileValueAt(x, mCrawlTileRow) & 0x88b90000)) {
        savedY = mPosition->y;
        mPosition->y = savedY - 0x10000;
        result = AdvanceCrawlTop();
        if (result == 0) {
            mPosition->y = savedY;
        }
        SetCrawlTile(this, x, mCrawlTileRow);
    } else if ((GetTileValueAt(x, y) & 0x88b90000) == 0) {
        if (mCrawlDirection != 0) {
            result = 1;
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
            mPosition->x = mCrawlTileColumn << 12;
            mSlopeAngle = 0x4000;
        } else {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
            mPosition->x = 0xffff + (mCrawlTileColumn << 12);
            mSlopeAngle = -0x4000;
            result = 2;
        }
        mPosition->y = -(y << 12);
        SetCrawlTile(this, mCrawlTileColumn, y);
    }
    return result;
}

u32 TileContact::AdvanceCrawlUnderside() {
    u32 requestFlags;
    u32 result;

    gLastTileBlockRow = 0xffff;
    gLastTileBlockColumn = 0xffff;
    mDamageFlags &= ~TILE_CONTACT_DAMAGE_FLAG_UNDERSIDE;
    requestFlags = mUndersideBounds->mFlags;
    result = ForceSnapToUndersideSlope(requestFlags & ~0x7c00000);
    if (result == 0) {
        requestFlags &= ~0x7c00000;
        mUndersideSlopeIndex = TILE_CONTACT_SLOPE_INDEX_FLAT;
        result = ProbeUndersideTile(0, 0, requestFlags);
        SnapBelowUndersideTile(result, 0, requestFlags);
    }
    mContactFlags &= 0x7fff1fff;
    mContactFlags |= result;
    if (result != 0) {
        mSlopeAngle = gUndersideSlopeAngles[mUndersideSlopeIndex * 2];
        SetCrawlTileFromPosition(this, mPosition->x, mPosition->y);
    }
    return result;
}

u32 TileContact::AdvanceCornerUnderside() {
    u32 result;
    s32 t;
    u16 x;
    u16 y;
    u32 tileValue;
    u32 posX;
    u32 posY;

    posY = mPosition->y;
    posX = mPosition->x;
    x = (posX & ~0xffff) >> 12;
    y = (-posY & ~0xffff) >> 12;
    result = 0;
    if (y > mCrawlTileRow) {
        tileValue = GetTileValueAt(x, y);
    } else {
        tileValue = GetTileValueAt(x, y + 16);
    }
    if (tileValue & 0x08190000) {
        if (mCrawlDirection != 0) {
            result = 1;
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
            mPosition->x = x << 12;
            mSlopeAngle = 0x4000;
        } else {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
            mPosition->x = 0xffff + (x << 12);
            mSlopeAngle = -0x4000;
            result = 2;
        }
        if (y > mCrawlTileRow) {
            SetCrawlTile(this, x, y);
        } else {
            t = y + 16;
            mPosition->y = -t << 12;
            SetCrawlTile(this, x, t);
        }
    } else if (y > mCrawlTileRow && GetTileValueAt(x, y) == 0 && (GetTileValueAt(x, mCrawlTileRow) & 0x48d90000)) {
        t = mPosition->y;
        mPosition->y = t + 0x10000;
        result = AdvanceCrawlUnderside();
        if (result == 0) {
            mPosition->y = t;
        }
        SetCrawlTile(this, x, mCrawlTileRow);
    } else if ((GetTileValueAt(x, y) & 0x48d90000) == 0) {
        if (mCrawlDirection != 0) {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_LEFT;
            mPosition->x = 0xffff + (mCrawlTileColumn << 12);
            mSlopeAngle = -0x4000;
            result = 2;
        } else {
            result = 1;
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_RIGHT;
            mPosition->x = mCrawlTileColumn << 12;
            mSlopeAngle = 0x4000;
        }
        mPosition->y = -(0xffff + (y << 12));
        SetCrawlTile(this, mCrawlTileColumn, y);
    }
    return result;
}

u32 TileContact::AdvanceCrawlRight() {
    u32 result;

    mDamageFlags &= ~TILE_CONTACT_DAMAGE_FLAG_SIDE_ZERO;
    mPosition->x += 0x1000;
    result = ProbeSideTile(0, 0, mSideBounds->mFlags & ~0x7c00000, 0, 0);
    mContactFlags &= ~0x80000003;
    mContactFlags |= result;
    if (result != 0) {
        mPosition->x &= -0x1000;
        mSlopeAngle = 0x4000;
        SetCrawlTileFromPosition(this, mPosition->x, mPosition->y);
    }
    return result;
}

u32 TileContact::AdvanceCornerRight() {
    u32 result;
    u16 x;
    u16 y;
    u32 crawlDirection;
    s32 neighborColumn;
    u32 posX;
    u32 posY;

    posX = mPosition->x;
    posY = mPosition->y;
    x = (posX & ~0xffff) >> 12;
    y = (-posY & ~0xffff) >> 12;
    neighborColumn = x - 16;
    crawlDirection = mCrawlDirection;
    result = 0;
    if (gCornerRightNeighborMasks[crawlDirection] & GetTileValueAt((u16) neighborColumn, y)) {
        if (crawlDirection != 0) {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
            mPosition->y = -y << 12;
            mSlopeAngle = 0;
            result = 0x100;
        } else {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
            mPosition->y = -(0xffff + (y << 12));
            mSlopeAngle = -0x8000;
            result = 0x2000;
        }
        mPosition->x = (x << 12) - 1;
        SetCrawlTile(this, neighborColumn, y);
    } else {
        crawlDirection = mCrawlDirection;
        if (gCornerRightOwnTileMasks[crawlDirection] & GetTileValueAt(x, y)) {
            if (crawlDirection == 0) {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                mSlopeAngle = 0;
                result = 0x100;
            } else {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                mSlopeAngle = -0x8000;
                result = 0x2000;
            }
            mPosition->x = x << 12;
            SetCrawlTile(this, x, mCrawlTileRow);
        } else if ((GetTileValueAt(x, y) & 0x08190000) == 0) {
            if (mCrawlDirection != 0) {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                mPosition->y = -(0xffff + (mCrawlTileRow << 12));
                mSlopeAngle = -0x8000;
                result = 0x2000;
            } else {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                mPosition->y = -mCrawlTileRow << 12;
                mSlopeAngle = 0;
                result = 0x100;
            }
            mPosition->x = x << 12;
            SetCrawlTile(this, x, mCrawlTileRow);
        }
    }
    return result;
}

u32 TileContact::AdvanceCrawlLeft() {
    u32 result;

    mDamageFlags &= ~TILE_CONTACT_DAMAGE_FLAG_SIDE_NONZERO;
    mPosition->x -= 0x1000;
    result = ProbeSideTile(0, 0, mSideBounds->mFlags & ~0x7c00000, 1, 1);
    mContactFlags &= ~0x80000003;
    mContactFlags |= result;
    if (result != 0) {
        mPosition->x &= -0x1000;
        mPosition->x |= 0xfff;
        mSlopeAngle = -0x4000;
        SetCrawlTileFromPosition(this, mPosition->x, mPosition->y);
    }
    return result;
}

u32 TileContact::AdvanceCornerLeft() {
    u32 result;
    u16 x;
    u16 y;
    u32 crawlDirection;
    s32 neighborColumn;
    u32 posX;
    u32 posY;

    posX = mPosition->x;
    posY = mPosition->y;
    x = (posX & ~0xffff) >> 12;
    y = (-posY & ~0xffff) >> 12;
    neighborColumn = x + 16;
    crawlDirection = mCrawlDirection;
    result = 0;
    if (gCornerLeftNeighborMasks[crawlDirection] & GetTileValueAt((u16) neighborColumn, y)) {
        if (crawlDirection != 0) {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
            mPosition->y = -(0xffff + (y << 12));
            mSlopeAngle = -0x8000;
            result = 0x2000;
        } else {
            mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
            mPosition->y = -y << 12;
            mSlopeAngle = 0;
            result = 0x100;
        }
        mPosition->x = (x << 12) + 0x10000;
        SetCrawlTile(this, neighborColumn, y);
    } else {
        crawlDirection = mCrawlDirection;
        if (gCornerLeftOwnTileMasks[crawlDirection] & GetTileValueAt(x, y)) {
            if (crawlDirection != 0) {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                mSlopeAngle = 0;
                result = 2;
            } else {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                mSlopeAngle = -0x8000;
                result = 1;
            }
            mPosition->x = 0xffff + (x << 12);
            SetCrawlTile(this, x, mCrawlTileRow);
        } else if ((GetTileValueAt(x, y) & 0x08190000) == 0) {
            if (mCrawlDirection != 0) {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_TOP;
                mPosition->y = -mCrawlTileRow << 12;
                result = 2;
                mSlopeAngle = 0;
            } else {
                mCrawlSide = TILE_CONTACT_CRAWL_SIDE_UNDERSIDE;
                mPosition->y = -(0xffff + (mCrawlTileRow << 12));
                mSlopeAngle = -0x8000;
                result = 1;
            }
            mPosition->x = 0xffff + (x << 12);
            SetCrawlTile(this, x, mCrawlTileRow);
        }
    }
    return result;
}

void SetCrawlTileFromPosition(TileContact *tileContact, s32 posX, s32 posY) {
    tileContact->mCrawlTileColumn = (u32) (posX & 0xffff0000) >> 12;
    tileContact->mCrawlTileRow = (u32) (-posY & 0xffff0000) >> 12;
}

void SetCrawlTile(TileContact *tileContact, u16 column, u16 row) {
    tileContact->mCrawlTileColumn = column & 0xfffff0;
    tileContact->mCrawlTileRow = row & 0xfffff0;
}

u32 TileContact::GetBestTileType() {
    return (u16) (mBestTileValue & 0xf000);
}

u32 TileContact::GetUndersideTileType() {
    return (u16) (mUndersideTileValue & 0xf000);
}

u32 TileContact::GetSideTileType(u32 sideIndex) {
    return (u16) (mSideTileValues[sideIndex] & 0xf000);
}

s32 TileContact::GetSlopeShapeIndex() {
    s16 shapeIndex = mSlopeIndex;
    if ((mContactFlags & TILE_CONTACT_FLAG_LINE_FOUND) && mLineAttachment != NULL) {
        s16 lineAngle = mLineAttachment->mAngle;
        if (lineAngle < 0) {
            shapeIndex = -lineAngle;
        } else {
            shapeIndex = lineAngle;
        }
        if (shapeIndex < 0x975) {
            shapeIndex = 10;
        } else if (shapeIndex < 0x1975) {
            if (lineAngle > 0) {
                shapeIndex = 2;
            } else {
                shapeIndex = 4;
            }
        } else if (shapeIndex < 0x268b) {
            if (lineAngle > 0) {
                shapeIndex = 0;
            } else {
                shapeIndex = 1;
            }
        } else {
            if (lineAngle > 0) {
                shapeIndex = 6;
            } else {
                shapeIndex = 8;
            }
        }
    }
    return shapeIndex;
}

BOOL TileContact::GetSlopeClass() {
    return GetSlopeClassForAngle(GetSlopeAngle(0));
}

u32 GetSlopeClassForAngle(s16 angle) {
    if (angle < 0) {
        angle = -angle;
    }
    if (angle < 0x4fd) {
        return 0;
    }
    if (angle < 0xe72) {
        return 1;
    }
    if (angle < 0x1975) {
        return 2;
    }
    if (angle < 0x268b) {
        return 3;
    }
    return 4;
}

BOOL TileContact::GetSlopeSide() {
    return GetSlopeAngle(0) > 0;
}

u8 TileContact::IsUphillToward(u32 facingIndex) {
    u8 result = GetSlopeSide();
    if (facingIndex) {
        result ^= 1;
    }
    return result;
}

u8 TileContact::LookupShapeUphill(u32 facingIndex, u32 slopeShape) {
    s16 angle = gSlopeAnglesByShape[slopeShape].mAngle;
    u8 result = 0;
    if (angle == 0) {
        return TILE_CONTACT_UPHILL_KIND_NO_SLOPE;
    }
    if (angle > 0) {
        result = TILE_CONTACT_UPHILL_KIND_UPHILL;
    }
    if (facingIndex) {
        result ^= 1;
    }
    return result;
}

s32 TileContact::LookupSlopeClassScale() {
    return gSlopeClassScales[GetSlopeClass()];
}

s16 TileContact::GetSlopeAngle(u32 facingIndex) {
    s16 angle = (&gSlopeAnglesByShape[mSlopeIndex].mAngle)[facingIndex];
    if ((mContactFlags & TILE_CONTACT_FLAG_LINE_FOUND) && mLineAttachment != NULL) {
        if (mLineAttachment->GetLineOrFoundLine() != NULL &&
            (u16) (mLineAttachment->GetLineOrFoundLine()->mLineFlags & POINT_LINE_FLAG_ZERO_SLOPE_ANGLE)) {
            angle = 0;
        } else {
            angle = mLineAttachment->mAngle;
            if (facingIndex != 0) {
                angle = -angle;
            }
        }
    }
    return angle;
}

u32 TileContact::GetSlopeDirectionAngle(u8 addHalfTurn) {
    s16 angle = GetSlopeAngle(0);
    if (addHalfTurn != 0) {
        angle += 0x8000;
    }
    return angle;
}

s32 TileContact::LookupSlopeAccelerationScale(u32 columnIndex) {
    return gSlopeAccelerationScales[GetSlopeShapeIndex()][columnIndex];
}

s32 TileContact::LookupSlopeBrakeScale(u32 columnIndex) {
    return gSlopeBrakeScales[GetSlopeShapeIndex()][columnIndex];
}

s32 TileContact::LookupSlopeNormalScale(u32 columnIndex) {
    return ((const s32(*)[6]) & gSlopeRunScales[0][2])[GetSlopeShapeIndex()][columnIndex];
}

s32 TileContact::LookupSlopeRunScale(u32 columnIndex) {
    return gSlopeRunScales[GetSlopeShapeIndex()][columnIndex];
}

// Down pipe tile at the owner position: with a Vector it writes the block x and a y from the owner; looks up the entry.
u32 TileContact::ProbePipeEntranceBelow(Vector *position) {
    u32 result;
    s32 highX;
    s32 posY;
    s32 k;
    u32 tileValue;
    s32 x;
    s32 lowX;
    s32 posX;
    s32 posZ;
    const TileBoundsRecord *topBounds = mTopBounds;
    u16 tileColumn;
    highX = topBounds->mSecond;
    x = topBounds->mFirst;
    result = 0;
    if (x < highX) {
        lowX = x;
    } else {
        lowX = highX;
        highX = x;
    }
    if (highX - lowX > 0x1f000) {
        return 0;
    }
    posX = mPosition->x;
    k = 16;
    posY = mPosition->y;
    posZ = mPosition->z;
    tileColumn = posX + lowX >> 12;
    tileValue = GetTileValueAt(tileColumn, -posY >> 12) & ~0xe0;
    if (tileValue == 0x01010000) {
        k = 32;
    } else if (tileValue == 0x01010010) {
        if (mOwnerSlot < 0) {
            return 0;
        }
        BOOL isTiny = GetObjectBySlot(mOwnerSlot)->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (!isTiny) {
            return 0;
        }
    } else if (tileValue != 0x01010001) {
        return 0;
    }
    if (position == NULL) {
        return 1;
    }
    {
        u16 blockColumn = k + (tileColumn & 0xfff0);
        if ((u16) (posX + highX >> 12) < blockColumn) {
            if (tileValue == 0x01010010) {
                position->x = (s16) blockColumn - 8 << 12;
            } else {
                position->x = (s16) blockColumn - 16 << 12;
            }
            position->y = posY;
            position->z = posZ;
            result = ResolveEntryAtPositionForSlot(position->x, position->y, mOwnerSlot);
            if (result != 0) {
                if (result == 1) {
                    SetSlotEntryById(gEntryId, mOwnerSlot);
                    if (tileValue == 0x01010010) {
                        position->y -= 0x10000;
                    } else {
                        position->y -= 0x20000;
                    }
                }
                if (tileValue == 0x01010010) {
                    result |= 0x10;
                }
            }
        }
    }
    return result;
}

// Up pipe tile above the underside bounds: writes the snapped position and looks up the course entry.
u32 TileContact::ProbePipeEntranceAbove(Vector *position) {
    u32 result = 0;
    u32 tileValue;
    s32 posY;
    s32 posZ;
    const TileBoundsRecord *undersideBounds = mUndersideBounds;
    s32 highX = undersideBounds->mSecond;
    s32 x = undersideBounds->mFirst;
    s32 lowX;
    u16 tileColumn;
    u16 tileRow;
    s32 posX;
    s32 k;
    if (x < highX) {
        lowX = x;
    } else {
        lowX = highX;
        highX = x;
    }
    if (highX - lowX > 0x1f000) {
        return 0;
    }
    posX = mPosition->x;
    posY = mPosition->y;
    posZ = mPosition->z;
    tileColumn = posX + lowX >> 12;
    tileColumn = (u16) tileColumn;
    tileRow = -(posY + undersideBounds->mThirdValues[0] + 0x1000) >> 12;
    k = 16;
    tileValue = GetTileValueAt(tileColumn, tileRow) & ~0xe0;
    tileValue = (s32) tileValue;
    if (tileValue == 0x01010002) {
        k = 32;
    } else if (tileValue == 0x01010012) {
        if (mOwnerSlot < 0) {
            return 0;
        }
        BOOL isTiny = GetObjectBySlot(mOwnerSlot)->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (!isTiny) {
            return 0;
        }
    } else if (tileValue != 0x01010003) {
        return 0;
    }
    {
        u16 blockColumn = k + (tileColumn & 0xfff0);
        if ((u16) (posX + highX >> 12) < blockColumn) {
            if (tileValue == 0x01010012) {
                position->x = (s16) blockColumn - 8 << 12;
            } else {
                position->x = (s16) blockColumn - 16 << 12;
            }
            position->y = -(tileRow & 0xfff0) << 12;
            position->z = posZ;
            result = ResolveEntryAtPositionForSlot(position->x, position->y, mOwnerSlot);
            if (result != 0) {
                if (result == 1) {
                    SetSlotEntryById(gEntryId, mOwnerSlot);
                }
                position->y -= 0x10000;
                if (tileValue == 0x01010012) {
                    result |= 0x10;
                }
            }
        }
    }
    return result;
}

// Side pipe tile beside the owner, on the side the argument gives: writes the tile x and owner y, looks up the entry.
u32 TileContact::ProbePipeEntranceSide(Vector *position, s32 facing) {
    const TileBoundsRecord *sideBounds = mSideBounds;
    s32 x;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 offsetX;
    s32 lowY;
    u32 bothProbesTileValue;
    u32 highProbeTileValue;
    u32 tinyOnlyTileValue;
    u32 tileValue;
    s32 highY;
    u32 result;
    s32 probeX;
    s32 tileY;
    s32 tileColumn;
    highY = sideBounds->mSecond;
    x = sideBounds->mFirst;
    if (x < highY) {
        lowY = x;
    } else {
        lowY = highY;
        highY = x;
    }
    offsetX = sideBounds->mThirdValues[0] + 0x1000;
    posX = mPosition->x;
    posY = mPosition->y;
    posZ = mPosition->z;
    bothProbesTileValue = 0x01010009;
    highProbeTileValue = 0x01010008;
    tinyOnlyTileValue = 0x01010018;
    if (facing != 0) {
        highProbeTileValue = 0x0101000a;
        bothProbesTileValue = 0x0101000b;
        tinyOnlyTileValue = 0x0101001a;
        offsetX = -0x1000 - offsetX;
    }
    probeX = posX + offsetX;
    tileColumn = probeX >> 12;
    tileY = (posY + lowY) >> 12;
    tileValue = ((u32(*)(u16, u16)) GetTileValueAt)(tileColumn, -tileY) & ~0xe0;
    if (tileValue == tinyOnlyTileValue) {
        if (mOwnerSlot < 0) {
            return 0;
        }
        BOOL isTinyAtLowY = GetObjectBySlot(mOwnerSlot)->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (!isTinyAtLowY) {
            return 0;
        }
    } else if (tileValue != bothProbesTileValue) {
        return 0;
    }
    tileY = (posY + highY) >> 12;
    tileValue = ((u32(*)(u16, u16)) GetTileValueAt)(tileColumn, -tileY) & ~0xe0;
    if (tileValue == tinyOnlyTileValue) {
        if (mOwnerSlot < 0) {
            return 0;
        }
        BOOL isTinyAtHighY = GetObjectBySlot(mOwnerSlot)->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (!isTinyAtHighY) {
            return 0;
        }
    } else if (tileValue != highProbeTileValue && tileValue != bothProbesTileValue) {
        return 0;
    }
    position->x = probeX & 0xffff0000;
    position->y = posY;
    position->z = posZ;
    result = ResolveEntryAtPositionForSlot(position->x, position->y + 0x1000, mOwnerSlot);
    if (result != 0) {
        if (result == 1) {
            SetSlotEntryById(gEntryId, mOwnerSlot);
        }
        if (tileValue == tinyOnlyTileValue) {
            position->x += 0x8000;
            result |= 0x10;
        } else if (facing == 0) {
            position->x += 0x10000;
        }
    }
    return result;
}

// Door tile at the owner x on the top row: writes the tile x plus a table offset, returns a table value by low byte.
u32 TileContact::ProbeDoorEntrance(Vector *position) {
    s32 x;
    s32 y;
    s32 z;
    u32 tileValue;
    Vector *contactPos = mPosition;
    y = contactPos->y;
    x = contactPos->x;
    z = contactPos->z;
    tileValue = GetTileValueAt((u16) (x >> 12), (u16) (-(y + mTopBounds->mThirdValues[0] + 0x1000) >> 12));
    if ((tileValue & 0x1000000) && !(tileValue & 0x10000)) {
        if (tileValue == 0x01000002) {
            if (mOwnerSlot < 0) {
                return 0;
            }
            BOOL isTiny = GetObjectBySlot(mOwnerSlot)->mPower == SLOT_PLAYER_STATE_POWER_TINY;
            if (!isTiny) {
                return 0;
            }
        }
        position->x = x & 0xffff0000;
        position->y = y;
        position->z = z;
        position->x += gOffsetXByTileValue[tileValue & 0xff];
        if (ResolveEntryAtPositionForSlot(position->x, position->y + 0x1000, mOwnerSlot) != 0) {
            SetSlotEntryById(gEntryId, mOwnerSlot);
            return gDoorEntranceResultByTileValue[tileValue & 0xff];
        }
    }
    return 0;
}

void NopAfterFogInit() {}

BOOL IsSolidAtWrappedPosition(s32 posX, s32 posY) {
    return GetTileBitsAtWrappedPos(posX, posY, 0x08990000);
}

BOOL IsSolidOrInsideAnyBounds(u32 posX, s32 posY) {
    if (GetTileBitsAtWrappedPos(posX, posY, 0x08990000)) {
        return TRUE;
    }
    if (IsPointInsideAnyBoundsWithFilter(posX, posY, 0)) {
        return TRUE;
    }
    return FALSE;
}

u32 GetTileBitsAtWrappedPos(u32 posX, s32 posY, u32 mask) {
    u32 tileValue = GetTileValueAt(((posX & gWrapMask) << 4) >> 16, -posY >> 12);
    return tileValue & mask;
}

u32 GetSolidBitsAtPosition(s32 posX, s32 posY) {
    u16 x = posX >> 12;
    u16 y = -posY >> 12;
    u32 tileValue = GetTileValueAt(x, y);
    if (gIsTileProbeBitsMasked != 0) {
        if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
            tileValue &= ~0x10000;
        }
        tileValue &= ~0x1c0000;
    }
    if (!(tileValue & 0x8000000)) {
        return tileValue & 0x08990000;
    }
    return tileValue & (1 << ((x & 8) >> 3) + ((y & 8) >> 2));
}

u32 GetTileBitsAlongSpan(u32 startX, s32 posY, s32 spanLength, u32 mask) {
    s32 stepCount = spanLength / 0x10000;
    u32 cursorX;
    s32 i;
    u32 tileBits;
    for (cursorX = startX, i = 0; i < stepCount; i++, cursorX += 0x10000) {
        tileBits = GetTileBitsAtWrappedPos(cursorX, posY, mask);
        if (tileBits) {
            return tileBits;
        }
    }
    return GetTileBitsAtWrappedPos(startX + spanLength, posY, mask);
}

void Collider::ProbeTilesInRect(u32 requestFlags, u8 direction, s8 ownerSlot, u8 ownerGroup) {
    u16 leftColumn;
    u16 widthSpan;
    u16 heightSpan;
    s32 tileRunCreated;
    u16 j;
    u16 i;
    WorldObject *object;
    u32 tileRunBits;
    u32 breakBlockBits;
    u32 attackSoundBits;
    u32 timedTileWriteBits;
    u32 coinCollectBits;
    u32 strikeBlockBits;
    u32 strikeRequestBits;
    u32 flaggedTileRequestBits;
    s32 centerY;
    s32 blockY;
    u32 tileValue;
    u16 x;
    u16 y;
    s32 blockColumn;
    s32 tableKind;
    s8 objectSlot;
    object = mOwner;
    tileRunCreated = 0;
    y = -(object->mPos.y + mParams.mOffsetY + mParams.mHalfHeight) >> 12;
    leftColumn = (object->mPos.x + mParams.mOffsetX - mParams.mHalfWidth) >> 12;
    widthSpan = mParams.mHalfWidth >> 11;
    heightSpan = mParams.mHalfHeight >> 11;
    tileRunBits = requestFlags & 0x1800;
    breakBlockBits = requestFlags & 0x2000;
    attackSoundBits = requestFlags & 0x4000000;
    timedTileWriteBits = requestFlags & 0x200000;
    coinCollectBits = requestFlags & 0x100000;
    strikeBlockBits = requestFlags & 0x400000;
    strikeRequestBits = requestFlags & 0x2000000;
    flaggedTileRequestBits = requestFlags & 0x8000000;
    Vector tilePos;
    for (j = 0; j <= heightSpan; j += 16) {
        i = 0;
        x = leftColumn;
        centerY = -(((y & 0xfff0) + 8) << 12);
        blockY = -((y & 0xfff0) << 12);
        for (; i <= widthSpan; x += 16, i += 16) {
            tileValue = GetTileValueAt(x, y);
            tilePos.y = centerY;
            tilePos.z = 0;
            blockColumn = x & 0xfff0;
            tilePos.x = (blockColumn + 8) << 12;
            if ((tileValue & 0x01010000) == 0x01010000 && tileRunBits != 0 && tileRunCreated == 0) {
                tileRunCreated = 1;
                CreateTileRun(tileValue, x, y, direction, ownerSlot);
            }
            if (breakBlockBits != 0 && (tileValue & 0x1c0000) != 0) {
                tableKind = 1;
                if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                    tableKind = 0;
                }
                if (tileValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                    tableKind = 2;
                }
                WriteTileAndBreakBlock(blockColumn << 12, blockY, tileValue & 0xff, tableKind, direction, ownerSlot,
                                       ownerGroup);
                if (ownerGroup == 1) {
                    AddGaugeValueClamped(ownerSlot, 10);
                }
                if (attackSoundBits != 0) {
                    StartSoundId(SE_PLY_STAR_ATTACK, &tilePos);
                }
            } else if (tileValue >= 40 && tileValue < 43) {
                if (timedTileWriteBits != 0) {
                    gTileMapView->QueueTileWriteWithTimer(tileValue, x, y);
                }
            } else if (tileValue & TILE_VALUE_COIN) {
                if (coinCollectBits != 0) {
                    objectSlot = object->mOwnerSlot;
                    if (gLinkSessionKind != 0 ? 1 : 0) {
                        AddCoinTransient(&tilePos, GetCoinCount(objectSlot), objectSlot);
                    }
                    TryAddCoin(objectSlot);
                    AddScore(object->mOwnerSlot, 100);
                    gTileMapView->WriteTileValueFromTable(x, y, 0, 0);
                    CreateCoinTileEmitter(tilePos, tileValue);
                    StartSoundId(SE_OBJ_GET_COIN, &tilePos);
                }
            } else if (tileValue & TILE_VALUE_STRIKE_BLOCK) {
                if (strikeBlockBits != 0) {
                    ResolveTileStrike(blockColumn << 12, blockY, tileValue & 0xff, 0, direction, 0, ownerSlot,
                                      ownerGroup);
                }
            } else if (IsTileStrikeAllowedByMasks(tileValue, strikeRequestBits, flaggedTileRequestBits)) {
                WriteTileAndBreakBlock(blockColumn << 12, blockY, tileValue & 0xff, 1, direction, ownerSlot,
                                       ownerGroup);
                if (attackSoundBits != 0) {
                    StartSoundId(SE_PLY_STAR_ATTACK, &tilePos);
                }
            } else if (tileValue & TILE_VALUE_STRIKE_USES_BREAK_TABLE) {
                if (strikeRequestBits != 0) {
                    ResolveTileStrike(blockColumn << 12, blockY, tileValue & 0xff, 2, direction, 0, ownerSlot,
                                      ownerGroup);
                    if (attackSoundBits != 0) {
                        StartSoundId(SE_PLY_STAR_ATTACK, &tilePos);
                    }
                }
            }
        }
        y += 16;
    }
}

u32 GetTileBitsAlongDirection(s32 startX, s32 startY, s32 length, s32 directionIndex) {
    u16 x;
    u16 y;
    s32 cursorX;
    s32 cursorY;
    s32 i;
    u32 testMask;
    u32 tileValue;
    u16 endColumn;
    u16 endRow;
    startY = -startY;
    cursorX = startX;
    cursorY = startY;
    testMask = gTestMasksByDirection[directionIndex].mFirstTileMask;
    i = 0;
    while (i < length) {
        x = cursorX >> 12;
        y = cursorY >> 12;
        tileValue = GetTileValueAt(x, y);
        if (tileValue & 0x8000000) {
            u32 selectedBits = tileValue & (1 << ((x & 8) >> 3) + ((y & 8) >> 2));
            if (selectedBits) {
                return selectedBits;
            }
        } else if (tileValue & testMask) {
            return tileValue;
        }
        i += 0x10000;
        cursorX += gCursorStepByDirection[directionIndex].mStepX << 16;
        cursorY += gCursorStepByDirection[directionIndex].mStepY << 16;
        testMask = gTestMasksByDirection[directionIndex].mLaterTileMask;
    }
    endColumn = (length * gCursorStepByDirection[directionIndex].mStepX + startX) >> 12;
    endRow = (length * gCursorStepByDirection[directionIndex].mStepY + startY) >> 12;
    tileValue = GetTileValueAt(endColumn, endRow);
    if (tileValue & 0x8000000) {
        return tileValue & (1 << ((endColumn & 8) >> 3) + ((endRow & 8) >> 2));
    }
    if (tileValue & testMask) {
        return tileValue;
    }
    return 0;
}

BOOL IsInFlaggedTileOrBelowLimit(s32 posX, s32 posY, s32 *outY, s32 tableIndex) {
    s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
    u32 x;
    u16 y;
    if (outY) {
        *outY = surfaceHeight;
    }
    if (surfaceHeight >= posY) {
        return (tableIndex == -1) ? (1) : (gSurfaceInitValueBySlot[tableIndex]);
    }
    posY = -posY;
    x = (u16) (posX >> 12);
    y = posY >> 12;
    if (GetTileValueAt(x, y) & 0x2000000) {
        if (outY) {
            y = y & 0xfff0;
            while (y != 0) {
                y -= 16;
                if (!(GetTileValueAt(x, y) & 0x2000000)) {
                    y += 16;
                    break;
                }
            }

            *outY = -y << 12;
        }
        return TRUE;
    }
    return FALSE;
}

BOOL TryFindTileTopBelow(Vector &pos, Vector *out) {
    u32 tileValue;
    u16 x;
    u16 y;
    s32 i;
    x = pos.x >> 12;
    y = -pos.y >> 12;
    i = 0;
    do {
        tileValue = GetTileValueAt(x, y);
        if (tileValue & 0x200000) {
            u32 posX = pos.x;
            i = y << 12 & 0xffff0000;
            i += ComputeTopSlopeDepth(tileValue, posX);
            out->x = posX;
            out->y = -i;
            out->z = pos.z;
            return TRUE;
        }
        if (tileValue & 0x88990000) {
            out->x = pos.x;
            out->y = -((u16) (y & 0xfff0)) << 12;
            out->z = pos.z;
            return TRUE;
        }
        y = (u16) (y + 16);
        y = (u16) y;
        i++;
    } while (i < 16);
    return FALSE;
}

s32 GetTileValueAtFixedPos(s32 posX, s32 posY) {
    return GetTileValueAt((u16) (posX >> 12), -(posY >> 12));
}

BOOL IsTileKindAtFixedPos(s32 posX, s32 posY, u32 expectedKind) {
    u32 tileKind = GetTileValueAt((u16) (posX >> 12), -posY >> 12) & 0xf000;
    if (tileKind == expectedKind) {
        return TRUE;
    }
    return FALSE;
}

// Multiplies value by the 12 bit fixed point factor at index, rounded.
s32 ComputeFixedScaleByIndex(s32 value, s32 index) {
    return ((s64) value * gFixedScaleFactors[index] + 0x800) >> 12;
}

u8 TileContact::GetOwnerGroup() {
    if (mOwner != NULL) {
        return mOwner->mGroup;
    }
    return 0;
}

BOOL GetTileContactMaskedFlags(TileContact *tileContact) {
    return tileContact->mContactFlags & TILE_CONTACT_SKIP_VIEW_END_MASK;
}

BOOL TileContact::IsOnSlope() {
    if (!(mContactFlags & TILE_CONTACT_FLAG_SLOPE)) {
        return FALSE;
    }
    if (GetSlopeClass()) {
        return TRUE;
    }
    return FALSE;
}

BOOL TileContact::HasSlopeContactWithSlopeClass() {
    if (!(mContactFlags & TILE_CONTACT_FLAG_SLOPE)) {
        return FALSE;
    }
    if (GetSlopeClass()) {
        return TRUE;
    }
    return FALSE;
}

u32 TileContact::GetSlopeContactBit() {
    return mContactFlags & TILE_CONTACT_FLAG_SLOPE;
}

BOOL TileContact::IsOnClassThreeSlideSlope() {
    if (!IsOnSlope()) {
        return FALSE;
    }
    if (GetSlopeClass() != 3) {
        return FALSE;
    }
    if (GetBestTileType() == (POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE << 12)) {
        return FALSE;
    }
    if (GetBestTileType() != 0xc000) {
        return TRUE;
    }
    return FALSE;
}

BOOL TileContact::IsOnSlideSlope() {
    if (!IsOnSlope()) {
        return FALSE;
    }
    if (mContactFlags & 0x4000000) {
        return FALSE;
    }
    if (GetBestTileType() == (POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE << 12)) {
        return FALSE;
    }
    if (GetBestTileType() != 0xc000) {
        return TRUE;
    }
    return FALSE;
}

void TileRunScan::StartSoundAtCoord() {
    Vector position;
    position.x = mCoordColumn << 12;
    position.y = -(mCoordRow << 12);
    position.z = 0;
    StartSoundId(SE_OBJ_DOKAN_BREAK, &position);
}

void TileRunScan::CreateColumnPairRun() {
    u16 tileCount;
    u32 tileValue = mTileValue;
    u32 column = mCoordColumn;
    u16 row = mCoordRow;
    u16 firstRow;
    u32 pairSetOffset = (u8) ((tileValue & 0xc0) >> 5);
    u32 tileKind = tileValue & 0x1f;
    u16 scanRow;
    u32 firstTileValue;
    switch (tileKind) {
        case 1:
        case 3:
        case 5:
        case 19:
        case 23:
            column = (u16) (column - 16);
            tileValue = GetTileValueAt(column, row);
    }
    tileKind = tileValue & 0x1f;
    while ((tileValue & 0x1000000) &&
           (tileKind == 4 || tileKind == 21 || tileKind == 17 || tileKind == 2 || tileKind == 0)) {
        row -= 16;
        tileValue = GetTileValueAt(column, row);
        tileKind = tileValue & 0x1f;
    }
    row += 16;
    tileValue = GetTileValueAt(column, row);
    firstTileValue = tileValue;
    scanRow = row;
    tileCount = 0;
    do {
        if (!(tileValue & 0x20)) {
            if (tileCount == 0) {
                firstRow = scanRow;
            }
            tileCount++;
        }
        scanRow += 16;
        tileValue = GetTileValueAt(column, scanRow);
        tileKind = tileValue & 0x1f;
    } while ((tileValue & 0x1000000) && (tileKind == 4 || tileKind == 21 || tileKind == 2));
    if (tileCount == 0) {
        mKindAndSetIndex = 50;
        return;
    }
    tileValue = GetTileValueAt(column, scanRow - 16);
    u32 direction = mDirection;
    u8 z = 0;
    if (direction == 2) {
        if (!(firstTileValue & 0x20)) {
            z++;
        }
    }
    if (direction == 3) {
        if (!(tileValue & 0x20)) {
            z++;
        }
    }
    if (z != 0) {
        u32 firstKind = firstTileValue & 0x1f;
        if (firstKind == 0 && (tileValue & 0x1f) == 2) {
            if (direction == 2) {
                mKindAndSetIndex = 15;
            } else {
                mKindAndSetIndex = 16;
            }
        } else {
            if (firstKind == 0) {
                mKindAndSetIndex = 13;
            }
            if ((tileValue & 0x1f) == 2) {
                mKindAndSetIndex = 14;
                row = firstRow;
            }
        }
    } else {
        u32 firstKind = GetTileValueAt(column, firstRow) & 0x1f;
        u32 lastKind = GetTileValueAt(column, (u16) (firstRow + tileCount * 16 - 16)) & 0x1f;
        if (firstKind == 0 && lastKind == 2) {
            mKindAndSetIndex = 3;
        } else if (firstKind == 19 && lastKind == 23) {
            mKindAndSetIndex = 2;
            tileValue = GetTileValueAt(column, (u16) (firstRow - 16));
            if ((tileValue & 0x1000000) && tileValue == 4) {
                gTileMapView->WriteTileValueFromTable(column, firstRow - 16, gTilePairValues[pairSetOffset + 6], 0);
                gTileMapView->WriteTileValueFromTable(column + 16, firstRow - 16, gTilePairValues[pairSetOffset + 7],
                                                      0);
            }
            firstRow += tileCount * 16;
            tileValue = GetTileValueAt(column, firstRow);
            if ((tileValue & 0x1000000) && (tileValue & 0x1f) == 4) {
                gTileMapView->WriteTileValueFromTable(column, firstRow, gTilePairValues[pairSetOffset], 0);
                gTileMapView->WriteTileValueFromTable(column + 16, firstRow, gTilePairValues[pairSetOffset + 1], 0);
            }
        } else if (lastKind == 2) {
            mKindAndSetIndex = 1;
            row = firstRow;
            tileValue = GetTileValueAt(column, (u16) (firstRow - 16));
            if ((tileValue & 0x1000000) && (tileValue & 0x1f) == 4) {
                gTileMapView->WriteTileValueFromTable(column, firstRow - 16, gTilePairValues[pairSetOffset + 6], 0);
                gTileMapView->WriteTileValueFromTable(column + 16, firstRow - 16, gTilePairValues[pairSetOffset + 7],
                                                      0);
            }
        } else if (firstKind == 0) {
            row = firstRow;
            firstRow += tileCount * 16;
            mKindAndSetIndex = 0;
            tileValue = GetTileValueAt(column, firstRow);
            if ((tileValue & 0x1000000) && (tileValue & 0x1f) == 4) {
                gTileMapView->WriteTileValueFromTable(column, firstRow, gTilePairValues[pairSetOffset], 0);
                gTileMapView->WriteTileValueFromTable(column + 16, firstRow, gTilePairValues[pairSetOffset + 1], 0);
            }
        }
        StartSoundAtCoord();
        AddGaugeValueClamped(mOwnerSlot, 100);
    }
    mKindAndSetIndex |= pairSetOffset << 5;
    if (((BOOL(*)(s32, s32, u16, u8, u8, u8, s8)) TryCreateTileRunProcess)(
            column << 12, -(row << 12), mKindAndSetIndex, tileCount, tileCount, mDirection, mOwnerSlot) == 0) {
        return;
    }
    if (tileCount == 0) {
        return;
    }
    do {
        gTileMapView->WriteTileValueFromTable(column, row, 0, 0);
        gTileMapView->WriteTileValueFromTable(column + 16, row, 0, 0);
        row += 16;
    } while (--tileCount);
}

void TileRunScan::CreateRowPairRun() {
    u16 tileCount;
    u32 tileValue;
    u32 tileKind;
    u16 row;
    u16 column;
    u8 pairSetOffset;
    if ((u8) (mDirection + 254) <= 1) {
        mKindAndSetIndex = 50;
        return;
    }
    tileValue = mTileValue;
    column = mCoordColumn;
    pairSetOffset = (tileValue & 0xc0) >> 5;
    row = mCoordRow;
    switch (tileValue & 0x1f) {
        case 9:
        case 11:
        case 13:
        case 15:
            row -= 16;
            tileValue = GetTileValueAt(column, row);
    }
    tileKind = (u16) (tileValue & 0x1f);
    while ((tileValue & 0x1000000) && (tileKind == 8 || tileKind == 10 || tileKind == 12)) {
        column -= 16;
        tileValue = GetTileValueAt(column, row);
        tileKind = tileValue & 0x1f;
    }
    column += 16;
    tileValue = GetTileValueAt(column, row);
    u16 scanColumn = column;
    u16 firstColumn;
    u32 firstTileKind = tileValue & 0x1f;
    tileCount = 0;
    do {
        if (!(tileValue & 0x20)) {
            if (tileCount == 0) {
                firstColumn = scanColumn;
            }
            tileCount++;
        }
        scanColumn += 16;
        tileValue = GetTileValueAt(scanColumn, row);
        tileKind = tileValue & 0x1f;
    } while ((tileValue & 0x1000000) && (tileKind == 8 || tileKind == 10 || tileKind == 12));
    if (tileCount == 0) {
        mKindAndSetIndex = 50;
        return;
    }
    u32 lastTileKind = GetTileValueAt((u16) (scanColumn - 16), row) & 0x1f;
    if (firstTileKind == 8 && lastTileKind == 10) {
        if (mDirection == 1) {
            mKindAndSetIndex = 23;
            column = firstColumn;
        } else {
            mKindAndSetIndex = 24;
        }
    } else {
        if (mDirection == 1) {
            mKindAndSetIndex = 21;
            column = firstColumn;
        } else {
            mKindAndSetIndex = 22;
        }
    }
    mKindAndSetIndex |= pairSetOffset << 5;
    if (TryCreateTileRunProcess(column << 12, -(row << 12), (u16) mKindAndSetIndex, (u8) tileCount, (u8) tileCount,
                                mDirection, mOwnerSlot) == 0) {
        return;
    }
    if (tileCount == 0) {
        return;
    }
    do {
        gTileMapView->WriteTileValueFromTable(column, (u32) row, 0, 0);
        gTileMapView->WriteTileValueFromTable(column, row + 16, 0, 0);
        column += 16;
    } while (--tileCount);
}

void TileRunScan::CreateColumnRun() {
    u16 tileCount;
    u32 tileValue;
    u32 tileKind;
    u16 column;
    u16 row;
    u16 firstRow;
    u32 firstTileKind;
    u32 firstTileValue;
    tileValue = mTileValue;
    column = mCoordColumn;
    tileKind = tileValue & 0x1f;
    row = mCoordRow;
    while ((tileValue & 0x1000000) &&
           (tileKind == 16 || tileKind == 18 || tileKind == 25 || tileKind == 27 || tileKind == 28)) {
        row -= 16;
        tileValue = GetTileValueAt(column, row);
        tileKind = tileValue & 0x1f;
    }
    row += 16;
    tileValue = GetTileValueAt(column, row);
    firstTileValue = tileValue;
    u16 scanRow = row;
    tileCount = 0;
    do {
        if (!(tileValue & 0x20)) {
            if (tileCount == 0) {
                firstRow = scanRow;
            }
            tileCount++;
        }
        scanRow += 16;
        tileValue = GetTileValueAt(column, scanRow);
        tileKind = tileValue & 0x1f;
    } while ((tileValue & 0x1000000) && (tileKind == 18 || tileKind == 25 || tileKind == 28));
    if (tileCount == 0) {
        mKindAndSetIndex = 50;
        return;
    }
    tileValue = GetTileValueAt(column, (u16) (scanRow - 16));
    u32 direction = mDirection;
    u8 z = 0;
    if (direction == 2) {
        if (!(firstTileValue & 0x20)) {
            z++;
        }
    }
    if (direction == 3) {
        if (!(tileValue & 0x20)) {
            z++;
        }
    }
    if (z != 0) {
        u32 firstKind = firstTileValue & 0x1f;
        if (firstKind == 16 && (tileValue & 0x1f) == 18) {
            if (direction == 2) {
                mKindAndSetIndex = 40;
            } else {
                mKindAndSetIndex = 41;
            }
        } else {
            if (firstKind == 16) {
                mKindAndSetIndex = 38;
            }
            if ((tileValue & 0x1f) == 18) {
                mKindAndSetIndex = 39;
                row = firstRow;
            }
        }
    } else {
        firstTileKind = GetTileValueAt(column, firstRow) & 0x1f;
        u32 lastTileKind = GetTileValueAt(column, (u16) (firstRow + tileCount * 16 - 16)) & 0x1f;
        if (firstTileKind == 16 && lastTileKind == 18) {
            mKindAndSetIndex = 28;
        } else if (firstTileKind == 27 && lastTileKind == 25) {
            firstTileKind = firstRow - 16;
            mKindAndSetIndex = 27;
            tileValue = GetTileValueAt(column, firstTileKind);
            if ((tileValue & 0x1000000) && tileValue == 28) {
                gTileMapView->WriteTileValueFromTable(column, firstTileKind, 120, 0);
            }
            firstRow += tileCount * 16;
            tileValue = GetTileValueAt(column, firstRow);
            if ((tileValue & 0x1000000) && (tileValue & 0x1f) == 28) {
                gTileMapView->WriteTileValueFromTable(column, firstRow, 119, 0);
            }
        } else {
            if (lastTileKind == 18) {
                u32 rowAbove = firstRow - 16;
                row = firstRow;
                mKindAndSetIndex = 26;
                firstTileKind = GetTileValueAt(column, rowAbove);
                if ((firstTileKind & 0x1000000) && (firstTileKind & 0x1f) == 28) {
                    gTileMapView->WriteTileValueFromTable(column, rowAbove, 119, 0);
                }
            }
            if (firstTileKind == 16) {
                row = firstRow;
                firstRow += tileCount * 16;
                mKindAndSetIndex = 25;
                tileValue = GetTileValueAt(column, firstRow);
                if ((tileValue & 0x1000000) && (tileValue & 0x1f) == 28) {
                    gTileMapView->WriteTileValueFromTable(column, firstRow, 120, 0);
                }
            }
        }
        StartSoundAtCoord();
        AddGaugeValueClamped(mOwnerSlot, 100);
    }
    if (TryCreateTileRunProcess(column << 12, -(row << 12), (u16) mKindAndSetIndex, (u8) tileCount, (u8) tileCount,
                                mDirection, mOwnerSlot) == 0) {
        return;
    }
    if (tileCount == 0) {
        return;
    }
    do {
        gTileMapView->WriteTileValueFromTable(column, row, 0, 0);
        row += 16;
    } while (--tileCount);
}

void TileRunScan::CreateRowRun() {
    u16 tileCount;
    u32 tileValue;
    u32 tileKind;
    u16 row;
    u16 column;
    if ((u8) (mDirection + 254) <= 1) {
        mKindAndSetIndex = 50;
        return;
    }
    tileValue = mTileValue;
    u32 startKind = tileValue & 0x1f;
    if (startKind == 24) {
        mDirection = 0;
    }
    if (startKind == 26) {
        mDirection = 1;
    }
    tileKind = (u16) startKind;
    column = mCoordColumn;
    row = mCoordRow;
    while ((tileValue & 0x1000000) && (tileKind == 24 || tileKind == 26 || tileKind == 29)) {
        column -= 16;
        tileValue = GetTileValueAt(column, row);
        tileKind = tileValue & 0x1f;
    }
    column += 16;
    tileValue = GetTileValueAt(column, row);
    u16 scanColumn = column;
    u16 firstColumn;
    u32 firstTileKind = tileValue & 0x1f;
    tileCount = 0;
    do {
        if (!(tileValue & 0x20)) {
            if (tileCount == 0) {
                firstColumn = scanColumn;
            }
            tileCount++;
        }
        scanColumn += 16;
        tileValue = GetTileValueAt(scanColumn, row);
        tileKind = tileValue & 0x1f;
    } while ((tileValue & 0x1000000) && (tileKind == 24 || tileKind == 26 || tileKind == 29));
    if (tileCount == 0) {
        mKindAndSetIndex = 50;
        return;
    }
    if (firstTileKind == 24 && tileKind == 26) {
        if (mDirection == 1) {
            mKindAndSetIndex = 48;
            column = firstColumn;
        } else {
            mKindAndSetIndex = 49;
        }
    } else {
        if (mDirection == 1) {
            mKindAndSetIndex = 46;
            column = firstColumn;
        } else {
            mKindAndSetIndex = 47;
        }
    }
    if (TryCreateTileRunProcess(column << 12, -(row << 12), (u16) mKindAndSetIndex, (u8) tileCount, (u8) tileCount,
                                mDirection, mOwnerSlot) == 0) {
        return;
    }
    if (tileCount == 0) {
        return;
    }
    do {
        gTileMapView->WriteTileValueFromTable(column, (u32) row, 0, 0);
        column += 16;
    } while (--tileCount);
}

s32 CreateTileRun(u32 tileValue, s32 coordColumn, s32 coordRow, u8 direction, s8 ownerSlot) {
    TileRunScan scan;
    if (!(tileValue & 0x1000000)) {
        return -1;
    }
    if (!(tileValue & 0x10000)) {
        return -1;
    }
    if (tileValue == 0x0101001f) {
        return -1;
    }
    if (tileValue & 0x20) {
        return -1;
    }
    scan.mTileValue = tileValue;
    scan.mCoordColumn = coordColumn & 0xfff0;
    scan.mCoordRow = coordRow & 0xfff0;
    scan.mDirection = direction;
    scan.mOwnerSlot = ownerSlot;
    u32 tileKind = tileValue & 0x1f;
    switch (tileKind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 20:
            scan.CreateColumnPairRun();
            break;
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            if (direction < 2) {
                if (tileKind - 8 <= 1) {
                    scan.mDirection = 0;
                }
                if (tileKind - 10 <= 1) {
                    scan.mDirection = 1;
                }
                scan.CreateRowPairRun();
            }
            break;
        case 16:
        case 18:
        case 28:
            scan.CreateColumnRun();
            break;
        case 24:
        case 26:
        case 29:
            scan.CreateRowRun();
            break;
        case 6:
        case 7:
        case 14:
        case 15:
        case 17:
        case 19:
        case 21:
        case 22:
        case 23:
        case 25:
        case 27:
        case 31:
            return -1;
    }
    if ((s32) scan.mKindAndSetIndex >= 50) {
        return -1;
    }
    return gTileRunResultByKindAndSetIndex[scan.mKindAndSetIndex & 0x1f];
}

u16 TileRunWriter::ComputeTileInSet(u16 tileNumber) {
    if (mSetIndex == 1) {
        tileNumber = tileNumber + 36;
    } else if (mSetIndex == 2) {
        tileNumber = tileNumber + 64;
    }
    return tileNumber;
}

BOOL TileRunWriter::WriteColumnPairHead() {
    u16 column = mCoordColumn;
    u16 tileNumber;
    u32 row = mCoordRow;
    if (mKind == 14 || mKind == 16) {
        if (mTileCountRemaining >= 1) {
            mCoordRow += 16;
        }
        if (mTileCountRemaining == 1) {
            u16 pairTile = ComputeTileInSet(39);
            gTileMapView->WriteTileValueFromTable(column, row + 16, pairTile, 0);
            gTileMapView->WriteTileValueFromTable(column + 16, row + 16, pairTile + 1, 0);
            return TRUE;
        }
    }
    u16 currentRow = mCoordRow;
    u16 tableIndex = mKind - 13;
    u32 tileValue = GetTileValueAt(column, currentRow);
    u16 setTile;
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            if (mKind == 14 || mKind == 16) {
                if (mTileCountRemaining != 0) {
                    mCoordRow += 16;
                    return FALSE;
                }
            }
            return TRUE;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 0 && tileKind != 2 && tileKind != 4) {
            if (mTileCountRemaining == 0) {
                return TRUE;
            }
            mCoordRow += 16;
            currentRow = mCoordRow;
            GetTileValueAt(column, currentRow);
            if (mTileCountRemaining == 1) {
                tileNumber = 39;
            } else {
                tileNumber = 37;
            }
            setTile = ComputeTileInSet(tileNumber);
            gTileMapView->WriteTileValueFromTable(column, currentRow, setTile, 0);
            gTileMapView->WriteTileValueFromTable(column + 16, currentRow, setTile + 1, 0);
            mCoordRow += 16;
            mTileCountRemaining--;
            return mTileCountRemaining <= 0;
        }
    }
    if (mTileCountRemaining == 0) {
        if (mKind == 14 || mKind == 16) {
            if (tileValue & 0x20) {
                tileNumber = 23;
            } else {
                tileNumber = 39;
            }
        } else {
            tileNumber = (tileValue & 0x20) ? gTileRunWriterPairHeadTilePairs[tableIndex].mTileWhenFlagSet
                                            : gTileRunWriterPairHeadTilePairs[tableIndex].mTileWhenFlagClear;
        }
    } else {
        tileNumber = (tileValue & 0x20) ? gTileRunWriterPairHeadTilePairs[tableIndex].mTileWhenFlagSet
                                        : gTileRunWriterPairHeadTilePairs[tableIndex].mTileWhenFlagClear;
    }
    setTile = ComputeTileInSet(tileNumber);
    gTileMapView->WriteTileValueFromTable(column, currentRow, setTile, 0);
    gTileMapView->WriteTileValueFromTable(column + 16, currentRow, setTile + 1, 0);
    mCoordRow += 16;
    mTileCountRemaining--;
    return mTileCountRemaining <= 0;
}

BOOL TileRunWriter::WriteColumnPairBody() {
    u32 column = mCoordColumn;
    if (mTileCountRemaining > 1) {
        u32 rightColumn = column + 16;
        do {
            u32 setTile;
            if (GetTileValueAt(column, mCoordRow) & 0x20) {
                setTile = ComputeTileInSet(31);
            } else {
                setTile = ComputeTileInSet(37);
            }
            gTileMapView->WriteTileValueFromTable(column, mCoordRow, setTile, 0);
            gTileMapView->WriteTileValueFromTable(rightColumn, mCoordRow, setTile + 1, 0);
            mCoordRow += 16;
            mTileCountRemaining--;
        } while (mTileCountRemaining > 1);
    }
    return FALSE;
}

void TileRunWriter::WriteColumnPairTail() {
    u16 column = mCoordColumn;
    u16 tableIndex = mKind - 4;
    u32 tileValue = GetTileValueAt(column, mCoordRow);
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 0 && tileKind != 2 && tileKind != 4) {
            return;
        }
    }
    u16 setTile = ComputeTileInSet((tileValue & 0x20) ? gColumnPairTailTilePairs[tableIndex].mTileWhenFlagSet
                                                      : gColumnPairTailTilePairs[tableIndex].mTileWhenFlagClear);
    gTileMapView->WriteTileValueFromTable(column, mCoordRow, setTile, 0);
    gTileMapView->WriteTileValueFromTable(column + 16, mCoordRow, setTile + 1, 0);
}

BOOL TileRunWriter::WriteRowPairHead() {
    u16 column = mCoordColumn;
    u16 row = mCoordRow;
    u16 tableIndex = mKind - 21;
    u32 tileValue = GetTileValueAt(column, row);
    u16 setTile;
    u16 tileNumber;
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            if (mKind == 21 || mKind == 23) {
                if (mTileCountRemaining != 0) {
                    mCoordColumn += 16;
                    return FALSE;
                }
            }
            return TRUE;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 8 && tileKind != 10 && tileKind != 12) {
            if (mTileCountRemaining == 0) {
                return TRUE;
            }
            mCoordColumn += 16;
            column = mCoordColumn;
            GetTileValueAt(column, row);
            if (mTileCountRemaining == 1) {
                tileNumber = 47;
            } else {
                tileNumber = 45;
            }
            setTile = ComputeTileInSet(tileNumber);
            gTileMapView->WriteTileValueFromTable(column, row, setTile, 0);
            gTileMapView->WriteTileValueFromTable(column, row + 16, setTile + 1, 0);
            mCoordColumn += 16;
            mTileCountRemaining--;
            return mTileCountRemaining <= 0;
        }
    }
    if (mTileCountRemaining == 0) {
        if (mKind == 22 || mKind == 24) {
            if (tileValue & 0x20) {
                tileNumber = 25;
            } else {
                tileNumber = 43;
            }
        } else {
            if (tileValue & 0x20) {
                tileNumber = 27;
            } else {
                tileNumber = 47;
            }
        }
    } else {
        tileNumber = (tileValue & 0x20) ? gRowPairHeadTilePairs[tableIndex].mTileWhenFlagSet
                                        : gRowPairHeadTilePairs[tableIndex].mTileWhenFlagClear;
    }
    setTile = ComputeTileInSet(tileNumber);
    gTileMapView->WriteTileValueFromTable(column, row, setTile, 0);
    gTileMapView->WriteTileValueFromTable(column, row + 16, setTile + 1, 0);
    mCoordColumn += 16;
    mTileCountRemaining--;
    return mTileCountRemaining < 0;
}

BOOL TileRunWriter::WriteRowPairBody() {
    u32 row = mCoordRow;
    u32 tileValue = GetTileValueAt(mCoordColumn, mCoordRow);
    s32 nextTile;
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return TRUE;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 8 && tileKind != 10 && tileKind != 12) {
            return TRUE;
        }
    }
    if (mTileCountRemaining == 0) {
        u32 endTile = ComputeTileInSet(47);
        if (mKind == 21 || mKind == 23) {
            gTileMapView->WriteTileValueFromTable(mCoordColumn, row, endTile, 0);
            gTileMapView->WriteTileValueFromTable(mCoordColumn, row + 16, endTile + 1, 0);
            return TRUE;
        }
    }
    u32 setTile = ComputeTileInSet(45);
    while (mTileCountRemaining > 1) {
        gTileMapView->WriteTileValueFromTable(mCoordColumn, row, setTile, 0);
        nextTile = setTile + 1;
        gTileMapView->WriteTileValueFromTable(mCoordColumn, (s32) row + 16, nextTile, 0);
        mCoordColumn += 16;
        mTileCountRemaining--;
    }

    return FALSE;
}

void TileRunWriter::WriteRowPairTail() {
    u16 row = mCoordRow;
    u16 tableIndex = (u16) (mKind - 17);
    u32 tileValue = GetTileValueAt(mCoordColumn, row);
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 8 && tileKind != 10 && tileKind != 12) {
            return;
        }
    }
    u16 tableTile;
    if (tileValue & 0x20) {
        tableTile = gRowPairTailTilePairs[tableIndex].mTileWhenFlagSet;
    } else {
        tableTile = gRowPairTailTilePairs[tableIndex].mTileWhenFlagClear;
    }
    u16 setTile = ComputeTileInSet(tableTile);
    gTileMapView->WriteTileValueFromTable(mCoordColumn, row, setTile, 0);
    gTileMapView->WriteTileValueFromTable(mCoordColumn, row + 16, setTile + 1, 0);
}

BOOL TileRunWriter::WriteColumnHead() {
    u16 column = mCoordColumn;
    u16 row = mCoordRow;
    u16 tableIndex = (u16) (mKind - 38);
    u32 tileValue = GetTileValueAt(column, row);
    u16 tile;
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return TRUE;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 16 && tileKind != 24 && tileKind != 28) {
            if (mTileCountRemaining == 0) {
                return TRUE;
            }
            mCoordRow += 16;
            u16 nextRow = mCoordRow;
            GetTileValueAt(column, nextRow);
            if (mTileCountRemaining == 1) {
                tile = 124;
            } else {
                tile = 121;
            }
            gTileMapView->WriteTileValueFromTable(column, nextRow, tile, 0);
            mCoordRow += 16;
            mTileCountRemaining -= 1;
            return mTileCountRemaining <= 0;
        }
    }
    if (mTileCountRemaining == 0) {
        if (mKind == 39 || mKind == 41) {
            if (tileValue & 0x20) {
                tile = 114;
            } else {
                tile = 124;
            }
        } else if (tileValue & 0x20) {
            tile = gTileRunWriterHeadTilePairs[tableIndex].mTileWhenFlagSet;
        } else {
            tile = gTileRunWriterHeadTilePairs[tableIndex].mTileWhenFlagClear;
        }
    } else if (tileValue & 0x20) {
        tile = gTileRunWriterHeadTilePairs[tableIndex].mTileWhenFlagSet;
    } else {
        tile = gTileRunWriterHeadTilePairs[tableIndex].mTileWhenFlagClear;
    }
    gTileMapView->WriteTileValueFromTable(column, row, tile, 0);
    mCoordRow += 16;
    mTileCountRemaining -= 1;
    return mTileCountRemaining <= 0;
}

BOOL TileRunWriter::WriteColumnBody() {
    u16 column;
    column = mCoordColumn;
    if (mTileCountRemaining > 1) {
        u16 *coordRowPtr = &mCoordRow;
        s16 *tileCountRemainingPtr = &mTileCountRemaining;
        do {
            u32 tileValue = GetTileValueAt(column = (u16) column, mCoordRow);
            u16 tile;
            if (tileValue & 0x20) {
                tile = 117;
            } else {
                tile = 121;
            }
            gTileMapView->WriteTileValueFromTable(column, mCoordRow, tile, 0);
            mCoordRow += 16;
            mTileCountRemaining -= 1;
        } while (mTileCountRemaining > 1);
    }
    return FALSE;
}

void TileRunWriter::WriteColumnTail() {
    u16 column = mCoordColumn;
    u16 tableIndex = (u16) (mKind - 29);
    u32 tileValue = GetTileValueAt(column, mCoordRow);
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 16 && tileKind != 24 && tileKind != 28) {
            return;
        }
    }
    u16 tile;
    if (tileValue & 0x20) {
        tile = gColumnTailTilePairs[tableIndex].mTileWhenFlagSet;
    } else {
        tile = gColumnTailTilePairs[tableIndex].mTileWhenFlagClear;
    }
    gTileMapView->WriteTileValueFromTable(column, mCoordRow, tile, 0);
}

BOOL TileRunWriter::WriteRowHead() {
    u16 column = mCoordColumn;
    u16 row = mCoordRow;
    u16 tableIndex = (u16) (mKind - 46);
    u32 tileValue = GetTileValueAt(column, row);
    u16 tile;
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            if (mKind == 46 || mKind == 48) {
                if (mTileCountRemaining != 0) {
                    mCoordColumn += 16;
                    return FALSE;
                }
            }
            return TRUE;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 24 && tileKind != 26 && tileKind != 29) {
            if (mTileCountRemaining == 0) {
                return TRUE;
            }
            mCoordColumn += 16;
            u16 nextColumn = mCoordColumn;
            GetTileValueAt(nextColumn, row);
            u16 tileNumber;
            if (mTileCountRemaining == 1) {
                tileNumber = 126;
            } else {
                tileNumber = 122;
            }
            tile = ComputeTileInSet(tileNumber);
            gTileMapView->WriteTileValueFromTable(nextColumn, row, tile, 0);
            mCoordColumn += 16;
            mTileCountRemaining -= 1;
            return mTileCountRemaining <= 0;
        }
    }
    if (mTileCountRemaining == 0) {
        if (mKind == 47 || mKind == 49) {
            if (tileValue & 0x20) {
                tile = 115;
            } else {
                tile = 125;
            }
        } else if (tileValue & 0x20) {
            tile = 116;
        } else {
            tile = 126;
        }
    } else if (tileValue & 0x20) {
        tile = gRowHeadTilePairs[tableIndex].mTileWhenFlagSet;
    } else {
        tile = gRowHeadTilePairs[tableIndex].mTileWhenFlagClear;
    }
    gTileMapView->WriteTileValueFromTable(column, row, tile, 0);
    mCoordColumn += 16;
    mTileCountRemaining -= 1;
    return mTileCountRemaining < 0;
}

BOOL TileRunWriter::WriteRowBody() {
    u32 tileValue = GetTileValueAt(mCoordColumn, mCoordRow);
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return TRUE;
        }
        tileValue &= 31;
        if (tileValue != 24 && tileValue != 26 && tileValue != 29) {
            return TRUE;
        }
    }
    if (mTileCountRemaining == 0) {
        if (mKind == 46 || mKind == 48) {
            gTileMapView->WriteTileValueFromTable(mCoordColumn, mCoordRow, 126, 0);
            return TRUE;
        }
    }
    while (mTileCountRemaining > 1) {
        gTileMapView->WriteTileValueFromTable(mCoordColumn, mCoordRow, 122, 0);
        mCoordColumn += 16;
        mTileCountRemaining -= 1;
    }
    return FALSE;
}

void TileRunWriter::WriteRowTail() {
    u16 row = mCoordRow;
    u16 tableIndex = (u16) (mKind - 42);
    u32 tileValue = GetTileValueAt(mCoordColumn, row);
    if (tileValue != 0) {
        if (!(tileValue & 0x1000000)) {
            return;
        }
        u32 tileKind = tileValue & 31;
        if (tileKind != 8 && tileKind != 10 && tileKind != 12) {
            return;
        }
    }
    u16 tile;
    if (tileValue & 0x20) {
        tile = gRowTailTilePairs[tableIndex].mTileWhenFlagSet;
    } else {
        tile = gRowTailTilePairs[tableIndex].mTileWhenFlagClear;
    }
    gTileMapView->WriteTileValueFromTable(mCoordColumn, row, tile, 0);
}

void WriteTileRun(s32 columnPosition, s32 rowPosition, s32 tileCount, s32 kind, s32 setIndex) {
    TileRunWriter writer;
    writer.mCoordColumn = columnPosition >> 12;
    writer.mCoordRow = -rowPosition >> 12;
    writer.mTileCountRemaining = tileCount;
    writer.mKind = kind;
    writer.mSetIndex = setIndex;
    if (kind < 25) {
        if (kind >= 0 && kind <= 16) {
            if (writer.WriteColumnPairHead()) {
                return;
            }
            if (writer.WriteColumnPairBody()) {
                return;
            }
            writer.WriteColumnPairTail();
            return;
        }
        if (writer.WriteRowPairHead()) {
            return;
        }
        if (writer.WriteRowPairBody()) {
            return;
        }
        writer.WriteRowPairTail();
        return;
    }
    if (kind >= 25 && kind <= 41) {
        if (writer.WriteColumnHead()) {
            return;
        }
        if (writer.WriteColumnBody()) {
            return;
        }
        writer.WriteColumnTail();
        return;
    }
    if (writer.WriteRowHead()) {
        return;
    }
    if (writer.WriteRowBody()) {
        return;
    }
    writer.WriteRowTail();
}

BOOL IsTileRunKind(u32 tileValue, s32 tileX, s32 tileY) {
    if ((tileValue & 0x1000000) && (tileValue & 0x10000)) {
        switch (tileValue & 31) {
            case 6:
            case 7:
            case 14:
            case 15:
            case 17:
            case 19:
            case 21:
            case 22:
            case 23:
            case 25:
            case 27:
            case 31:
                return FALSE;
            default:
                return TRUE;
        }
    }
    return FALSE;
}

void SetContactStamp(void) {
    gContactStamp = gCourseFrames;
}
