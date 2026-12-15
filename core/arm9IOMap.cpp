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
        case ARM9IOMemoryAddress::DMA0SAD: {
            return arm9ptr->readDMASourceAddress(0);
        }
        case ARM9IOMemoryAddress::DMA0DAD: {
            return arm9ptr->readDMADestAddress(0);
        }
        case ARM9IOMemoryAddress::DMA0CNT_L: {
            uint32_t result = arm9ptr->readDMAControl(0, false);
            result = (result << 16) | arm9ptr->readDMAControl(0, true);
            return result;
        }
        case ARM9IOMemoryAddress::DMA1SAD: {
            return arm9ptr->readDMASourceAddress(1);
        }
        case ARM9IOMemoryAddress::DMA1DAD: {
            return arm9ptr->readDMADestAddress(1);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L: {
            uint32_t result = arm9ptr->readDMAControl(1, false);
            result = (result << 16) | arm9ptr->readDMAControl(1, true);
            return result;
        }
        case ARM9IOMemoryAddress::DMA2SAD: {
            return arm9ptr->readDMASourceAddress(2);
        }
        case ARM9IOMemoryAddress::DMA2DAD: {
            return arm9ptr->readDMADestAddress(2);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L: {
            uint32_t result = arm9ptr->readDMAControl(2, false);
            result = (result << 16) | arm9ptr->readDMAControl(2, true);
            return result;
        }
        case ARM9IOMemoryAddress::DMA3SAD: {
            return arm9ptr->readDMASourceAddress(3);
        }
        case ARM9IOMemoryAddress::DMA3DAD: {
            return arm9ptr->readDMADestAddress(3);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L: {
            uint32_t result = arm9ptr->readDMAControl(3, false);
            result = (result << 16) | arm9ptr->readDMAControl(3, true);
            return result;
        }
        case ARM9IOMemoryAddress::TM0CNT_L: {
            uint32_t result = arm9ptr->timers[0].readCNT_H();
            result = (result << 16) | arm9ptr->timers[0].readCNT_L();
            return result;
        }
        case ARM9IOMemoryAddress::TM1CNT_L: {
            uint32_t result = arm9ptr->timers[1].readCNT_H();
            result = (result << 16) | arm9ptr->timers[1].readCNT_L();
            return result;
        }
        case ARM9IOMemoryAddress::TM2CNT_L: {
            uint32_t result = arm9ptr->timers[2].readCNT_H();
            result = (result << 16) | arm9ptr->timers[2].readCNT_L();
            return result;
        }
        case ARM9IOMemoryAddress::TM3CNT_L: {
            uint32_t result = arm9ptr->timers[3].readCNT_H();
            result = (result << 16) | arm9ptr->timers[3].readCNT_L();
            return result;
        }
        case ARM9IOMemoryAddress::IPCSYNC: {
            return arm9ptr->readIPCSYNC();
        }
        case ARM9IOMemoryAddress::IPCFIFOCNT: {
            return arm9ptr->readIPCFIFOCNT();
        }
        case ARM9IOMemoryAddress::IME: {
            return arm9ptr->readIME();
        }
        case ARM9IOMemoryAddress::IE: {
            return arm9ptr->readIE();
        }
        case ARM9IOMemoryAddress::IF: {
            return arm9ptr->readIF();
        }
        case ARM9IOMemoryAddress::POSTFLG: {
            return arm9ptr->postBoot;
        }
        case ARM9IOMemoryAddress::IPCFIFORECV: {
            return arm9ptr->readIPCFIFORECV();
        }
        case ARM9IOMemoryAddress::DIVCNT: {
            return arm9ptr->divEngine.readDIVCNT();
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            return arm9ptr->divEngine.readDIV_NUMER_L();
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H: {
            return arm9ptr->divEngine.readDIV_NUMER_H();
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            return arm9ptr->divEngine.readDIV_DENOM_L();
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H: {
            return arm9ptr->divEngine.readDIV_DENOM_H();
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L: {
            return arm9ptr->divEngine.readDIV_RESULT_L();
        }
        case ARM9IOMemoryAddress::DIV_RESULT_H: {
            return arm9ptr->divEngine.readDIV_RESULT_H();
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L: {
            return arm9ptr->divEngine.readDIV_REM_RESULT_L();
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_H: {
            return arm9ptr->divEngine.readDIV_REM_RESULT_H();
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            return arm9ptr->sqrtEngine.readSQRTCNT();
        }
        case ARM9IOMemoryAddress::SQRT_RESULT: {
            return arm9ptr->sqrtEngine.readSQRT_RESULT();
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            return arm9ptr->sqrtEngine.readSQRT_PARAM_L();
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H: {
            return arm9ptr->sqrtEngine.readSQRT_PARAM_H();
        }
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
        case ARM9IOMemoryAddress::VCOUNT: {
            return gpu->readVCOUNT();
        }
        case ARM9IOMemoryAddress::DMA0SAD: {
            return readBits(arm9ptr->readDMASourceAddress(0), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA0SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(0), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA0DAD: {
            return readBits(arm9ptr->readDMADestAddress(0), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA0DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(0), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA0CNT_L: {
            return arm9ptr->readDMAControl(0, true);
        }
        case ARM9IOMemoryAddress::DMA0CNT_H: {
            return arm9ptr->readDMAControl(0, false);
        }
        case ARM9IOMemoryAddress::DMA1SAD: {
            return readBits(arm9ptr->readDMASourceAddress(1), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA1SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(1), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA1DAD: {
            return readBits(arm9ptr->readDMADestAddress(1), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA1DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(1), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L: {
            return arm9ptr->readDMAControl(1, true);
        }
        case ARM9IOMemoryAddress::DMA1CNT_H: {
            return arm9ptr->readDMAControl(1, false);
        }
        case ARM9IOMemoryAddress::DMA2SAD: {
            return readBits(arm9ptr->readDMASourceAddress(2), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA2SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(2), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA2DAD: {
            return readBits(arm9ptr->readDMADestAddress(2), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA2DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(2), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L: {
            return arm9ptr->readDMAControl(2, true);
        }
        case ARM9IOMemoryAddress::DMA2CNT_H: {
            return arm9ptr->readDMAControl(2, false);
        }
        case ARM9IOMemoryAddress::DMA3SAD: {
            return readBits(arm9ptr->readDMASourceAddress(3), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA3SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(3), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA3DAD: {
            return readBits(arm9ptr->readDMADestAddress(3), 0, 15);
        }
        case ARM9IOMemoryAddress::DMA3DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(3), 16, 31);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L: {
            return arm9ptr->readDMAControl(3, true);
        }
        case ARM9IOMemoryAddress::DMA3CNT_H: {
            return arm9ptr->readDMAControl(3, false);
        }
        case ARM9IOMemoryAddress::TM0CNT_L: {
            return arm9ptr->timers[0].readCNT_L();
        }
        case ARM9IOMemoryAddress::TM0CNT_H: {
            return arm9ptr->timers[0].readCNT_H();
        }
        case ARM9IOMemoryAddress::TM1CNT_L: {
            return arm9ptr->timers[1].readCNT_L();
        }
        case ARM9IOMemoryAddress::TM1CNT_H: {
            return arm9ptr->timers[1].readCNT_H();
        }
        case ARM9IOMemoryAddress::TM2CNT_L: {
            return arm9ptr->timers[2].readCNT_L();
        }
        case ARM9IOMemoryAddress::TM2CNT_H: {
            return arm9ptr->timers[2].readCNT_H();
        }
        case ARM9IOMemoryAddress::TM3CNT_L: {
            return arm9ptr->timers[3].readCNT_L();
        }
        case ARM9IOMemoryAddress::TM3CNT_H: {
            return arm9ptr->timers[3].readCNT_H();
        }
        case ARM9IOMemoryAddress::IPCSYNC: {
            return arm9ptr->readIPCSYNC();
        }
        case ARM9IOMemoryAddress::IPCFIFOCNT: {
            return arm9ptr->readIPCFIFOCNT();
        }
        case ARM9IOMemoryAddress::IME: {
            return readBits(arm9ptr->readIME(), 0, 15);
        }
        case ARM9IOMemoryAddress::IME + 2: {
            return readBits(arm9ptr->readIME(), 16, 31);
        }
        case ARM9IOMemoryAddress::IE: {
            return readBits(arm9ptr->readIE(), 0, 15);
        }
        case ARM9IOMemoryAddress::IE + 2: {
            return readBits(arm9ptr->readIE(), 16, 31);
        }
        case ARM9IOMemoryAddress::IF: {
            return readBits(arm9ptr->readIF(), 0, 15);
        }
        case ARM9IOMemoryAddress::IF + 2: {
            return readBits(arm9ptr->readIF(), 16, 31);
        }
        case ARM9IOMemoryAddress::EXMEMCNT: {
            return arm9ptr->readEXMEMCNT();
        }
        case ARM9IOMemoryAddress::POSTFLG: {
            return arm9ptr->postBoot;
        }
        case ARM9IOMemoryAddress::POSTFLG + 2: {
            return 0;
        }
        case ARM9IOMemoryAddress::DIVCNT: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 0, 15);
        }
        case ARM9IOMemoryAddress::DIVCNT + 2: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 16, 31);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            return arm9ptr->divEngine.readDIV_NUMER_L();
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 2: {
            return arm9ptr->divEngine.readDIV_NUMER_H();
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            return arm9ptr->divEngine.readDIV_DENOM_L();
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 2: {
            return arm9ptr->divEngine.readDIV_DENOM_H();
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L: {
            return arm9ptr->divEngine.readDIV_RESULT_L();
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L + 2: {
            return arm9ptr->divEngine.readDIV_RESULT_H();
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L: {
            return arm9ptr->divEngine.readDIV_REM_RESULT_L();
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L + 2: {
            return arm9ptr->divEngine.readDIV_REM_RESULT_H();
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 0, 15);
        }
        case ARM9IOMemoryAddress::SQRTCNT + 2: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 16, 31);
        }
        case ARM9IOMemoryAddress::SQRT_RESULT: {
            return arm9ptr->sqrtEngine.readSQRT_RESULT();
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            return arm9ptr->sqrtEngine.readSQRT_PARAM_L();
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 2: {
            return arm9ptr->sqrtEngine.readSQRT_PARAM_H();
        }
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
        case ARM9IOMemoryAddress::VCOUNT: {
            return readBits(gpu->readVCOUNT(), 0, 7);
        }
        case ARM9IOMemoryAddress::VCOUNT + 1: {
            return readBits(gpu->readVCOUNT(), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA0SAD: {
            return readBits(arm9ptr->readDMASourceAddress(0), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA0SAD + 1: {
            return readBits(arm9ptr->readDMASourceAddress(0), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA0SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(0), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA0SAD + 3: {
            return readBits(arm9ptr->readDMASourceAddress(0), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA0DAD: {
            return readBits(arm9ptr->readDMADestAddress(0), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA0DAD + 1: {
            return readBits(arm9ptr->readDMADestAddress(0), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA0DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(0), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA0DAD + 3: {
            return readBits(arm9ptr->readDMADestAddress(0), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA0CNT_L: {
            return readBits(arm9ptr->readDMAControl(0, true), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA0CNT_L + 1: {
            return readBits(arm9ptr->readDMAControl(0, true), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA0CNT_H: {
            return readBits(arm9ptr->readDMAControl(0, false), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA0CNT_H + 1: {
            return readBits(arm9ptr->readDMAControl(0, false), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA1SAD: {
            return readBits(arm9ptr->readDMASourceAddress(1), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA1SAD + 1: {
            return readBits(arm9ptr->readDMASourceAddress(1), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA1SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(1), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA1SAD + 3: {
            return readBits(arm9ptr->readDMASourceAddress(1), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA1DAD: {
            return readBits(arm9ptr->readDMADestAddress(1), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA1DAD + 1: {
            return readBits(arm9ptr->readDMADestAddress(1), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA1DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(1), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA1DAD + 3: {
            return readBits(arm9ptr->readDMADestAddress(1), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L: {
            return readBits(arm9ptr->readDMAControl(1, true), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L + 1: {
            return readBits(arm9ptr->readDMAControl(1, true), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA1CNT_H: {
            return readBits(arm9ptr->readDMAControl(1, false), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA1CNT_H + 1: {
            return readBits(arm9ptr->readDMAControl(1, false), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA2SAD: {
            return readBits(arm9ptr->readDMASourceAddress(2), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA2SAD + 1: {
            return readBits(arm9ptr->readDMASourceAddress(2), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA2SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(2), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA2SAD + 3: {
            return readBits(arm9ptr->readDMASourceAddress(2), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA2DAD: {
            return readBits(arm9ptr->readDMADestAddress(2), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA2DAD + 1: {
            return readBits(arm9ptr->readDMADestAddress(2), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA2DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(2), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA2DAD + 3: {
            return readBits(arm9ptr->readDMADestAddress(2), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L: {
            return readBits(arm9ptr->readDMAControl(2, true), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L + 1: {
            return readBits(arm9ptr->readDMAControl(2, true), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA2CNT_H: {
            return readBits(arm9ptr->readDMAControl(2, false), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA2CNT_H + 1: {
            return readBits(arm9ptr->readDMAControl(2, false), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA3SAD: {
            return readBits(arm9ptr->readDMASourceAddress(3), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA3SAD + 1: {
            return readBits(arm9ptr->readDMASourceAddress(3), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA3SAD + 2: {
            return readBits(arm9ptr->readDMASourceAddress(3), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA3SAD + 3: {
            return readBits(arm9ptr->readDMASourceAddress(3), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA3DAD: {
            return readBits(arm9ptr->readDMADestAddress(3), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA3DAD + 1: {
            return readBits(arm9ptr->readDMADestAddress(3), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA3DAD + 2: {
            return readBits(arm9ptr->readDMADestAddress(3), 16, 23);
        }
        case ARM9IOMemoryAddress::DMA3DAD + 3: {
            return readBits(arm9ptr->readDMADestAddress(3), 24, 31);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L: {
            return readBits(arm9ptr->readDMAControl(3, true), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L + 1: {
            return readBits(arm9ptr->readDMAControl(3, true), 8, 15);
        }
        case ARM9IOMemoryAddress::DMA3CNT_H: {
            return readBits(arm9ptr->readDMAControl(3, false), 0, 7);
        }
        case ARM9IOMemoryAddress::DMA3CNT_H + 1: {
            return readBits(arm9ptr->readDMAControl(3, false), 8, 15);
        }
        case ARM9IOMemoryAddress::TM0CNT_L: {
            return readBits(arm9ptr->timers[0].readCNT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM0CNT_L + 1: {
            return readBits(arm9ptr->timers[0].readCNT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM0CNT_H: {
            return readBits(arm9ptr->timers[0].readCNT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM0CNT_H + 1: {
            return readBits(arm9ptr->timers[0].readCNT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM1CNT_L: {
            return readBits(arm9ptr->timers[1].readCNT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM1CNT_L + 1: {
            return readBits(arm9ptr->timers[1].readCNT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM1CNT_H: {
            return readBits(arm9ptr->timers[1].readCNT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM1CNT_H + 1: {
            return readBits(arm9ptr->timers[1].readCNT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM2CNT_L: {
            return readBits(arm9ptr->timers[2].readCNT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM2CNT_L + 1: {
            return readBits(arm9ptr->timers[2].readCNT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM2CNT_H: {
            return readBits(arm9ptr->timers[2].readCNT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM2CNT_H + 1: {
            return readBits(arm9ptr->timers[2].readCNT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM3CNT_L: {
            return readBits(arm9ptr->timers[3].readCNT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM3CNT_L + 1: {
            return readBits(arm9ptr->timers[3].readCNT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::TM3CNT_H: {
            return readBits(arm9ptr->timers[3].readCNT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::TM3CNT_H + 1: {
            return readBits(arm9ptr->timers[3].readCNT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::EXMEMCNT: {
            return readBits(arm9ptr->readEXMEMCNT(), 0, 7);
        }
        case ARM9IOMemoryAddress::EXMEMCNT + 1: {
            return readBits(arm9ptr->readEXMEMCNT(), 8, 15);
        }
        case ARM9IOMemoryAddress::EXMEMCNT + 2: {
            return readBits(arm9ptr->readEXMEMCNT(), 16, 23);
        }
        case ARM9IOMemoryAddress::EXMEMCNT + 3: {
            return readBits(arm9ptr->readEXMEMCNT(), 24, 31);
        }
        case ARM9IOMemoryAddress::IME: {
            return readBits(arm9ptr->readIME(), 0, 7);
        }
        case ARM9IOMemoryAddress::IME + 1: {
            return readBits(arm9ptr->readIME(), 8, 15);
        }
        case ARM9IOMemoryAddress::IME + 2: {
            return readBits(arm9ptr->readIME(), 16, 23);
        }
        case ARM9IOMemoryAddress::IME + 3: {
            return readBits(arm9ptr->readIME(), 24, 31);
        }
        case ARM9IOMemoryAddress::IE: {
            return readBits(arm9ptr->readIE(), 0, 7);
        }
        case ARM9IOMemoryAddress::IE + 1: {
            return readBits(arm9ptr->readIE(), 8, 15);
        }
        case ARM9IOMemoryAddress::IE + 2: {
            return readBits(arm9ptr->readIE(), 16, 23);
        }
        case ARM9IOMemoryAddress::IE + 3: {
            return readBits(arm9ptr->readIE(), 24, 31);
        }
        case ARM9IOMemoryAddress::IF: {
            return readBits(arm9ptr->readIF(), 0, 7);
        }
        case ARM9IOMemoryAddress::IF + 1: {
            return readBits(arm9ptr->readIF(), 8, 15);
        }
        case ARM9IOMemoryAddress::IF + 2: {
            return readBits(arm9ptr->readIF(), 16, 23);
        }
        case ARM9IOMemoryAddress::IF + 3: {
            return readBits(arm9ptr->readIF(), 24, 31);
        }
        case ARM9IOMemoryAddress::WRAMCNT: {
            return arm9ptr->readWRAMCNT();
        }
        case ARM9IOMemoryAddress::POSTFLG: {
            return arm9ptr->postBoot;
        }
        case ARM9IOMemoryAddress::POSTFLG + 1: {
            return 0;
        }
        case ARM9IOMemoryAddress::POSTFLG + 2: {
            return 0;
        }
        case ARM9IOMemoryAddress::POSTFLG + 3: {
            return 0;
        }
        // Math registers (8-bit lanes)
        case ARM9IOMemoryAddress::DIVCNT: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIVCNT + 1: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIVCNT + 2: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIVCNT + 3: {
            return readBits(arm9ptr->divEngine.readDIVCNT(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 1: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 2: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_L(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 3: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_L(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 1: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 2: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_H(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 3: {
            return readBits(arm9ptr->divEngine.readDIV_NUMER_H(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 1: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 2: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_L(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 3: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_L(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 1: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 2: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_H(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 3: {
            return readBits(arm9ptr->divEngine.readDIV_DENOM_H(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L + 1: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L + 2: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_L(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_L + 3: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_L(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_H: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_H + 1: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_H + 2: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_H(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIV_RESULT_H + 3: {
            return readBits(arm9ptr->divEngine.readDIV_RESULT_H(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L + 1: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L + 2: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_L(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_L + 3: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_L(), 24, 31);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_H: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_H + 1: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_H + 2: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_H(), 16, 23);
        }
        case ARM9IOMemoryAddress::DIVREM_RESULT_H + 3: {
            return readBits(arm9ptr->divEngine.readDIV_REM_RESULT_H(), 24, 31);
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 0, 7);
        }
        case ARM9IOMemoryAddress::SQRTCNT + 1: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 8, 15);
        }
        case ARM9IOMemoryAddress::SQRTCNT + 2: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 16, 23);
        }
        case ARM9IOMemoryAddress::SQRTCNT + 3: {
            return readBits(arm9ptr->sqrtEngine.readSQRTCNT(), 24, 31);
        }
        case ARM9IOMemoryAddress::SQRT_RESULT: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_RESULT(), 0, 7);
        }
        case ARM9IOMemoryAddress::SQRT_RESULT + 1: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_RESULT(), 8, 15);
        }
        case ARM9IOMemoryAddress::SQRT_RESULT + 2: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_RESULT(), 16, 23);
        }
        case ARM9IOMemoryAddress::SQRT_RESULT + 3: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_RESULT(), 24, 31);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_L(), 0, 7);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 1: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_L(), 8, 15);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 2: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_L(), 16, 23);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 3: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_L(), 24, 31);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_H(), 0, 7);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 1: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_H(), 8, 15);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 2: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_H(), 16, 23);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 3: {
            return readBits(arm9ptr->sqrtEngine.readSQRT_PARAM_H(), 24, 31);
        }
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
        case ARM9IOMemoryAddress::DMA0SAD: {
            return arm9ptr->writeDMASourceAddress(0, data);
        }
        case ARM9IOMemoryAddress::DMA0DAD: {
            return arm9ptr->writeDMADestAddress(0, data);
        }
        case ARM9IOMemoryAddress::DMA0CNT_L: {
            arm9ptr->writeDMAControl(0, data, true);
            return arm9ptr->writeDMAControl(0, data >> 16, false);
        }
        case ARM9IOMemoryAddress::DMA1SAD: {
            return arm9ptr->writeDMASourceAddress(1, data);
        }
        case ARM9IOMemoryAddress::DMA1DAD: {
            return arm9ptr->writeDMADestAddress(1, data);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L: {
            arm9ptr->writeDMAControl(1, data, true);
            return arm9ptr->writeDMAControl(1, data >> 16, false);
        }
        case ARM9IOMemoryAddress::DMA2SAD: {
            return arm9ptr->writeDMASourceAddress(2, data);
        }
        case ARM9IOMemoryAddress::DMA2DAD: {
            return arm9ptr->writeDMADestAddress(2, data);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L: {
            arm9ptr->writeDMAControl(2, data, true);
            return arm9ptr->writeDMAControl(2, data >> 16, false);
        }
        case ARM9IOMemoryAddress::DMA3SAD: {
            return arm9ptr->writeDMASourceAddress(3, data);
        }
        case ARM9IOMemoryAddress::DMA3DAD: {
            return arm9ptr->writeDMADestAddress(3, data);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L: {
            arm9ptr->writeDMAControl(3, data, true);
            return arm9ptr->writeDMAControl(3, data >> 16, false);
        }
        case ARM9IOMemoryAddress::TM0CNT_L: {
            arm9ptr->timers[0].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF));
            arm9ptr->timers[0].writeCNT_H(static_cast<uint16_t>(data >> 16));
            break;
        }
        case ARM9IOMemoryAddress::TM1CNT_L: {
            arm9ptr->timers[1].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF));
            arm9ptr->timers[1].writeCNT_H(static_cast<uint16_t>(data >> 16));
            break;
        }
        case ARM9IOMemoryAddress::TM2CNT_L: {
            arm9ptr->timers[2].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF));
            arm9ptr->timers[2].writeCNT_H(static_cast<uint16_t>(data >> 16));
            break;
        }
        case ARM9IOMemoryAddress::TM3CNT_L: {
            arm9ptr->timers[3].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF));
            arm9ptr->timers[3].writeCNT_H(static_cast<uint16_t>(data >> 16));
            break;
        }
        case ARM9IOMemoryAddress::IPCSYNC: {
            return arm9ptr->writeIPCSYNC(data);
        }
        case ARM9IOMemoryAddress::IPCFIFOCNT: {
            return arm9ptr->writeIPCFIFOCNT(data);
        }
        case ARM9IOMemoryAddress::IPCFIFOSEND: {
            return arm9ptr->writeIPCFIFOSEND(data);
        }
        case ARM9IOMemoryAddress::DIVCNT: {
            return arm9ptr->divEngine.writeDIVCNT(data);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            return arm9ptr->divEngine.writeDIV_NUMER_L(data);
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H: {
            return arm9ptr->divEngine.writeDIV_NUMER_H(data);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            return arm9ptr->divEngine.writeDIV_DENOM_L(data);
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H: {
            return arm9ptr->divEngine.writeDIV_DENOM_H(data);
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            return arm9ptr->sqrtEngine.writeSQRTCNT(data);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            return arm9ptr->sqrtEngine.writeSQRT_PARAM_L(data);
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H: {
            return arm9ptr->sqrtEngine.writeSQRT_PARAM_H(data);
        }
        case ARM9IOMemoryAddress::IME: {
            return arm9ptr->writeIME(data);
        }
        case ARM9IOMemoryAddress::IE: {
            return arm9ptr->writeIE(data);
        }
        case ARM9IOMemoryAddress::IF: {
            return arm9ptr->writeIF(data);
        }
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
        case ARM9IOMemoryAddress::DMA0CNT_L: {
            return arm9ptr->writeDMAControl(0, data, true);
        }
        case ARM9IOMemoryAddress::DMA0CNT_H: {
            return arm9ptr->writeDMAControl(0, data, false);
        }
        case ARM9IOMemoryAddress::DMA1CNT_L: {
            return arm9ptr->writeDMAControl(1, data, true);
        }
        case ARM9IOMemoryAddress::DMA1CNT_H: {
            return arm9ptr->writeDMAControl(1, data, false);
        }
        case ARM9IOMemoryAddress::DMA2CNT_L: {
            return arm9ptr->writeDMAControl(2, data, true);
        }
        case ARM9IOMemoryAddress::DMA2CNT_H: {
            return arm9ptr->writeDMAControl(2, data, false);
        }
        case ARM9IOMemoryAddress::DMA3CNT_L: {
            return arm9ptr->writeDMAControl(3, data, true);
        }
        case ARM9IOMemoryAddress::DMA3CNT_H: {
            return arm9ptr->writeDMAControl(3, data, false);
        }
        case ARM9IOMemoryAddress::TM0CNT_L: {
            return arm9ptr->timers[0].writeCNT_L(data);
        }
        case ARM9IOMemoryAddress::TM0CNT_H: {
            return arm9ptr->timers[0].writeCNT_H(data);
        }
        case ARM9IOMemoryAddress::TM1CNT_L: {
            return arm9ptr->timers[1].writeCNT_L(data);
        }
        case ARM9IOMemoryAddress::TM1CNT_H: {
            return arm9ptr->timers[1].writeCNT_H(data);
        }
        case ARM9IOMemoryAddress::TM2CNT_L: {
            return arm9ptr->timers[2].writeCNT_L(data);
        }
        case ARM9IOMemoryAddress::TM2CNT_H: {
            return arm9ptr->timers[2].writeCNT_H(data);
        }
        case ARM9IOMemoryAddress::TM3CNT_L: {
            return arm9ptr->timers[3].writeCNT_L(data);
        }
        case ARM9IOMemoryAddress::TM3CNT_H: {
            return arm9ptr->timers[3].writeCNT_H(data);
        }
        case ARM9IOMemoryAddress::IPCSYNC: {
            return arm9ptr->writeIPCSYNC(data);
        }
        case ARM9IOMemoryAddress::IPCFIFOCNT: {
            return arm9ptr->writeIPCFIFOCNT(data);
        }
        case ARM9IOMemoryAddress::IME: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IME + 2: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IE: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IE + 2: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IF: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::IF + 2: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::EXMEMCNT: {
            return arm9ptr->writeEXMEMCNT(data);
        }
        case ARM9IOMemoryAddress::DIVCNT: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIVCNT + 2: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 0, 15);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 16, 31);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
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
        case ARM9IOMemoryAddress::IME: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IME + 1: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IME + 2: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IME + 3: {
            uint32_t val = arm9ptr->readIME();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->writeIME(val);
            break;
        }
        case ARM9IOMemoryAddress::IE: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IE + 1: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IE + 2: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IE + 3: {
            uint32_t val = arm9ptr->readIE();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->writeIE(val);
            break;
        }
        case ARM9IOMemoryAddress::IF: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::IF + 1: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::IF + 2: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::IF + 3: {
            uint32_t val = arm9ptr->readIF();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->writeIF(val);
            break;
        }
        case ARM9IOMemoryAddress::WRAMCNT: {
            arm9ptr->writeWRAMCNT(data);
            break;
        }
        case ARM9IOMemoryAddress::DIVCNT: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIVCNT + 1: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIVCNT + 2: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIVCNT + 3: {
            uint32_t val = arm9ptr->divEngine.readDIVCNT();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->divEngine.writeDIVCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 1: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_L + 3: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_L();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->divEngine.writeDIV_NUMER_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 1: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_NUMER_H + 3: {
            uint32_t val = arm9ptr->divEngine.readDIV_NUMER_H();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->divEngine.writeDIV_NUMER_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 1: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_L + 3: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_L();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->divEngine.writeDIV_DENOM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 1: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 2: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::DIV_DENOM_H + 3: {
            uint32_t val = arm9ptr->divEngine.readDIV_DENOM_H();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->divEngine.writeDIV_DENOM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT + 1: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRTCNT + 3: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRTCNT();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->sqrtEngine.writeSQRTCNT(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 1: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_L + 3: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_L();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_L(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 0, 7);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 1: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 8, 15);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 2: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 16, 23);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
        case ARM9IOMemoryAddress::SQRT_PARAM_H + 3: {
            uint32_t val = arm9ptr->sqrtEngine.readSQRT_PARAM_H();
            writeBits(val, (uint32_t)data, 24, 31);
            arm9ptr->sqrtEngine.writeSQRT_PARAM_H(val);
            break;
        }
        default:
            arm9ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 IO 8-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
