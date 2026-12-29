#include "controller.h"
#include "cpu.h"
#include "gpu.h"
#include "interconnect.h"

// Control print statements.
#define LOG_LEVEL 2
#include "logger.h"

namespace RedPandaDS {
namespace Core {

namespace ARM7IOMemoryAddress {
enum ARM7IOMemoryAddress : uint32_t {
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
    KEYINPUT = 0x4000130,
    KEYCNT = 0x4000132,
    RCNT = 0x4000134,
    EXTKEYIN = 0x4000136,
    RTC = 0x4000138,
    SPICNT = 0x40001C0,
    SPIDATA = 0x40001C2,
    IPCSYNC = 0x4000180,
    IPCFIFOCNT = 0x4000184,
    IPCFIFOSEND = 0x4000188,
    WIFIWAITCNT = 0x4000206,
    IME = 0x04000208,
    IE = 0x04000210,
    IF = 0x04000214,
    POSTFLG = 0x04000300,
    POWCNT2 = 0x04000304,
    SOUNDCNT = 0x04000500,
    SOUNDBIAS = 0x04000504,
    IPCFIFORECV = 0x4100000,
};
}

// ==================================================================================================
bool Interconnect::isIOAddressValidARM7(uint32_t addr) {
    // Word align mem accesses.
    addr &= ~0x3;
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return true;
    switch (addr) {
        case ARM7IOMemoryAddress::DISPSTAT:
        case ARM7IOMemoryAddress::VCOUNT:
        case ARM7IOMemoryAddress::DMA0SAD:
        case ARM7IOMemoryAddress::DMA0DAD:
        case ARM7IOMemoryAddress::DMA0CNT_L:
        case ARM7IOMemoryAddress::DMA0CNT_H:
        case ARM7IOMemoryAddress::DMA1SAD:
        case ARM7IOMemoryAddress::DMA1DAD:
        case ARM7IOMemoryAddress::DMA1CNT_L:
        case ARM7IOMemoryAddress::DMA1CNT_H:
        case ARM7IOMemoryAddress::DMA2SAD:
        case ARM7IOMemoryAddress::DMA2DAD:
        case ARM7IOMemoryAddress::DMA2CNT_L:
        case ARM7IOMemoryAddress::DMA2CNT_H:
        case ARM7IOMemoryAddress::DMA3SAD:
        case ARM7IOMemoryAddress::DMA3DAD:
        case ARM7IOMemoryAddress::DMA3CNT_L:
        case ARM7IOMemoryAddress::DMA3CNT_H:
        case ARM7IOMemoryAddress::TM0CNT_L:
        case ARM7IOMemoryAddress::TM0CNT_H:
        case ARM7IOMemoryAddress::TM1CNT_L:
        case ARM7IOMemoryAddress::TM1CNT_H:
        case ARM7IOMemoryAddress::TM2CNT_L:
        case ARM7IOMemoryAddress::TM2CNT_H:
        case ARM7IOMemoryAddress::TM3CNT_L:
        case ARM7IOMemoryAddress::TM3CNT_H:
        case ARM7IOMemoryAddress::KEYINPUT:
        case ARM7IOMemoryAddress::KEYCNT:
        case ARM7IOMemoryAddress::RCNT:
        case ARM7IOMemoryAddress::EXTKEYIN:
        case ARM7IOMemoryAddress::RTC:
        case ARM7IOMemoryAddress::SPICNT:
        case ARM7IOMemoryAddress::SPIDATA:
        case ARM7IOMemoryAddress::IPCSYNC:
        case ARM7IOMemoryAddress::IPCFIFOCNT:
        case ARM7IOMemoryAddress::IPCFIFOSEND:
        case ARM7IOMemoryAddress::WIFIWAITCNT:
        case ARM7IOMemoryAddress::IME:
        case ARM7IOMemoryAddress::IE:
        case ARM7IOMemoryAddress::IF:
        case ARM7IOMemoryAddress::POSTFLG:
        case ARM7IOMemoryAddress::POWCNT2:
        case ARM7IOMemoryAddress::SOUNDCNT:
        case ARM7IOMemoryAddress::SOUNDBIAS:
        case ARM7IOMemoryAddress::IPCFIFORECV:
            return true;
        default:
            return false;
    }
    return false;
}
// ==================================================================================================
uint32_t Interconnect::read32IOARM7(uint32_t addr) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // Word align mem accesses.
    addr &= ~0x3;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.read32(addr);
    switch (addr) {
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0SAD, arm7ptr->readDMASourceAddress(0))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0DAD, arm7ptr->readDMADestAddress(0))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0CNT_L,
                   (static_cast<uint32_t>(arm7ptr->readDMAControl(0, false)) << 16) |
                       arm7ptr->readDMAControl(0, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1SAD, arm7ptr->readDMASourceAddress(1))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1DAD, arm7ptr->readDMADestAddress(1))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1CNT_L,
                   (static_cast<uint32_t>(arm7ptr->readDMAControl(1, false)) << 16) |
                       arm7ptr->readDMAControl(1, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2SAD, arm7ptr->readDMASourceAddress(2))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2DAD, arm7ptr->readDMADestAddress(2))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2CNT_L,
                   (static_cast<uint32_t>(arm7ptr->readDMAControl(2, false)) << 16) |
                       arm7ptr->readDMAControl(2, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3SAD, arm7ptr->readDMASourceAddress(3))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3DAD, arm7ptr->readDMADestAddress(3))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3CNT_L,
                   (static_cast<uint32_t>(arm7ptr->readDMAControl(3, false)) << 16) |
                       arm7ptr->readDMAControl(3, true))
        IOMAP_CASE(ARM7IOMemoryAddress::TM0CNT_L,
                   (static_cast<uint32_t>(arm7ptr->timers[0].readCNT_H()) << 16) |
                       arm7ptr->timers[0].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM1CNT_L,
                   (static_cast<uint32_t>(arm7ptr->timers[1].readCNT_H()) << 16) |
                       arm7ptr->timers[1].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM2CNT_L,
                   (static_cast<uint32_t>(arm7ptr->timers[2].readCNT_H()) << 16) |
                       arm7ptr->timers[2].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM3CNT_L,
                   (static_cast<uint32_t>(arm7ptr->timers[3].readCNT_H()) << 16) |
                       arm7ptr->timers[3].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::IPCSYNC, arm7ptr->readIPCSYNC())
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFOCNT, arm7ptr->readIPCFIFOCNT())
        IOMAP_CASE(ARM7IOMemoryAddress::IME, arm7ptr->readIME())
        IOMAP_CASE(ARM7IOMemoryAddress::IE, arm7ptr->readIE())
        IOMAP_CASE(ARM7IOMemoryAddress::IF, arm7ptr->readIF())
        IOMAP_CASE(ARM7IOMemoryAddress::POSTFLG, arm7ptr->postBoot)
        IOMAP_CASE(ARM7IOMemoryAddress::POWCNT2, arm7ptr->readPOWCNT2())
        IOMAP_CASE(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.readSOUNDCNT())
        IOMAP_CASE(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.readSOUNDBIAS())
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFORECV, arm7ptr->readIPCFIFORECV())
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 32-bit read at " << hexString(addr));
            return INVALID_MEM_32BIT;
    }
    return INVALID_MEM_32BIT;
}
// ==================================================================================================
uint16_t Interconnect::read16IOARM7(uint32_t addr) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // Half word align mem accesses.
    addr &= ~0x1;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.reade16(addr);
    switch (addr) {
        IOMAP_CASE(ARM7IOMemoryAddress::VCOUNT, gpu->readVCOUNT())
        IOMAP_CASE(ARM7IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA0SAD, arm7ptr->readDMASourceAddress(0))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA0DAD, arm7ptr->readDMADestAddress(0))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0CNT_L, arm7ptr->readDMAControl(0, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0CNT_H, arm7ptr->readDMAControl(0, false))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA1SAD, arm7ptr->readDMASourceAddress(1))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA1DAD, arm7ptr->readDMADestAddress(1))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1CNT_L, arm7ptr->readDMAControl(1, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1CNT_H, arm7ptr->readDMAControl(1, false))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA2SAD, arm7ptr->readDMASourceAddress(2))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA2DAD, arm7ptr->readDMADestAddress(2))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2CNT_L, arm7ptr->readDMAControl(2, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2CNT_H, arm7ptr->readDMAControl(2, false))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA3SAD, arm7ptr->readDMASourceAddress(3))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::DMA3DAD, arm7ptr->readDMADestAddress(3))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3CNT_L, arm7ptr->readDMAControl(3, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3CNT_H, arm7ptr->readDMAControl(3, false))
        IOMAP_CASE(ARM7IOMemoryAddress::TM0CNT_L, arm7ptr->timers[0].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM0CNT_H, arm7ptr->timers[0].readCNT_H())
        IOMAP_CASE(ARM7IOMemoryAddress::TM1CNT_L, arm7ptr->timers[1].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM1CNT_H, arm7ptr->timers[1].readCNT_H())
        IOMAP_CASE(ARM7IOMemoryAddress::TM2CNT_L, arm7ptr->timers[2].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM2CNT_H, arm7ptr->timers[2].readCNT_H())
        IOMAP_CASE(ARM7IOMemoryAddress::TM3CNT_L, arm7ptr->timers[3].readCNT_L())
        IOMAP_CASE(ARM7IOMemoryAddress::TM3CNT_H, arm7ptr->timers[3].readCNT_H())
        IOMAP_CASE(ARM7IOMemoryAddress::KEYINPUT, controller->readKEYINPUT())
        IOMAP_CASE(ARM7IOMemoryAddress::KEYCNT, controller->readKEYCNT())
        IOMAP_CASE(ARM7IOMemoryAddress::RCNT, arm7ptr->readRCNT())
        IOMAP_CASE(ARM7IOMemoryAddress::EXTKEYIN, controller->readEXTKEYIN())
        IOMAP_CASE(ARM7IOMemoryAddress::RTC, arm7ptr->readRTC())
        IOMAP_CASE(ARM7IOMemoryAddress::SPICNT, arm7ptr->readSPICNT())
        IOMAP_CASE(ARM7IOMemoryAddress::SPIDATA, arm7ptr->readSPIDATA())
        IOMAP_CASE(ARM7IOMemoryAddress::IPCSYNC, arm7ptr->readIPCSYNC())
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFOCNT, arm7ptr->readIPCFIFOCNT())
        IOMAP_CASE(ARM7IOMemoryAddress::WIFIWAITCNT, arm7ptr->wifi.readWIFIWAITCNT())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::IME, arm7ptr->readIME())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::IE, arm7ptr->readIE())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::IF, arm7ptr->readIF())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::POSTFLG,
                                static_cast<uint32_t>(arm7ptr->postBoot))
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::POWCNT2, arm7ptr->readPOWCNT2())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.readSOUNDCNT())
        IOMAP_CASE_READ16_32BIT(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.readSOUNDBIAS())
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 16-bit read at " << hexString(addr));
            return INVALID_MEM_16BIT;
    }
    return INVALID_MEM_16BIT;
}
// ==================================================================================================
uint8_t Interconnect::read8IOARM7(uint32_t addr) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.read8(addr);
    switch (addr) {
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::VCOUNT, gpu->readVCOUNT())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA0SAD, arm7ptr->readDMASourceAddress(0))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA0DAD, arm7ptr->readDMADestAddress(0))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA0CNT_L, arm7ptr->readDMAControl(0, true))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA0CNT_H, arm7ptr->readDMAControl(0, false))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA1SAD, arm7ptr->readDMASourceAddress(1))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA1DAD, arm7ptr->readDMADestAddress(1))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA1CNT_L, arm7ptr->readDMAControl(1, true))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA1CNT_H, arm7ptr->readDMAControl(1, false))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA2SAD, arm7ptr->readDMASourceAddress(2))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA2DAD, arm7ptr->readDMADestAddress(2))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA2CNT_L, arm7ptr->readDMAControl(2, true))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA2CNT_H, arm7ptr->readDMAControl(2, false))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA3SAD, arm7ptr->readDMASourceAddress(3))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::DMA3DAD, arm7ptr->readDMADestAddress(3))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA3CNT_L, arm7ptr->readDMAControl(3, true))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::DMA3CNT_H, arm7ptr->readDMAControl(3, false))
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM0CNT_L, arm7ptr->timers[0].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM0CNT_H, arm7ptr->timers[0].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM1CNT_L, arm7ptr->timers[1].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM1CNT_H, arm7ptr->timers[1].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM2CNT_L, arm7ptr->timers[2].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM2CNT_H, arm7ptr->timers[2].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM3CNT_L, arm7ptr->timers[3].readCNT_L())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::TM3CNT_H, arm7ptr->timers[3].readCNT_H())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::KEYINPUT, controller->readKEYINPUT())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::KEYCNT, controller->readKEYCNT())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::RCNT, arm7ptr->readRCNT())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::EXTKEYIN, controller->readEXTKEYIN())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::SPICNT, arm7ptr->readSPICNT())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::SPIDATA, arm7ptr->readSPIDATA())
        IOMAP_CASE_READ8_16BIT(ARM7IOMemoryAddress::WIFIWAITCNT, arm7ptr->wifi.readWIFIWAITCNT())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::IME, arm7ptr->readIME())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::IE, arm7ptr->readIE())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::IF, arm7ptr->readIF())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::POSTFLG,
                               static_cast<uint32_t>(arm7ptr->postBoot))
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::POWCNT2, arm7ptr->readPOWCNT2())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.readSOUNDCNT())
        IOMAP_CASE_READ8_32BIT(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.readSOUNDBIAS())
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 8-bit read at " << hexString(addr));
            return INVALID_MEM_8BIT;
    }
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void Interconnect::write32IOARM7(uint32_t addr, uint32_t data) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // Word align mem accesses.
    addr &= ~0x3;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.write32(addr, data);
    switch (addr) {
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0SAD, arm7ptr->writeDMASourceAddress(0, data))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0DAD, arm7ptr->writeDMADestAddress(0, data))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::DMA0CNT_L,
                              arm7ptr->writeDMAControl(0, data, true),
                              arm7ptr->writeDMAControl(0, data >> 16, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1SAD, arm7ptr->writeDMASourceAddress(1, data))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1DAD, arm7ptr->writeDMADestAddress(1, data))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::DMA1CNT_L,
                              arm7ptr->writeDMAControl(1, data, true),
                              arm7ptr->writeDMAControl(1, data >> 16, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2SAD, arm7ptr->writeDMASourceAddress(2, data))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2DAD, arm7ptr->writeDMADestAddress(2, data))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::DMA2CNT_L,
                              arm7ptr->writeDMAControl(2, data, true),
                              arm7ptr->writeDMAControl(2, data >> 16, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3SAD, arm7ptr->writeDMASourceAddress(3, data))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3DAD, arm7ptr->writeDMADestAddress(3, data))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::DMA3CNT_L,
                              arm7ptr->writeDMAControl(3, data, true),
                              arm7ptr->writeDMAControl(3, data >> 16, false))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::TM0CNT_L,
                              arm7ptr->timers[0].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm7ptr->timers[0].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::TM1CNT_L,
                              arm7ptr->timers[1].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm7ptr->timers[1].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::TM2CNT_L,
                              arm7ptr->timers[2].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm7ptr->timers[2].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE_WRITE_PAIR(ARM7IOMemoryAddress::TM3CNT_L,
                              arm7ptr->timers[3].writeCNT_L(static_cast<uint16_t>(data & 0xFFFF)),
                              arm7ptr->timers[3].writeCNT_H(static_cast<uint16_t>(data >> 16)))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCSYNC, arm7ptr->writeIPCSYNC(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFOCNT, arm7ptr->writeIPCFIFOCNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFOSEND, arm7ptr->writeIPCFIFOSEND(data))
        IOMAP_CASE(ARM7IOMemoryAddress::POWCNT2, arm7ptr->writePOWCNT2(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IME, arm7ptr->writeIME(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IE, arm7ptr->writeIE(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IF, arm7ptr->writeIF(data))
        IOMAP_CASE(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.writeSOUNDCNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.writeSOUNDBIAS(data))
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 32-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write16IOARM7(uint32_t addr, uint16_t data) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // Half word align mem accesses.
    addr &= ~0x1;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.write16(addr, data);
    switch (addr) {
        IOMAP_CASE(ARM7IOMemoryAddress::DISPSTAT, gpu->writeDISPSTAT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0CNT_L, arm7ptr->writeDMAControl(0, data, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA0CNT_H, arm7ptr->writeDMAControl(0, data, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1CNT_L, arm7ptr->writeDMAControl(1, data, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA1CNT_H, arm7ptr->writeDMAControl(1, data, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2CNT_L, arm7ptr->writeDMAControl(2, data, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA2CNT_H, arm7ptr->writeDMAControl(2, data, false))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3CNT_L, arm7ptr->writeDMAControl(3, data, true))
        IOMAP_CASE(ARM7IOMemoryAddress::DMA3CNT_H, arm7ptr->writeDMAControl(3, data, false))
        IOMAP_CASE(ARM7IOMemoryAddress::TM0CNT_L, arm7ptr->timers[0].writeCNT_L(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM0CNT_H, arm7ptr->timers[0].writeCNT_H(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM1CNT_L, arm7ptr->timers[1].writeCNT_L(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM1CNT_H, arm7ptr->timers[1].writeCNT_H(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM2CNT_L, arm7ptr->timers[2].writeCNT_L(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM2CNT_H, arm7ptr->timers[2].writeCNT_H(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM3CNT_L, arm7ptr->timers[3].writeCNT_L(data))
        IOMAP_CASE(ARM7IOMemoryAddress::TM3CNT_H, arm7ptr->timers[3].writeCNT_H(data))
        IOMAP_CASE(ARM7IOMemoryAddress::KEYCNT, controller->writeKEYCNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::RCNT, arm7ptr->writeRCNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::RTC, arm7ptr->writeRTC(data))
        IOMAP_CASE(ARM7IOMemoryAddress::SPICNT, arm7ptr->writeSPICNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::SPIDATA, arm7ptr->writeSPIDATA(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCSYNC, arm7ptr->writeIPCSYNC(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCFIFOCNT, arm7ptr->writeIPCFIFOCNT(data))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::POWCNT2, arm7ptr->readPOWCNT2(),
                               arm7ptr->writePOWCNT2(data))
        IOMAP_CASE(ARM7IOMemoryAddress::WIFIWAITCNT, arm7ptr->wifi.writeWIFIWAITCNT(data))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::IME, arm7ptr->readIME(), arm7ptr->writeIME(val))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::IE, arm7ptr->readIE(), arm7ptr->writeIE(val))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::IF, 0u, arm7ptr->writeIF(val))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.readSOUNDCNT(),
                               arm7ptr->sound.writeSOUNDCNT(val))
        IOMAP_CASE_WRITE16_RMW(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.readSOUNDBIAS(),
                               arm7ptr->sound.writeSOUNDBIAS(val))
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 16-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write8IOARM7(uint32_t addr, uint8_t data) {
    ARM7TDMI* arm7ptr = (ARM7TDMI*)arm7;
    // IO memory map.
    if (arm7ptr->wifi.isValidWaitStateAddress(addr)) return arm7ptr->wifi.write8(addr, data);
    switch (addr) {
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA0SAD, arm7ptr->readDMASourceAddress(0),
                              arm7ptr->writeDMASourceAddress(0, val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA0DAD, arm7ptr->readDMADestAddress(0),
                              arm7ptr->writeDMADestAddress(0, val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DISPSTAT, gpu->readDISPSTAT(),
                                    gpu->writeDISPSTAT(val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::RCNT, arm7ptr->readRCNT(),
                                    arm7ptr->writeRCNT(val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA0CNT_L,
                                    arm7ptr->readDMAControl(0, true),
                                    arm7ptr->writeDMAControl(0, val, true))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA0CNT_H,
                                    arm7ptr->readDMAControl(0, false),
                                    arm7ptr->writeDMAControl(0, val, false))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA1SAD, arm7ptr->readDMASourceAddress(1),
                              arm7ptr->writeDMASourceAddress(1, val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA1DAD, arm7ptr->readDMADestAddress(1),
                              arm7ptr->writeDMADestAddress(1, val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA1CNT_L,
                                    arm7ptr->readDMAControl(1, true),
                                    arm7ptr->writeDMAControl(1, val, true))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA1CNT_H,
                                    arm7ptr->readDMAControl(1, false),
                                    arm7ptr->writeDMAControl(1, val, false))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA2SAD, arm7ptr->readDMASourceAddress(2),
                              arm7ptr->writeDMASourceAddress(2, val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA2DAD, arm7ptr->readDMADestAddress(2),
                              arm7ptr->writeDMADestAddress(2, val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA2CNT_L,
                                    arm7ptr->readDMAControl(2, true),
                                    arm7ptr->writeDMAControl(2, val, true))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::DMA2CNT_H,
                                    arm7ptr->readDMAControl(2, false),
                                    arm7ptr->writeDMAControl(2, val, false))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA3SAD, arm7ptr->readDMASourceAddress(3),
                              arm7ptr->writeDMASourceAddress(3, val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::DMA3DAD, arm7ptr->readDMADestAddress(3),
                              arm7ptr->writeDMADestAddress(3, val))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::KEYCNT, controller->readKEYCNT(),
                                    controller->writeKEYCNT(data))
        IOMAP_CASE(ARM7IOMemoryAddress::IPCSYNC, arm7ptr->writeIPCSYNC(data))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::POWCNT2, arm7ptr->readPOWCNT2(),
                              arm7ptr->writePOWCNT2(data))
        IOMAP_CASE_WRITE8_RMW_16BIT(ARM7IOMemoryAddress::WIFIWAITCNT,
                                    arm7ptr->wifi.readWIFIWAITCNT(),
                                    arm7ptr->wifi.writeWIFIWAITCNT(data))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::IME, arm7ptr->readIME(), arm7ptr->writeIME(val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::IE, arm7ptr->readIE(), arm7ptr->writeIE(val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::IF, 0u, arm7ptr->writeIF(val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::SOUNDCNT, arm7ptr->sound.readSOUNDCNT(),
                              arm7ptr->sound.writeSOUNDCNT(val))
        IOMAP_CASE_WRITE8_RMW(ARM7IOMemoryAddress::SOUNDBIAS, arm7ptr->sound.readSOUNDBIAS(),
                              arm7ptr->sound.writeSOUNDBIAS(val))
        default:
            arm7ptr->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 IO 8-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
