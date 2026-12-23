#include "main/sub_oam_entries.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/multi_piece_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov129/multi_catcher_scene.h"

OamSourceEntry gShotImageForPlayerIndex1[1] = {{0x41f800f8, 0xffff3018}};
OamSourceEntry gThrownShotRotatedEntriesKind0[1] = {{0x81f000f0, 0xffff7158}};
OamSourceEntry gThrownShotRotatedEntriesKind2[1] = {{0x81f000f0, 0xffff2158}};
OamSourceEntry *gShotImages[2] = {gShotImageForPlayerIndex0, gShotImageForPlayerIndex1};
OamSourceEntry gShotImageForPlayerIndex0[1] = {{0x41f800f8, 0xffff7018}};
OamSourceEntry gThrownShotRotatedEntriesKind3[1] = {{0x81f000f0, 0xffff4158}};
OamSourceEntry gThrownShotRotatedEntriesKind1[1] = {{0x81f000f0, 0xffff3158}};
OamSourceEntry *gMultiThrownShotRotatedEntryLists[4] = {gThrownShotRotatedEntriesKind0, gThrownShotRotatedEntriesKind1,
                                                        gThrownShotRotatedEntriesKind2, gThrownShotRotatedEntriesKind3};
OamSourceEntry gMultiThrownShotImageEntryList5[3] = {
    {0x91f040f1, 0x7174}, {0x51f04001, 0x71b4}, {0x91f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList20[3] = {
    {0x91f040f0, 0x216c}, {0x51f04000, 0x21ac}, {0x91f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList10[3] = {
    {0x81f040f0, 0x3170}, {0x41f04000, 0x31b0}, {0x81f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList11[3] = {
    {0x81f040f2, 0x3174}, {0x41f04002, 0x31b4}, {0x81f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList4[3] = {
    {0x91f040f0, 0x716c}, {0x51f04000, 0x71ac}, {0x91f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList13[3] = {
    {0x91f040f1, 0x3174}, {0x51f04001, 0x31b4}, {0x91f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList14[3] = {
    {0x91f040f0, 0x3170}, {0x51f04000, 0x31b0}, {0x91f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList15[3] = {
    {0x91f040f2, 0x3174}, {0x51f04002, 0x31b4}, {0x91f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList16[3] = {
    {0x81f040f0, 0x216c}, {0x41f04000, 0x21ac}, {0x81f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList17[3] = {
    {0x81f040f1, 0x2174}, {0x41f04001, 0x21b4}, {0x81f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList18[3] = {
    {0x81f040f0, 0x2170}, {0x41f04000, 0x21b0}, {0x81f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList3[3] = {
    {0x81f040f2, 0x7174}, {0x41f04002, 0x71b4}, {0x81f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList19[3] = {
    {0x81f040f2, 0x2174}, {0x41f04002, 0x21b4}, {0x81f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList23[3] = {
    {0x91f040f2, 0x2174}, {0x51f04002, 0x21b4}, {0x91f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList9[3] = {
    {0x81f040f1, 0x3174}, {0x41f04001, 0x31b4}, {0x81f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList8[3] = {
    {0x81f040f0, 0x316c}, {0x41f04000, 0x31ac}, {0x81f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList6[3] = {
    {0x91f040f0, 0x7170}, {0x51f04000, 0x71b0}, {0x91f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList28[3] = {
    {0x91f040f0, 0x416c}, {0x51f04000, 0x41ac}, {0x91f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList26[3] = {
    {0x81f040f0, 0x4170}, {0x41f04000, 0x41b0}, {0x81f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList27[3] = {
    {0x81f040f2, 0x4174}, {0x41f04002, 0x41b4}, {0x81f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList31[3] = {
    {0x91f040f2, 0x4174}, {0x51f04002, 0x41b4}, {0x91f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList24[3] = {
    {0x81f040f0, 0x416c}, {0x41f04000, 0x41ac}, {0x81f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList12[3] = {
    {0x91f040f0, 0x316c}, {0x51f04000, 0x31ac}, {0x91f04000, 0xffff61cc}};
OamSourceEntry gMultiThrownShotImageEntryList22[3] = {
    {0x91f040f0, 0x2170}, {0x51f04000, 0x21b0}, {0x91f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList7[3] = {
    {0x91f040f2, 0x7174}, {0x51f04002, 0x71b4}, {0x91f04000, 0xffff61d8}};
OamSourceEntry gMultiThrownShotImageEntryList2[3] = {
    {0x81f040f0, 0x7170}, {0x41f04000, 0x71b0}, {0x81f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList30[3] = {
    {0x91f040f0, 0x4170}, {0x51f04000, 0x41b0}, {0x91f040fe, 0xffff61d4}};
OamSourceEntry gMultiThrownShotImageEntryList29[3] = {
    {0x91f040f1, 0x4174}, {0x51f04001, 0x41b4}, {0x91f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList21[3] = {
    {0x91f040f1, 0x2174}, {0x51f04001, 0x21b4}, {0x91f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList1[3] = {
    {0x81f040f1, 0x7174}, {0x41f04001, 0x71b4}, {0x81f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList25[3] = {
    {0x81f040f1, 0x4174}, {0x41f04001, 0x41b4}, {0x81f04000, 0xffff61d0}};
OamSourceEntry gMultiThrownShotImageEntryList0[3] = {
    {0x81f040f0, 0x716c}, {0x41f04000, 0x71ac}, {0x81f04000, 0xffff61cc}};
OamSourceEntry *gMultiThrownShotImageEntryLists[32] = {
    gMultiThrownShotImageEntryList0,  gMultiThrownShotImageEntryList1,  gMultiThrownShotImageEntryList2,
    gMultiThrownShotImageEntryList3,  gMultiThrownShotImageEntryList4,  gMultiThrownShotImageEntryList5,
    gMultiThrownShotImageEntryList6,  gMultiThrownShotImageEntryList7,  gMultiThrownShotImageEntryList8,
    gMultiThrownShotImageEntryList9,  gMultiThrownShotImageEntryList10, gMultiThrownShotImageEntryList11,
    gMultiThrownShotImageEntryList12, gMultiThrownShotImageEntryList13, gMultiThrownShotImageEntryList14,
    gMultiThrownShotImageEntryList15, gMultiThrownShotImageEntryList16, gMultiThrownShotImageEntryList17,
    gMultiThrownShotImageEntryList18, gMultiThrownShotImageEntryList19, gMultiThrownShotImageEntryList20,
    gMultiThrownShotImageEntryList21, gMultiThrownShotImageEntryList22, gMultiThrownShotImageEntryList23,
    gMultiThrownShotImageEntryList24, gMultiThrownShotImageEntryList25, gMultiThrownShotImageEntryList26,
    gMultiThrownShotImageEntryList27, gMultiThrownShotImageEntryList28, gMultiThrownShotImageEntryList29,
    gMultiThrownShotImageEntryList30, gMultiThrownShotImageEntryList31};
