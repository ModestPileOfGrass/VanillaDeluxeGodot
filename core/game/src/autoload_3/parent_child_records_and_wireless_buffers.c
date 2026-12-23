#include "wireless_link_control.h"
#include "wireless_key_data_sharing.h"
#include "wireless_enable_and_fake_parent.h"
#include "scanned_parent_and_mp_flag.h"
#include "autoload_3/multiboot_wireless_work_buffers.h"
#include "channel_measure_and_wireless_state.h"

ParentParameter gParentParameter;
ChildRecord gChildRecords[3] __attribute__((aligned(32)));
u8 gParentDescriptionBuffer[0xc0] __attribute__((aligned(32)));
ParticipantRecord gParticipantRecords[4];
u8 gSendBuffer[0x100] __attribute__((aligned(32)));
u8 gDataSharingDataSet[0x200];
u8 gReceiveBuffer[0x280];
ParentEntry gScannedParentEntries[4];
Unk0208c3c0 gBlockReadThreadWork;
WMDataSharingInfo gKeySharingInfo;
WMDataSharingInfo gDataSharingInfo __attribute__((aligned(32)));
u8 gWirelessInitWork[0xf00];
