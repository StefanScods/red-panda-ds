#include "cpu.h"
#include "gpu.h"
#include "interconnect.h"

// Control print statements.
#define LOG_LEVEL 2
#include "logger.h"

namespace RedPandaDS {
namespace Core {

namespace ARM9IOMemoryAddress {
enum ARM9IOMemoryAddress : uint32_t {
    DISPSTAT = 0x4000004,
    VCOUNT = 0x4000006,
    DMA0SAD = 0x40000B0,
    DMA0DAD = 0x40000B4,
    DMA0CNT_L = 0x40000B8,
    DMA0CNT_H = 0x40000BA,
    DMA1SAD = 0x40000BC,
    DMA1DAD = 0x40000C0,
    DMA1CNT_L = 0x40000C4,
    DMA1CNT_H = 0x40000C6,
    DMA2SAD = 0x40000C8,
    DMA2DAD = 0x40000CC,
    DMA2CNT_L = 0x40000D0,
    DMA2CNT_H = 0x40000D2,
    DMA3SAD = 0x40000D4,
    DMA3DAD = 0x40000D8,
    DMA3CNT_L = 0x40000DC,
    DMA3CNT_H = 0x40000DE,
    TM0CNT_L = 0x4000100,
    TM0CNT_H = 0x4000102,
    TM1CNT_L = 0x4000104,
    TM1CNT_H = 0x4000106,
    TM2CNT_L = 0x4000108,
    TM2CNT_H = 0x400010A,
    TM3CNT_L = 0x400010C,
    TM3CNT_H = 0x400010E,
    IPCSYNC = 0x4000180,
    IPCFIFOCNT = 0x4000184,
    IPCFIFOSEND = 0x4000188,
    IME = 0x04000208,
    IE = 0x04000210,
    IF = 0x04000214,
    EXMEMCNT = 0x04000204,
    WRAMCNT = 0x04000247,
    POSTFLG = 0x04000300,
    IPCFIFORECV = 0x4100000,
    DIVCNT = 0x4000280,
    DIV_NUMER_L = 0x4000290,
    DIV_NUMER_H = 0x4000294,
    DIV_DENOM_L = 0x4000298,
    DIV_DENOM_H = 0x400029C,
    DIV_RESULT_L = 0x40002A0,
    DIV_RESULT_H = 0x40002A4,
    DIVREM_RESULT_L = 0x40002A8,
    DIVREM_RESULT_H = 0x40002AC,
    SQRTCNT = 0x40002B0,
    SQRT_RESULT = 0x40002B4,
    SQRT_PARAM_L = 0x40002B8,
    SQRT_PARAM_H = 0x40002BC,
};
}

// ==================================================================================================
bool Interconnect::isIOAddressValidARM9(uint32_t addr) {
    // Word align mem accesses.
    addr &= ~0x3;
    // IO memory map.
    switch (addr) {
        case ARM9IOMemoryAddress::DISPSTAT:
        case ARM9IOMemoryAddress::VCOUNT:
        case ARM9IOMemoryAddress::DMA0SAD:
        case ARM9IOMemoryAddress::DMA0DAD:
        case ARM9IOMemoryAddress::DMA0CNT_L:
        case ARM9IOMemoryAddress::DMA0CNT_H:
        case ARM9IOMemoryAddress::DMA1SAD:
        case ARM9IOMemoryAddress::DMA1DAD:
        case ARM9IOMemoryAddress::DMA1CNT_L:
        case ARM9IOMemoryAddress::DMA1CNT_H:
        case ARM9IOMemoryAddress::DMA2SAD:
        case ARM9IOMemoryAddress::DMA2DAD:
        case ARM9IOMemoryAddress::DMA2CNT_L:
        case ARM9IOMemoryAddress::DMA2CNT_H:
        case ARM9IOMemoryAddress::DMA3SAD:
        case ARM9IOMemoryAddress::DMA3DAD:
        case ARM9IOMemoryAddress::DMA3CNT_L:
        case ARM9IOMemoryAddress::DMA3CNT_H:
        case ARM9IOMemoryAddress::TM0CNT_L:
        case ARM9IOMemoryAddress::TM0CNT_H:
        case ARM9IOMemoryAddress::TM1CNT_L:
        case ARM9IOMemoryAddress::TM1CNT_H:
        case ARM9IOMemoryAddress::TM2CNT_L:
        case ARM9IOMemoryAddress::TM2CNT_H:
        case ARM9IOMemoryAddress::TM3CNT_L:
        case ARM9IOMemoryAddress::TM3CNT_H:
        case ARM9IOMemoryAddress::IPCSYNC:
        case ARM9IOMemoryAddress::IPCFIFOCNT:
        case ARM9IOMemoryAddress::IPCFIFOSEND:
        case ARM9IOMemoryAddress::IME:
        case ARM9IOMemoryAddress::IE:
        case ARM9IOMemoryAddress::IF:
        case ARM9IOMemoryAddress::EXMEMCNT:
        case ARM9IOMemoryAddress::WRAMCNT:
        case ARM9IOMemoryAddress::POSTFLG:
        case ARM9IOMemoryAddress::IPCFIFORECV:
        case ARM9IOMemoryAddress::DIVCNT:
        case ARM9IOMemoryAddress::DIV_NUMER_L:
        case ARM9IOMemoryAddress::DIV_NUMER_H:
        case ARM9IOMemoryAddress::DIV_DENOM_L:
        case ARM9IOMemoryAddress::DIV_DENOM_H:
        case ARM9IOMemoryAddress::DIV_RESULT_L:
        case ARM9IOMemoryAddress::DIV_RESULT_H:
        case ARM9IOMemoryAddress::DIVREM_RESULT_L:
        case ARM9IOMemoryAddress::DIVREM_RESULT_H:
        case ARM9IOMemoryAddress::SQRTCNT:
        case ARM9IOMemoryAddress::SQRT_RESULT:
        case ARM9IOMemoryAddress::SQRT_PARAM_L:
        case ARM9IOMemoryAddress::SQRT_PARAM_H:
            return true;
        default:
            return false;
    }
    return false;
}
// ==================================================================================================
uint32_t Interconnect::read32IOARM9(uint32_t addr) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // Word align mem accesses.
    addr &= ~0x3;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0SAD, arm9ptr->readDMASourceAddress(0))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0DAD, arm9ptr->readDMADestAddress(0))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0CNT_L,
                   (static_cast<uint32_t>(arm9ptr->readDMAControl(0, false)) << 16) |
                       arm9ptr->readDMAControl(0, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1SAD, arm9ptr->readDMASourceAddress(1))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1DAD, arm9ptr->readDMADestAddress(1))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1CNT_L,
                   (static_cast<uint32_t>(arm9ptr->readDMAControl(1, false)) << 16) |
                       arm9ptr->readDMAControl(1, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2SAD, arm9ptr->readDMASourceAddress(2))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2DAD, arm9ptr->readDMADestAddress(2))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2CNT_L,
                   (static_cast<uint32_t>(arm9ptr->readDMAControl(2, false)) << 16) |
                       arm9ptr->readDMAControl(2, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3SAD, arm9ptr->readDMASourceAddress(3))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3DAD, arm9ptr->readDMADestAddress(3))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3CNT_L,
                   (static_cast<uint32_t>(arm9ptr->readDMAControl(3, false)) << 16) |
                       arm9ptr->readDMAControl(3, true))
        IOMAP_CASE(ARM9IOMemoryAddress::TM0CNT_L,
                   (static_cast<uint32_t>(arm9ptr->timers[0].readCNT_H()) << 16) |
                       arm9ptr->timers[0].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM1CNT_L,
                   (static_cast<uint32_t>(arm9ptr->timers[1].readCNT_H()) << 16) |
                       arm9ptr->timers[1].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM2CNT_L,
                   (static_cast<uint32_t>(arm9ptr->timers[2].readCNT_H()) << 16) |
                       arm9ptr->timers[2].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM3CNT_L,
                   (static_cast<uint32_t>(arm9ptr->timers[3].readCNT_H()) << 16) |
                       arm9ptr->timers[3].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::IPCSYNC, arm9ptr->readIPCSYNC())
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFOCNT, arm9ptr->readIPCFIFOCNT())
        IOMAP_CASE(ARM9IOMemoryAddress::IME, arm9ptr->readIME())
        IOMAP_CASE(ARM9IOMemoryAddress::IE, arm9ptr->readIE())
        IOMAP_CASE(ARM9IOMemoryAddress::IF, arm9ptr->readIF())
        IOMAP_CASE(ARM9IOMemoryAddress::POSTFLG, arm9ptr->postBoot)
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFORECV, arm9ptr->readIPCFIFORECV())
        IOMAP_CASE(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.readDIVCNT())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_NUMER_L, arm9ptr->divEngine.readDIV_NUMER_L())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_NUMER_H, arm9ptr->divEngine.readDIV_NUMER_H())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_DENOM_L, arm9ptr->divEngine.readDIV_DENOM_L())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_DENOM_H, arm9ptr->divEngine.readDIV_DENOM_H())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_RESULT_L, arm9ptr->divEngine.readDIV_RESULT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_RESULT_H, arm9ptr->divEngine.readDIV_RESULT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::DIVREM_RESULT_L, arm9ptr->divEngine.readDIV_REM_RESULT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::DIVREM_RESULT_H, arm9ptr->divEngine.readDIV_REM_RESULT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.readSQRTCNT())
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_RESULT, arm9ptr->sqrtEngine.readSQRT_RESULT())
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_PARAM_L, arm9ptr->sqrtEngine.readSQRT_PARAM_L())
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_PARAM_H, arm9ptr->sqrtEngine.readSQRT_PARAM_H())
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 32-bit read at " << hexString(addr));
            return INVALID_MEM_32BIT;
    }
    return INVALID_MEM_32BIT;
}
// ==================================================================================================
uint16_t Interconnect::read16IOARM9(uint32_t addr) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // Half word align mem accesses.
    addr &= ~0x1;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE(ARM9IOMemoryAddress::VCOUNT, gpu->readVCOUNT())
        IOMAP_CASE(ARM9IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA0SAD, arm9ptr->readDMASourceAddress(0))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA0DAD, arm9ptr->readDMADestAddress(0))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0CNT_L, arm9ptr->readDMAControl(0, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0CNT_H, arm9ptr->readDMAControl(0, false))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA1SAD, arm9ptr->readDMASourceAddress(1))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA1DAD, arm9ptr->readDMADestAddress(1))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1CNT_L, arm9ptr->readDMAControl(1, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1CNT_H, arm9ptr->readDMAControl(1, false))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA2SAD, arm9ptr->readDMASourceAddress(2))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA2DAD, arm9ptr->readDMADestAddress(2))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2CNT_L, arm9ptr->readDMAControl(2, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2CNT_H, arm9ptr->readDMAControl(2, false))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA3SAD, arm9ptr->readDMASourceAddress(3))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DMA3DAD, arm9ptr->readDMADestAddress(3))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3CNT_L, arm9ptr->readDMAControl(3, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3CNT_H, arm9ptr->readDMAControl(3, false))
        IOMAP_CASE(ARM9IOMemoryAddress::TM0CNT_L, arm9ptr->timers[0].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM0CNT_H, arm9ptr->timers[0].readCNT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::TM1CNT_L, arm9ptr->timers[1].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM1CNT_H, arm9ptr->timers[1].readCNT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::TM2CNT_L, arm9ptr->timers[2].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM2CNT_H, arm9ptr->timers[2].readCNT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::TM3CNT_L, arm9ptr->timers[3].readCNT_L())
        IOMAP_CASE(ARM9IOMemoryAddress::TM3CNT_H, arm9ptr->timers[3].readCNT_H())
        IOMAP_CASE(ARM9IOMemoryAddress::IPCSYNC, arm9ptr->readIPCSYNC())
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFOCNT, arm9ptr->readIPCFIFOCNT())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::IME, arm9ptr->readIME())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::IE, arm9ptr->readIE())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::IF, arm9ptr->readIF())
        IOMAP_CASE(ARM9IOMemoryAddress::EXMEMCNT, arm9ptr->readEXMEMCNT())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::POSTFLG,
                                static_cast<uint32_t>(arm9ptr->postBoot))
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.readDIVCNT())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_NUMER_L,
                                arm9ptr->divEngine.readDIV_NUMER_L())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_NUMER_H,
                                arm9ptr->divEngine.readDIV_NUMER_H())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_DENOM_L,
                                arm9ptr->divEngine.readDIV_DENOM_L())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_DENOM_H,
                                arm9ptr->divEngine.readDIV_DENOM_H())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_RESULT_L,
                                arm9ptr->divEngine.readDIV_RESULT_L())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIV_RESULT_H,
                                arm9ptr->divEngine.readDIV_RESULT_H())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIVREM_RESULT_L,
                                arm9ptr->divEngine.readDIV_REM_RESULT_L())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::DIVREM_RESULT_H,
                                arm9ptr->divEngine.readDIV_REM_RESULT_H())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.readSQRTCNT())
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_RESULT, arm9ptr->sqrtEngine.readSQRT_RESULT())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::SQRT_PARAM_L,
                                arm9ptr->sqrtEngine.readSQRT_PARAM_L())
        IOMAP_CASE_READ16_32BIT(ARM9IOMemoryAddress::SQRT_PARAM_H,
                                arm9ptr->sqrtEngine.readSQRT_PARAM_H())
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 16-bit read at " << hexString(addr));
            return INVALID_MEM_16BIT;
    }
    return INVALID_MEM_16BIT;
}
// ==================================================================================================
uint8_t Interconnect::read8IOARM9(uint32_t addr) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::VCOUNT, gpu->readVCOUNT())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA0SAD, arm9ptr->readDMASourceAddress(0))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA0DAD, arm9ptr->readDMADestAddress(0))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA0CNT_L, arm9ptr->readDMAControl(0, true))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA0CNT_H, arm9ptr->readDMAControl(0, false))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA1SAD, arm9ptr->readDMASourceAddress(1))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA1DAD, arm9ptr->readDMADestAddress(1))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA1CNT_L, arm9ptr->readDMAControl(1, true))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA1CNT_H, arm9ptr->readDMAControl(1, false))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA2SAD, arm9ptr->readDMASourceAddress(2))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA2DAD, arm9ptr->readDMADestAddress(2))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA2CNT_L, arm9ptr->readDMAControl(2, true))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA2CNT_H, arm9ptr->readDMAControl(2, false))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA3SAD, arm9ptr->readDMASourceAddress(3))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DMA3DAD, arm9ptr->readDMADestAddress(3))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA3CNT_L, arm9ptr->readDMAControl(3, true))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::DMA3CNT_H, arm9ptr->readDMAControl(3, false))
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM0CNT_L, arm9ptr->timers[0].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM0CNT_H, arm9ptr->timers[0].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM1CNT_L, arm9ptr->timers[1].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM1CNT_H, arm9ptr->timers[1].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM2CNT_L, arm9ptr->timers[2].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM2CNT_H, arm9ptr->timers[2].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM3CNT_L, arm9ptr->timers[3].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM9IOMemoryAddress::TM3CNT_H, arm9ptr->timers[3].readCNT_H())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::EXMEMCNT, arm9ptr->readEXMEMCNT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::IME, arm9ptr->readIME())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::IE, arm9ptr->readIE())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::IF, arm9ptr->readIF())
        IOMAP_CASE(ARM9IOMemoryAddress::WRAMCNT, arm9ptr->readWRAMCNT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::POSTFLG,
                               static_cast<uint32_t>(arm9ptr->postBoot))
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.readDIVCNT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_NUMER_L,
                               arm9ptr->divEngine.readDIV_NUMER_L())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_NUMER_H,
                               arm9ptr->divEngine.readDIV_NUMER_H())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_DENOM_L,
                               arm9ptr->divEngine.readDIV_DENOM_L())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_DENOM_H,
                               arm9ptr->divEngine.readDIV_DENOM_H())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_RESULT_L,
                               arm9ptr->divEngine.readDIV_RESULT_L())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIV_RESULT_H,
                               arm9ptr->divEngine.readDIV_RESULT_H())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIVREM_RESULT_L,
                               arm9ptr->divEngine.readDIV_REM_RESULT_L())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::DIVREM_RESULT_H,
                               arm9ptr->divEngine.readDIV_REM_RESULT_H())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.readSQRTCNT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::SQRT_RESULT,
                               arm9ptr->sqrtEngine.readSQRT_RESULT())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::SQRT_PARAM_L,
                               arm9ptr->sqrtEngine.readSQRT_PARAM_L())
        IOMAP_CASE_READ8_32BIT(ARM9IOMemoryAddress::SQRT_PARAM_H,
                               arm9ptr->sqrtEngine.readSQRT_PARAM_H())
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 8-bit read at " << hexString(addr));
            return INVALID_MEM_8BIT;
    }
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void Interconnect::write32IOARM9(uint32_t addr, uint32_t data) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // Word align mem accesses.
    addr &= ~0x3;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0SAD, arm9ptr->writeDMASourceAddress(0, data))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0DAD, arm9ptr->writeDMADestAddress(0, data))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::DMA0CNT_L,
                              arm9ptr->writeDMAControl(0, data, true),
                              arm9ptr->writeDMAControl(0, data >> 16, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1SAD, arm9ptr->writeDMASourceAddress(1, data))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1DAD, arm9ptr->writeDMADestAddress(1, data))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::DMA1CNT_L,
                              arm9ptr->writeDMAControl(1, data, true),
                              arm9ptr->writeDMAControl(1, data >> 16, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2SAD, arm9ptr->writeDMASourceAddress(2, data))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2DAD, arm9ptr->writeDMADestAddress(2, data))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::DMA2CNT_L,
                              arm9ptr->writeDMAControl(2, data, true),
                              arm9ptr->writeDMAControl(2, data >> 16, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3SAD, arm9ptr->writeDMASourceAddress(3, data))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3DAD, arm9ptr->writeDMADestAddress(3, data))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::DMA3CNT_L,
                              arm9ptr->writeDMAControl(3, data, true),
                              arm9ptr->writeDMAControl(3, data >> 16, false))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::TM0CNT_L,
                              arm9ptr->timers[0].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm9ptr->timers[0].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::TM1CNT_L,
                              arm9ptr->timers[1].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm9ptr->timers[1].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::TM2CNT_L,
                              arm9ptr->timers[2].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm9ptr->timers[2].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM9IOMemoryAddress::TM3CNT_L,
                              arm9ptr->timers[3].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm9ptr->timers[3].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE(ARM9IOMemoryAddress::IPCSYNC, arm9ptr->writeIPCSYNC(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFOCNT, arm9ptr->writeIPCFIFOCNT(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFOSEND, arm9ptr->writeIPCFIFOSEND(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.writeDIVCNT(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_NUMER_L, arm9ptr->divEngine.writeDIV_NUMER_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_NUMER_H, arm9ptr->divEngine.writeDIV_NUMER_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_DENOM_L, arm9ptr->divEngine.writeDIV_DENOM_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DIV_DENOM_H, arm9ptr->divEngine.writeDIV_DENOM_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.writeSQRTCNT(data))
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_PARAM_L, arm9ptr->sqrtEngine.writeSQRT_PARAM_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::SQRT_PARAM_H, arm9ptr->sqrtEngine.writeSQRT_PARAM_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IME, arm9ptr->writeIME(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IE, arm9ptr->writeIE(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IF, arm9ptr->writeIF(data))
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 32-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write16IOARM9(uint32_t addr, uint16_t data) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // Half word align mem accesses.
    addr &= ~0x1;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE(ARM9IOMemoryAddress::DISPSTAT, gpu->writeDISPSTAT(data))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0CNT_L, arm9ptr->writeDMAControl(0, data, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA0CNT_H, arm9ptr->writeDMAControl(0, data, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1CNT_L, arm9ptr->writeDMAControl(1, data, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA1CNT_H, arm9ptr->writeDMAControl(1, data, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2CNT_L, arm9ptr->writeDMAControl(2, data, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA2CNT_H, arm9ptr->writeDMAControl(2, data, false))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3CNT_L, arm9ptr->writeDMAControl(3, data, true))
        IOMAP_CASE(ARM9IOMemoryAddress::DMA3CNT_H, arm9ptr->writeDMAControl(3, data, false))
        IOMAP_CASE(ARM9IOMemoryAddress::TM0CNT_L, arm9ptr->timers[0].writeCNT_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM0CNT_H, arm9ptr->timers[0].writeCNT_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM1CNT_L, arm9ptr->timers[1].writeCNT_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM1CNT_H, arm9ptr->timers[1].writeCNT_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM2CNT_L, arm9ptr->timers[2].writeCNT_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM2CNT_H, arm9ptr->timers[2].writeCNT_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM3CNT_L, arm9ptr->timers[3].writeCNT_L(data))
        IOMAP_CASE(ARM9IOMemoryAddress::TM3CNT_H, arm9ptr->timers[3].writeCNT_H(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IPCSYNC, arm9ptr->writeIPCSYNC(data))
        IOMAP_CASE(ARM9IOMemoryAddress::IPCFIFOCNT, arm9ptr->writeIPCFIFOCNT(data))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::IME, arm9ptr->readIME(), arm9ptr->writeIME(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::IE, arm9ptr->readIE(), arm9ptr->writeIE(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::IF, 0u, arm9ptr->writeIF(val))
        IOMAP_CASE(ARM9IOMemoryAddress::EXMEMCNT, arm9ptr->writeEXMEMCNT(data))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.readDIVCNT(),
                               arm9ptr->divEngine.writeDIVCNT(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::DIV_NUMER_L,
                               arm9ptr->divEngine.readDIV_NUMER_L(),
                               arm9ptr->divEngine.writeDIV_NUMER_L(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::DIV_NUMER_H,
                               arm9ptr->divEngine.readDIV_NUMER_H(),
                               arm9ptr->divEngine.writeDIV_NUMER_H(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::DIV_DENOM_L,
                               arm9ptr->divEngine.readDIV_DENOM_L(),
                               arm9ptr->divEngine.writeDIV_DENOM_L(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::DIV_DENOM_H,
                               arm9ptr->divEngine.readDIV_DENOM_H(),
                               arm9ptr->divEngine.writeDIV_DENOM_H(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.readSQRTCNT(),
                               arm9ptr->sqrtEngine.writeSQRTCNT(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::SQRT_PARAM_L,
                               arm9ptr->sqrtEngine.readSQRT_PARAM_L(),
                               arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val))
        IOMAP_CASE_WRITE16_RMW(ARM9IOMemoryAddress::SQRT_PARAM_H,
                               arm9ptr->sqrtEngine.readSQRT_PARAM_H(),
                               arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val))
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 16-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write8IOARM9(uint32_t addr, uint8_t data) {
    ARM946ES* arm9ptr = (ARM946ES*)arm9;
    // IO memory map.
    switch (addr) {
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM9IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT(),
                                    gpu->writeDISPSTAT(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::IME, arm9ptr->readIME(), arm9ptr->writeIME(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::IE, arm9ptr->readIE(), arm9ptr->writeIE(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::IF, 0u, arm9ptr->writeIF(val))
        IOMAP_CASE(ARM9IOMemoryAddress::WRAMCNT, arm9ptr->writeWRAMCNT(data))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::DIVCNT, arm9ptr->divEngine.readDIVCNT(),
                              arm9ptr->divEngine.writeDIVCNT(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::DIV_NUMER_L,
                              arm9ptr->divEngine.readDIV_NUMER_L(),
                              arm9ptr->divEngine.writeDIV_NUMER_L(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::DIV_NUMER_H,
                              arm9ptr->divEngine.readDIV_NUMER_H(),
                              arm9ptr->divEngine.writeDIV_NUMER_H(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::DIV_DENOM_L,
                              arm9ptr->divEngine.readDIV_DENOM_L(),
                              arm9ptr->divEngine.writeDIV_DENOM_L(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::DIV_DENOM_H,
                              arm9ptr->divEngine.readDIV_DENOM_H(),
                              arm9ptr->divEngine.writeDIV_DENOM_H(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::SQRTCNT, arm9ptr->sqrtEngine.readSQRTCNT(),
                              arm9ptr->sqrtEngine.writeSQRTCNT(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::SQRT_PARAM_L,
                              arm9ptr->sqrtEngine.readSQRT_PARAM_L(),
                              arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val))
        IOMAP_CASE_WRITE8_RMW(ARM9IOMemoryAddress::SQRT_PARAM_H,
                              arm9ptr->sqrtEngine.readSQRT_PARAM_H(),
                              arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val))
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 8-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
