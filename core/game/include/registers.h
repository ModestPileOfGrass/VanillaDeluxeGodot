// Hardware I/O register addresses.
// PORT: the registers live in the memory blocks of core/hw/hw.h instead of at fixed addresses. The 3D command ports
// are objects whose assignment calls hw_g3_write (C++ only), and the divider and square root results are computed
// when they are read. The ports of the second CPU, the game card and the debugger are gone: core/platform replaces
// the functions that used them.
#pragma once

#include "types.h"
#include "hw.h"

#ifdef __cplusplus
extern "C" {
#endif
u64 hw_div_quotient(void);
u64 hw_div_remainder(void);
u32 hw_sqrt_root(void);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
template <u32 kOffset> struct HwG3Port {
    void operator=(u32 value) const { hw_g3_write(kOffset, value); }
    vu32 *operator&() const { return (vu32 *) (hw_io + kOffset); }  // for block sends, see MIi_CpuSend32
};
#define HW_G3_PORT(offset) (HwG3Port<offset>())
#else
#define HW_G3_PORT(offset) (*hw_g3_ports_need_cpp())  // C cannot catch the write: compile the file as C++
#endif

#define reg_GX_DISPCNT (*(vu32 *) HW_IO(0x04000000))
#define reg_GX_DISPSTAT (*(vu16 *) HW_IO(0x04000004))
#define reg_GX_VCOUNT (*(vu16 *) HW_IO(0x04000006))
#define reg_G2_BG0CNT (*(vu16 *) HW_IO(0x04000008))
#define reg_G2_BG1CNT (*(vu16 *) HW_IO(0x0400000a))
#define reg_G2_BG2CNT (*(vu16 *) HW_IO(0x0400000c))
#define reg_G2_BG3CNT (*(vu16 *) HW_IO(0x0400000e))
#define reg_G2_BG0OFS (*(vu32 *) HW_IO(0x04000010))
#define reg_G2_BG1OFS (*(vu32 *) HW_IO(0x04000014))
#define reg_G2_BG2OFS (*(vu32 *) HW_IO(0x04000018))
#define reg_G2_BG3OFS (*(vu32 *) HW_IO(0x0400001c))
#define reg_G2_BG2PA (*(vu16 *) HW_IO(0x04000020))
#define reg_G2_BG3PA (*(vu16 *) HW_IO(0x04000030))
#define reg_G2_WIN0H (*(vu16 *) HW_IO(0x04000040))
#define reg_G2_WIN1H (*(vu16 *) HW_IO(0x04000042))
#define reg_G2_WIN0V (*(vu16 *) HW_IO(0x04000044))
#define reg_G2_WIN1V (*(vu16 *) HW_IO(0x04000046))
#define reg_G2_WININ (*(vu16 *) HW_IO(0x04000048))
#define reg_G2_WINOUT (*(vu16 *) HW_IO(0x0400004a))
#define reg_G2_MOSAIC (*(vu16 *) HW_IO(0x0400004c))
#define reg_G2_BLDCNT (*(vu16 *) HW_IO(0x04000050))
#define reg_G3X_DISP3DCNT (*(vu16 *) HW_IO(0x04000060))
#define reg_GX_DISPCAPCNT (*(vu32 *) HW_IO(0x04000064))
#define reg_GX_MASTER_BRIGHT (*(vu16 *) HW_IO(0x0400006c))
#define reg_MI_DMA0SAD (*(vu32 *) HW_IO(0x040000b0))
#define reg_MI_DMA0CNT (*(vu32 *) HW_IO(0x040000b8))
#define reg_MI_DMA0_CLR_DATA (*(vu32 *) HW_IO(0x040000e0))
#define reg_OS_TM0CNT_L (*(vu16 *) HW_IO(0x04000100))
#define reg_OS_TM0CNT_H (*(vu16 *) HW_IO(0x04000102))
#define reg_PAD_KEYINPUT (*(vu16 *) HW_IO(0x04000130))
#define reg_MI_EXMEMCNT (*(vu16 *) HW_IO(0x04000204))
#define reg_OS_IME (*(vu16 *) HW_IO(0x04000208))
#define reg_OS_IE (*(vu32 *) HW_IO(0x04000210))
#define reg_OS_IF (*(vu32 *) HW_IO(0x04000214))
#define reg_GX_VRAMCNT_A (*(vu8 *) HW_IO(0x04000240))
#define reg_GX_VRAMCNT_B (*(vu8 *) HW_IO(0x04000241))
#define reg_GX_VRAMCNT_C (*(vu8 *) HW_IO(0x04000242))
#define reg_GX_VRAMCNT_D (*(vu8 *) HW_IO(0x04000243))
#define reg_GX_VRAMCNT_E (*(vu8 *) HW_IO(0x04000244))
#define reg_GX_VRAMCNT_F (*(vu8 *) HW_IO(0x04000245))
#define reg_GX_VRAMCNT_G (*(vu8 *) HW_IO(0x04000246))
#define reg_GX_VRAMCNT_H (*(vu8 *) HW_IO(0x04000248))
#define reg_GX_VRAMCNT_I (*(vu8 *) HW_IO(0x04000249))
#define reg_CP_DIVCNT (*(vu16 *) HW_IO(0x04000280))
#define reg_CP_DIV_NUMER (*(vu64 *) HW_IO(0x04000290))
#define reg_CP_DIV_NUMER_L (*(vu32 *) HW_IO(0x04000290))
#define reg_CP_DIV_DENOM (*(vu64 *) HW_IO(0x04000298))
#define reg_CP_DIV_RESULT (hw_div_quotient())
#define reg_CP_DIV_RESULT_L ((u32) hw_div_quotient())
#define reg_CP_DIVREM_RESULT_L ((u32) hw_div_remainder())
#define reg_CP_SQRTCNT (*(vu16 *) HW_IO(0x040002b0))
#define reg_CP_SQRT_RESULT (hw_sqrt_root())
#define reg_CP_SQRT_PARAM (*(vu64 *) HW_IO(0x040002b8))
#define reg_OS_PAUSE (*(vu16 *) HW_IO(0x04000300))
#define reg_GX_POWCNT (*(vu16 *) HW_IO(0x04000304))
#define reg_G3X_CLEAR_COLOR (*(vu32 *) HW_IO(0x04000350))
#define reg_G3X_CLEAR_DEPTH (*(vu16 *) HW_IO(0x04000354))
#define reg_G3X_CLRIMAGE_OFFSET (*(vu16 *) HW_IO(0x04000356))
#define reg_G3X_FOG_COLOR (*(vu32 *) HW_IO(0x04000358))
#define reg_G3X_FOG_OFFSET (*(vu16 *) HW_IO(0x0400035c))
#define reg_G3X_GXFIFO HW_G3_PORT(0x400)
#define reg_G3_MTX_MODE HW_G3_PORT(0x440)
#define reg_G3_MTX_PUSH HW_G3_PORT(0x444)
#define reg_G3_MTX_POP HW_G3_PORT(0x448)
#define reg_G3_MTX_STORE HW_G3_PORT(0x44c)
#define reg_G3_MTX_RESTORE HW_G3_PORT(0x450)
#define reg_G3_MTX_IDENTITY HW_G3_PORT(0x454)
#define reg_G3_MTX_LOAD_4x4 HW_G3_PORT(0x458)
#define reg_G3_MTX_LOAD_4x3 HW_G3_PORT(0x45c)
#define reg_G3_MTX_MULT_3x3 HW_G3_PORT(0x468)
#define reg_G3_MTX_SCALE HW_G3_PORT(0x46c)
#define reg_G3_MTX_TRANS HW_G3_PORT(0x470)
#define reg_G3_COLOR HW_G3_PORT(0x480)
#define reg_G3_NORMAL HW_G3_PORT(0x484)
#define reg_G3_TEXCOORD HW_G3_PORT(0x488)
#define reg_G3_VTX_16 HW_G3_PORT(0x48c)
#define reg_G3_VTX_10 HW_G3_PORT(0x490)
#define reg_G3_VTX_XY HW_G3_PORT(0x494)
#define reg_G3_POLYGON_ATTR HW_G3_PORT(0x4a4)
#define reg_G3_TEXIMAGE_PARAM HW_G3_PORT(0x4a8)
#define reg_G3_TEXPLTT_BASE HW_G3_PORT(0x4ac)
#define reg_G3_DIF_AMB HW_G3_PORT(0x4c0)
#define reg_G3_SPE_EMI HW_G3_PORT(0x4c4)
#define reg_G3_LIGHT_VECTOR HW_G3_PORT(0x4c8)
#define reg_G3_LIGHT_COLOR HW_G3_PORT(0x4cc)
#define reg_G3_SHININESS HW_G3_PORT(0x4d0)
#define reg_G3_BEGIN_VTXS HW_G3_PORT(0x500)
#define reg_G3_END_VTXS HW_G3_PORT(0x504)
#define reg_G3_SWAP_BUFFERS HW_G3_PORT(0x540)
#define reg_G3_VIEWPORT HW_G3_PORT(0x580)
#ifdef __cplusplus
struct HwG3Status {  // reads are plain memory, writes go to the 3D unit
    operator u32() const { return *(vu32 *) HW_IO(0x04000600); }
    void operator=(u32 value) const { hw_g3_write(0x600, value); }
    void operator|=(u32 value) const { hw_g3_write(0x600, *(vu32 *) HW_IO(0x04000600) | value); }
};
static const HwG3Status hw_g3_status = {};
#define reg_G3X_GXSTAT hw_g3_status
#else
#define reg_G3X_GXSTAT (*(vu32 *) HW_IO(0x04000600))
#endif
#define reg_GXS_DB_DISPCNT (*(vu32 *) HW_IO(0x04001000))
#define reg_G2S_DB_BG0CNT (*(vu16 *) HW_IO(0x04001008))
#define reg_G2S_DB_BG1CNT (*(vu16 *) HW_IO(0x0400100a))
#define reg_G2S_DB_BG2CNT (*(vu16 *) HW_IO(0x0400100c))
#define reg_G2S_DB_BG3CNT (*(vu16 *) HW_IO(0x0400100e))
#define reg_G2S_DB_BG0OFS (*(vu32 *) HW_IO(0x04001010))
#define reg_G2S_DB_BG1OFS (*(vu32 *) HW_IO(0x04001014))
#define reg_G2S_DB_BG2OFS (*(vu32 *) HW_IO(0x04001018))
#define reg_G2S_DB_BG3OFS (*(vu32 *) HW_IO(0x0400101c))
#define reg_G2S_DB_BG2PA (*(vu16 *) HW_IO(0x04001020))
#define reg_G2S_DB_BG3PA (*(vu16 *) HW_IO(0x04001030))
#define reg_G2S_DB_WIN0H (*(vu16 *) HW_IO(0x04001040))
#define reg_G2S_DB_WIN1H (*(vu16 *) HW_IO(0x04001042))
#define reg_G2S_DB_WIN0V (*(vu16 *) HW_IO(0x04001044))
#define reg_G2S_DB_WIN1V (*(vu16 *) HW_IO(0x04001046))
#define reg_G2S_DB_WININ (*(vu16 *) HW_IO(0x04001048))
#define reg_G2S_DB_WINOUT (*(vu16 *) HW_IO(0x0400104a))
#define reg_G2S_DB_MOSAIC (*(vu16 *) HW_IO(0x0400104c))
#define reg_G2S_DB_BLDCNT (*(vu16 *) HW_IO(0x04001050))
#define reg_GXS_DB_MASTER_BRIGHT (*(vu16 *) HW_IO(0x0400106c))
#define BG0_CHAR_U8() ((u8 *) G2_GetBG0CharPtr())
#define BG0_SCR_U16() ((u16 *) G2_GetBG0ScrPtr())
#define BG0_SCR_U8() ((u8 *) G2_GetBG0ScrPtr())
#define BG1_CHAR_U8() ((u8 *) G2_GetBG1CharPtr())
#define BG1_SCR_U16() ((u16 *) G2_GetBG1ScrPtr())
#define BG1_SCR_U8() ((u8 *) G2_GetBG1ScrPtr())
#define BG2_CHAR_U8() ((u8 *) G2_GetBG2CharPtr())
#define BG2_SCR_U16() ((u16 *) G2_GetBG2ScrPtr())
#define BG2_SCR_U8() ((u8 *) G2_GetBG2ScrPtr())
#define BG3_CHAR_U8() ((u8 *) G2_GetBG3CharPtr())
#define BG3_SCR_U16() ((u16 *) G2_GetBG3ScrPtr())
#define BG3_SCR_U8() ((u8 *) G2_GetBG3ScrPtr())
#define BG_PLTT_PTR ((void *) HW_BG_PLTT)
#define BG_PLTT_U8 ((u8 *) HW_BG_PLTT)
#define BG_PLTT_VU16 ((vu16 *) HW_BG_PLTT)
#define SUB_BG_PLTT_PTR ((void *) HW_DB_BG_PLTT)
#define SUB_BG_PLTT_U8 ((u8 *) HW_DB_BG_PLTT)
#define SUB_BG_PLTT_VU16 ((vu16 *) HW_DB_BG_PLTT)
#define SUB_OAM_PTR ((void *) HW_DB_OAM)
#define SUB_OBJ_PLTT_PTR ((void *) HW_DB_OBJ_PLTT)
#define SUB_OBJ_PLTT_U8 ((u8 *) HW_DB_OBJ_PLTT)
#define SUB_OBJ_VRAM_PTR ((void *) HW_DB_OBJ_VRAM)
#define SUB_OBJ_VRAM_U16 ((u16 *) HW_DB_OBJ_VRAM)
#define SUB_OBJ_VRAM_U8 ((u8 *) HW_DB_OBJ_VRAM)
#define HW_BG_PLTT ((u32) (hw_pal))
#define HW_BUTTON_XY_BUF ((vu16 *) (hw_shared + 0xfa8))
#define HW_DB_BG_PLTT ((u32) (hw_pal + 0x400))
#define HW_DB_OAM ((u32) (hw_oam + 0x400))
#define HW_DB_OBJ_PLTT ((u32) (hw_pal + 0x600))
#define HW_DB_OBJ_VRAM ((u32) (hw_vram + 0x600000))
#define HW_OBJ_PLTT ((u32) (hw_pal + 0x200))
#define HW_OBJ_VRAM ((u32) (hw_vram + 0x400000))
#define OBJ_PLTT_PTR ((void *) HW_OBJ_PLTT)
#define OBJ_PLTT_U8 ((u8 *) HW_OBJ_PLTT)
#define OBJ_VRAM_PTR ((void *) HW_OBJ_VRAM)
#define OBJ_VRAM_U16 ((u16 *) HW_OBJ_VRAM)
#define OBJ_VRAM_U8 ((u8 *) HW_OBJ_VRAM)
#define PAD_DETECT_FOLD_MASK 0x8000
#define REG_CP_DIVCNT_BUSY_MASK 0x8000
#define REG_CP_SQRTCNT_BUSY_MASK 0x8000
#define REG_G2_BG0CNT_PRIORITY_MASK 0x0003
#define REG_G3X_DISP3DCNT_ATE_MASK 0x0004
#define REG_G3X_DISP3DCNT_FME_MASK 0x0080
#define REG_G3X_DISP3DCNT_FMOD_MASK 0x0040
#define REG_G3X_DISP3DCNT_FOG_SHIFT_MASK 0x0f00
#define REG_G3X_DISP3DCNT_GO_MASK 0x2000
#define REG_G3X_DISP3DCNT_RO_MASK 0x1000
#define REG_G3X_DISP3DCNT_THS_MASK 0x0002
#define SUB_BG0_CHAR_U8() ((u8 *) G2S_GetBG0CharPtr())
#define SUB_BG0_SCR_U16() ((u16 *) G2S_GetBG0ScrPtr())
#define SUB_BG0_SCR_U8() ((u8 *) G2S_GetBG0ScrPtr())
#define SUB_BG1_CHAR_U8() ((u8 *) G2S_GetBG1CharPtr())
#define SUB_BG1_SCR_U16() ((u16 *) G2S_GetBG1ScrPtr())
#define SUB_BG1_SCR_U8() ((u8 *) G2S_GetBG1ScrPtr())
#define SUB_BG2_CHAR_U8() ((u8 *) G2S_GetBG2CharPtr())
#define SUB_BG2_SCR_U16() ((u16 *) G2S_GetBG2ScrPtr())
#define SUB_BG2_SCR_U8() ((u8 *) G2S_GetBG2ScrPtr())
#define SUB_BG3_CHAR_U32() ((u32 *) G2S_GetBG3CharPtr())
#define SUB_BG3_CHAR_U8() ((u8 *) G2S_GetBG3CharPtr())
#define SUB_BG3_SCR_U16() ((u16 *) G2S_GetBG3ScrPtr())
#define SUB_BG3_SCR_U32() ((u32 *) G2S_GetBG3ScrPtr())
#define SUB_BG3_SCR_U8() ((u8 *) G2S_GetBG3ScrPtr())
