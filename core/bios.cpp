#include "bios.h"

#include "cpu.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"
#include "memoryDefines.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// Base BIOS
// ==================================================================================================
BIOS::BIOS() {
}
// ==================================================================================================
BIOS::~BIOS() {
}
// ==================================================================================================
// Base NDS BIOS
// ==================================================================================================
NDS_BIOS::NDS_BIOS() {
}
// ==================================================================================================
NDS_BIOS::~NDS_BIOS() {
}
// ==================================================================================================
void NDS_BIOS::cleanup() {
    uint32_t instructionSize = cpu->getThumbMode() ? THUMB_MODE_INST_SIZE : ARM_MODE_INST_SIZE;
    cpu->branch(cpu->pc() - instructionSize, false);
}
// ==================================================================================================
cycles NDS_BIOS::unknownSWI(uint32_t vector) {
    uint32_t instructionSize = cpu->getThumbMode() ? THUMB_MODE_INST_SIZE : ARM_MODE_INST_SIZE;
    cpu->DEBUG_pauseExecution();
    LogError("Unsupported SWI argument " << PrintHex(vector) << " at "
                                         << PrintHex(cpu->pc() - instructionSize) << "!");
    return 1;
}
// ==================================================================================================
cycles NDS_BIOS::WaitByLoop() {
    cycles count = *(cpu->activeRegs[0]);
    // Takes ~4 cycles per value of reg0.
    return 4 * count;
}
// ==================================================================================================
cycles NDS_BIOS::IntrWait() {
    cpu->setProcessorState(ProcessorStates::Halted);
    return 1;
}
// ==================================================================================================
cycles NDS_BIOS::CpuSet() {
    uint32_t sourceAddr = cpu->readReg(0);
    uint32_t destAddr = cpu->readReg(1);
    uint32_t control = cpu->readReg(2);

    uint32_t count = readBits(control, 0, 20);
    bool fixAddr = readBit(control, 24);
    uint32_t dataSize = readBit(control, 26) ? 32 : 16;

    if (count == 0) return 0;

    cycles cycleCount = 0;
    busPayload read{};

    // If source addr is fixed, only a single read is performed.
    if (fixAddr) {
        read = cpu->readBus(sourceAddr, dataSize);
        cycleCount += read.numCycles;
    }

    for (uint32_t i = 0; i < count; i++) {
        if (!fixAddr) {
            read = cpu->readBus(sourceAddr, dataSize);
            cycleCount += read.numCycles;
            sourceAddr += dataSize / 8;
        }

        busPayload write = cpu->writeBus(destAddr, read.data, dataSize);
        destAddr += dataSize / 8;
        cycleCount += write.numCycles;
    }

    // Add BIOS instruction execution overhead.
    cycleCount += count;

    return cycleCount;
}
// ==================================================================================================
void NDS_BIOS::onInit() {
    cpu->postBoot = 1;
}
// ==================================================================================================
uint32_t NDS_BIOS::read32(uint32_t address) {
    return 0;
}
// ==================================================================================================
uint16_t NDS_BIOS::read16(uint32_t address) {
    return 0;
}
// ==================================================================================================
uint8_t NDS_BIOS::read8(uint32_t address) {
    return 0;
}
// ==================================================================================================
// NDS ARM9 BIOS
// ==================================================================================================
NDS_ARM9_BIOS::NDS_ARM9_BIOS() {
}
// ==================================================================================================
NDS_ARM9_BIOS::~NDS_ARM9_BIOS() {
}
// ==================================================================================================
cycles NDS_ARM9_BIOS::handleSWI(uint32_t vector) {
    cycles returnVal = 0;
    switch (vector) {
        case 0x3:
            returnVal = WaitByLoop();
            break;
        case 0x4:
            returnVal = IntrWait();
            break;
        case 0xB:
            returnVal = CpuSet();
            break;
        default:
            return unknownSWI(vector);
    }
    cleanup();
    return returnVal;
}
// ==================================================================================================
// NDS ARM7 BIOS
// ==================================================================================================
NDS_ARM7_BIOS::NDS_ARM7_BIOS() {
}
// ==================================================================================================
NDS_ARM7_BIOS::~NDS_ARM7_BIOS() {
}
// ==================================================================================================
cycles NDS_ARM7_BIOS::handleSWI(uint32_t vector) {
    cycles returnVal = 0;
    switch (vector) {
        case 0x3:
            returnVal = WaitByLoop();
            break;
        case 0x4:
            returnVal = IntrWait();
            break;
        case 0xB:
            returnVal = CpuSet();
            break;
        default:
            return unknownSWI(vector);
    }
    cleanup();
    return returnVal;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
