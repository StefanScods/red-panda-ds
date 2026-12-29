#include "bios.h"

#include "cpu.h"
#include "memoryDefines.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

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
cycles NDS_BIOS::Halt() {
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
cycles NDS_BIOS::GetCRC16() {
    uint16_t crc = static_cast<uint16_t>(cpu->readReg(0));
    uint32_t addr = cpu->readReg(1) & ~1u;
    uint32_t length = cpu->readReg(2) & ~1u;
    static constexpr uint16_t VALS[8] = {0xC0C1, 0xC181, 0xC301, 0xC601,
                                         0xCC01, 0xD801, 0xF001, 0xA001};

    cycles cycleCount = 20;
    busPayload read{};
    for (uint32_t i = 0; i < length; i++) {
        read = cpu->readBus(addr, 8);
        crc ^= read.data;
        for (int j = 0; j < 8; ++j) {
            bool carry = crc & 1;
            crc >>= 1;
            if (carry) crc ^= static_cast<uint32_t>(VALS[j]) << (7 - j);
        }

        cycleCount += read.numCycles + 40;
    }

    cpu->writeReg(0, crc);
    return cycleCount;
}
// ==================================================================================================
void NDS_BIOS::onInit() {
    cpu->postBoot = 1;
}
// ==================================================================================================
constexpr uint8_t IRQ_SAVE_REGISTERS[] = {0, 1, 2, 3, 12, 14};
cycles NDS_BIOS::enterIRQHandler() {
    cycles totalCycles = 0;

    // Save registers onto IRQ stack.
    uint32_t& sp = *(cpu->activeRegs[SP_REGISTER_NUM]);
    for (int i = std::size(IRQ_SAVE_REGISTERS) - 1; i >= 0; --i) {
        sp -= 4;
        uint8_t reg = IRQ_SAVE_REGISTERS[i];
        totalCycles += cpu->writeBus(sp, cpu->readReg(reg), 32).numCycles;
    }
    // Follow the user IRQ handler pointer address.
    busPayload handlerAddressPayload = cpu->getIRQHandlerAddress();
    totalCycles += handlerAddressPayload.numCycles;

    // Branch to the user IRQ handler.
    cpu->writeReg(LR_REGISTER_NUM, getAddrForReturnToIRQHandler());
    cpu->branch(handlerAddressPayload.data, cpu->isARM9());

    return totalCycles;
}
// ==================================================================================================
cycles NDS_BIOS::exitIRQHandler() {
    cycles totalCycles = 0;

    // Restore registers from the IRQ stack.
    uint32_t& sp = *(cpu->activeRegs[SP_REGISTER_NUM]);
    for (uint8_t reg : IRQ_SAVE_REGISTERS) {
        busPayload read = cpu->readBus(sp, 32);
        totalCycles += read.numCycles;
        *(cpu->activeRegs[reg]) = read.data;
        sp += 4;
    }

    // Return from interrupt.
    uint32_t returnAddress = *(cpu->activeRegs[LR_REGISTER_NUM]) - 4;
    uint32_t savedCPSR = *(cpu->spsr);

    cpu->setCPSR(savedCPSR);
    cpu->branch(returnAddress, false);

    return totalCycles;
}
// ==================================================================================================
uint32_t NDS_BIOS::getAddrForReturnToIRQHandler() {
    return BIOS_IRQ_RETURN_ADDRESS;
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
        case 0x6:
            returnVal = Halt();
            break;
        case 0xB:
            returnVal = CpuSet();
            break;
        case 0xE:
            returnVal = GetCRC16();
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
        case 0x6:
            returnVal = Halt();
            break;
        case 0xB:
            returnVal = CpuSet();
            break;
        case 0xE:
            returnVal = GetCRC16();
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
