#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/roamer_entries_by_direction_and_image.h"

OamSourceEntry gRoamerMovingRightImage6Entries[2] = {{0x41f600f8, 0x31ae}, {0x680f8, 0xffff31b0}};
OamSourceEntry gRoamerNotMovingRightImage6Entries[2] = {{0x51fa00f8, 0x31ae}, {0x11f280f8, 0xffff31b0}};
OamSourceEntry gRoamerMovingRightImage0Entries[3] = {
    {0x51f800f8, 0x35b1}, {0x11f100fd, 0x31f3}, {0x100500fc, 0xffff39f2}};
OamSourceEntry gRoamerMovingRightImage1Entries[3] = {
    {0x51f800f8, 0x35b1}, {0x11f100fd, 0x31f3}, {0x100500fc, 0xffff39f2}};
OamSourceEntry gRoamerNotMovingRightImage2Entries[3] = {
    {0x41f800f8, 0x35b1}, {0x200600fc, 0x31d3}, {0x21f300fe, 0xffff39f1}};
OamSourceEntry gRoamerMovingRightImage2Entries[3] = {
    {0x51f800f8, 0x35b1}, {0x31f200fc, 0x31d3}, {0x300500fe, 0xffff39f1}};
OamSourceEntry gRoamerNotMovingRightImage0Entries[3] = {
    {0x41f800f8, 0x35b1}, {0x600fc, 0x31d3}, {0x1f300fb, 0xffff39f1}};
OamSourceEntry gRoamerNotMovingRightImage1Entries[3] = {
    {0x41f800f8, 0x35b1}, {0x700fd, 0x31f3}, {0x1f300fc, 0xffff39f2}};
OamSourceEntry gRoamerNotMovingRightImage4Entries[4] = {
    {0x1f90001, 0x31f0}, {0x41f800f8, 0x35b1}, {0x700fd, 0x31f3}, {0x1f300fc, 0xffff39f2}};
OamSourceEntry gRoamerMovingRightImage4Entries[4] = {
    {0x11ff0001, 0x31f0}, {0x51f800f8, 0x35b1}, {0x11f100fd, 0x31f3}, {0x100500fc, 0xffff39f2}};
OamSourceEntry gRoamerNotMovingRightImage5Entries[4] = {
    {0x1f90001, 0x31f0}, {0x41f800f8, 0x35b1}, {0x200600fc, 0x31d3}, {0x21f300fe, 0xffff39f1}};
OamSourceEntry gRoamerMovingRightImage5Entries[4] = {
    {0x11ff0001, 0x31f0}, {0x51f800f8, 0x35b1}, {0x31f200fc, 0x31d3}, {0x300500fe, 0xffff39f1}};
OamSourceEntry gRoamerNotMovingRightImage3Entries[4] = {
    {0x1f90001, 0x31f0}, {0x41f800f8, 0x35b1}, {0x600fc, 0x31d3}, {0x1f300fb, 0xffff39f1}};
OamSourceEntry gRoamerMovingRightImage3Entries[4] = {
    {0x11ff0001, 0x31f0}, {0x51f800f8, 0x35b1}, {0x11f200fc, 0x31d3}, {0x100500fb, 0xffff39f1}};
OamSourceEntry *gRoamerEntriesByDirectionAndImage[14] = {
    gRoamerNotMovingRightImage0Entries, gRoamerNotMovingRightImage1Entries, gRoamerNotMovingRightImage2Entries,
    gRoamerNotMovingRightImage3Entries, gRoamerNotMovingRightImage4Entries, gRoamerNotMovingRightImage5Entries,
    gRoamerNotMovingRightImage6Entries, gRoamerMovingRightImage0Entries,    gRoamerMovingRightImage1Entries,
    gRoamerMovingRightImage2Entries,    gRoamerMovingRightImage3Entries,    gRoamerMovingRightImage4Entries,
    gRoamerMovingRightImage5Entries,    gRoamerMovingRightImage6Entries};
