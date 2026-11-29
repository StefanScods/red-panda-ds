#include "cpu.h"
#include "interconnect.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// =================================================================================================
void InstructionMemoryAccessPattern::addAccess(uint32_t addr, uint32_t size, bool write) {
    if (count >= 2) return;
    accesses[count++] = {.addr = addr, .size = size, .write = write};
}
// =================================================================================================
MemoryAccessCheck::MemoryAccessCheck ARM::getActiveMemoryCheckFlags() const {
    MemoryAccessCheck::MemoryAccessCheck result = MemoryAccessCheck::MEMORY_CHECK_NONE;
    if (getActiveDMAChannel() >= 0) result |= MemoryAccessCheck::MEMORY_CHECK_DMA;
    return result;
}
// ==================================================================================================
uint32_t ARM::extractAddressFromInstruction(uint32_t instruction) const {
    const uint32_t base = readReg(readBits(instruction, 16, 19));
    uint32_t offset = 0;

    if (readBit(instruction, 25)) {
        // Shift type.
        uint8_t type = readBits(instruction, 5, 6);
        // Offset Register.
        uint8_t Rm = readBits(instruction, 0, 3);
        assert(Rm != 15);
        // Shift amount.
        uint8_t shiftAmount = readBits(instruction, 7, 11);
        // Calculate the offset via a shift operation.
        decodeShiftResult shiftOp = ARMDecodeImmShift(type, shiftAmount);
        offset = ARMShift(*activeRegs[Rm], shiftOp, readBit(cpsr, C_FLAG)).data_u32;

    } else {
        offset = readBits(instruction, 0, 11);
    }

    const bool add = readBit(instruction, 23);
    const bool pre = readBit(instruction, 24);

    if (!pre) return base;

    return add ? base + offset : base - offset;
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_THUMB_SingleData(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    const uint32_t opcode = readBits(instruction, 12, 15);

    switch (opcode) {
        // Register-offset transfers: 0101
        case 0b0101: {
            const uint32_t base = readReg(readBits(instruction, 3, 5));
            const uint32_t offset = readReg(readBits(instruction, 6, 8));

            const bool load = readBit(instruction, 11);
            const bool sign = readBit(instruction, 10) && readBit(instruction, 9);
            const bool halfword = readBit(instruction, 9);

            const bool write = !load && !sign;
            const uint32_t size = halfword ? 2 : (readBit(instruction, 10) ? 1 : 4);

            pattern.addAccess(base + offset, size, write);
            return;
        }

        // Immediate-offset word/byte transfers: 011
        case 0b0110:
        case 0b0111: {
            const uint32_t base = readReg(readBits(instruction, 3, 5));
            const bool byte = readBit(instruction, 12);
            const bool load = readBit(instruction, 11);

            const uint32_t offset = readBits(instruction, 6, 10);
            const uint32_t size = byte ? 1 : 4;

            pattern.addAccess(base + offset * size, size, !load);
            return;
        }

        // Immediate-offset halfword transfers: 1000
        case 0b1000: {
            const uint32_t base = readReg(readBits(instruction, 3, 5));
            const uint32_t offset = readBits(instruction, 6, 10) * 2;
            const bool load = readBit(instruction, 11);

            pattern.addAccess(base + offset, 2, !load);
            return;
        }

        // SP-relative transfers: 1001
        case 0b1001: {
            const uint32_t sp = readReg(SP_REGISTER_NUM);
            const uint32_t offset = readBits(instruction, 0, 7) * 4;
            const bool load = readBit(instruction, 11);

            pattern.addAccess(sp + offset, 4, !load);
            return;
        }
        default:
            break;
    }
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_THUMB_PushPop(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    // PUSH / POP: 1011 0 10
    if ((instruction & 0xF600) != 0xB400) return;

    const uint32_t registerList = readBits(instruction, 0, 7);
    const bool extraRegister = readBit(instruction, 8);
    const uint32_t registerCount = std::popcount(registerList) + extraRegister;

    if (registerCount == 0) return;

    const bool pop = readBit(instruction, 11);
    const uint32_t sp = readReg(SP_REGISTER_NUM);

    pattern.addAccess(pop ? sp : sp - registerCount * 4, registerCount * 4, !pop);
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_THUMB_BlockData(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    // STMIA / LDMIA: 1100
    const uint32_t registerList = readBits(instruction, 0, 7);
    const uint32_t registerCount = std::popcount(registerList);

    if (registerCount == 0) return;

    const uint32_t base = readReg(readBits(instruction, 8, 10));
    const bool load = readBit(instruction, 11);

    pattern.addAccess(base, registerCount * 4, !load);
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_THUMB(uint32_t instruction,
                                                   InstructionMemoryAccessPattern& pattern) const {
    // LDR Rd, [PC, #imm]
    if ((instruction & 0xF800) == 0x4800) {
        const uint32_t address = (readReg(PC_REGISTER_NUM) & ~3u) + readBits(instruction, 0, 7) * 4;
        pattern.addAccess(address, 4, false);
        return;
    }

    const uint32_t opcode = readBits(instruction, 12, 15);
    switch (opcode) {
        case 0b0100:
        case 0b0101:
        case 0b0110:
        case 0b0111:
        case 0b1000:
        case 0b1001:
            getMemoryAccessPatternOfInstuction_THUMB_SingleData(instruction, pattern);
            break;
        case 0b1011:
            getMemoryAccessPatternOfInstuction_THUMB_PushPop(instruction, pattern);
            break;
        case 0b1100:
            getMemoryAccessPatternOfInstuction_THUMB_BlockData(instruction, pattern);
            break;
        default:
            break;
    }
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_ARM_HalfWord(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    // Halfword and signed data transfers.
    const bool load = readBit(instruction, 20);
    const bool pre = readBit(instruction, 24);
    const bool add = readBit(instruction, 23);

    const uint32_t base = readReg(readBits(instruction, 16, 19));

    uint32_t offset = 0;

    if (readBit(instruction, 22)) {
        // Immediate offset: imm4H:imm4L.
        offset = (readBits(instruction, 8, 11) << 4) | readBits(instruction, 0, 3);
    } else {
        // Register offset.
        offset = readReg(readBits(instruction, 0, 3));
    }

    const uint32_t address = !pre ? base : (add ? base + offset : base - offset);

    const bool halfword = readBit(instruction, 5);
    const uint32_t size = halfword ? 2 : 1;

    // STRH is the only store in this instruction group.
    pattern.addAccess(address, size, !load);
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_ARM_SingleData(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    const uint32_t address = extractAddressFromInstruction(instruction);
    const uint32_t size = readBit(instruction, 22) ? 1 : 4;
    const bool load = readBit(instruction, 20);

    pattern.addAccess(address, size, !load);
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_ARM_BlockData(
    uint32_t instruction, InstructionMemoryAccessPattern& pattern) const {
    const uint32_t base = readReg(readBits(instruction, 16, 19));
    const uint32_t registerList = readBits(instruction, 0, 15);
    const uint32_t registerCount = std::popcount(registerList);

    if (registerCount == 0) return;

    const bool pre = readBit(instruction, 24);
    const bool add = readBit(instruction, 23);
    const bool load = readBit(instruction, 20);

    uint32_t address = base;

    if (add) {
        // Increment after: IA, increment before: IB.
        if (pre) address += 4;
    } else {
        // Decrement after: DA, decrement before: DB.
        address -= registerCount * 4;
        if (pre) address += 4;
    }

    pattern.addAccess(address, registerCount * 4, !load);
}
// ==================================================================================================
void ARM::getMemoryAccessPatternOfInstuction_ARM(uint32_t instruction,
                                                 InstructionMemoryAccessPattern& pattern) const {
    const uint8_t condition = readBits(instruction, 28, 31);
    if (!checkIfConditionPassed(ConditionMnemonics::ConditionMnemonics(condition))) return;

    const uint8_t opcode = readBits(instruction, 25, 27);
    switch (opcode) {
        // Halfword and signed data transfers.
        case 0b000:
        case 0b001:
            if (readBit(instruction, 7) && readBit(instruction, 4)) {
                getMemoryAccessPatternOfInstuction_ARM_HalfWord(instruction, pattern);
            }
            break;

        // Single data transfer.
        case 0b010:
        case 0b011:
            getMemoryAccessPatternOfInstuction_ARM_SingleData(instruction, pattern);
            break;

        // Block data transfer.
        case 0b100:
            getMemoryAccessPatternOfInstuction_ARM_BlockData(instruction, pattern);
            break;

        default:
            break;
    }
}
// ==================================================================================================
InstructionMemoryAccessPattern ARM::getMemoryAccessPatternOfNextInstuction() const {
    InstructionMemoryAccessPattern result;
    result.count = 0;

    const uint32_t instruction = instuctionPipeLine[0].inst;
    if (instruction == NO_INSTRUCT) return result;

    getThumbMode() ? getMemoryAccessPatternOfInstuction_THUMB(instruction, result)
                   : getMemoryAccessPatternOfInstuction_ARM(instruction, result);

    return result;
}
// ==================================================================================================
bool ARM::shouldStallBeforeMemoryAccess_DMA(MemoryAccessCheck::MemoryAccessCheck check,
                                            const MemoryAccessPacket& access) const {
    int activeDMAChannel = getActiveDMAChannel();
    if (activeDMAChannel < 0) return false;
    const DMAChannelConfig& channel = dmaController.channels[activeDMAChannel];

    uint8_t accessMemRegion = (access.addr) >> 24;
    uint8_t sourceMemRegion = (channel.currentSource) >> 24;
    if (sourceMemRegion == accessMemRegion) return true;
    uint8_t destMemRegion = (channel.currentDest) >> 24;
    if (destMemRegion == accessMemRegion) return true;

    return false;
}
// ==================================================================================================
bool ARM::shouldStallBeforeMemoryAccess(MemoryAccessCheck::MemoryAccessCheck check,
                                        const MemoryAccessPacket& access) const {
    if (check == MemoryAccessCheck::MEMORY_CHECK_NONE) return false;
    if ((check & MemoryAccessCheck::MEMORY_CHECK_DMA) &&
        shouldStallBeforeMemoryAccess_DMA(check, access)) {
        return true;
    }
    return false;
}
// ==================================================================================================
bool ARM::shouldStallBeforeMemoryAccess(MemoryAccessCheck::MemoryAccessCheck check,
                                        const InstructionMemoryAccessPattern& pattern) const {
    if (check == MemoryAccessCheck::MEMORY_CHECK_NONE) return false;
    if (pattern.count >= 1 && shouldStallBeforeMemoryAccess(check, pattern.accesses[0]))
        return true;
    if (pattern.count >= 2 && shouldStallBeforeMemoryAccess(check, pattern.accesses[1]))
        return true;
    return false;
}
// ==================================================================================================
bool ARM::shouldStallBeforeFetch(MemoryAccessCheck::MemoryAccessCheck check) const {
    if (check == MemoryAccessCheck::MEMORY_CHECK_NONE) return false;
    return shouldStallBeforeMemoryAccess(
        check, MemoryAccessPacket{.addr = readReg(PC_REGISTER_NUM), .size = 4, .write = false});
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
