#include "cpu.h"

#include <cmath>

#include "armInterpreter/instructionDisassembler.h"
#include "interconnect.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
std::vector<std::string> g_regNames = {"R0", "R1", "R2",  "R3",  "R4",  "R5", "R6", "R7",
                                       "R8", "R9", "R10", "R11", "R12", "SP", "LR", "PC"};
// ==================================================================================================
ARM::ARM(BIOS* d_bios) : bios(d_bios) {
    bios->bindCPU(this);
    reset();
}
// ==================================================================================================
ARM::~ARM() {
    bus = nullptr;
}
// ==================================================================================================
void ARM::reset() {
    // Standard Registers.
    reg[0] = 0;
    reg[1] = 0;
    reg[2] = 0;
    reg[3] = 0;
    reg[4] = 0;
    reg[5] = 0;
    reg[6] = 0;
    reg[7] = 0;
    reg[8] = 0;
    reg[9] = 0;
    reg[10] = 0;
    reg[11] = 0;
    reg[12] = 0;
    reg[13] = 0;
    reg[14] = 0;
    reg[15] = 0;  // PC.
    cpsr = 0;

    // Fast interrupt Registers.
    spsrFIQ = 0;
    regFIQ[0] = 0;
    regFIQ[1] = 0;
    regFIQ[2] = 0;
    regFIQ[3] = 0;
    regFIQ[4] = 0;
    regFIQ[5] = 0;
    regFIQ[6] = 0;

    // Supervisor Registers.
    spsrSVC = 0;
    regSVC[0] = 0;
    regSVC[1] = 0;

    // Abort Registers.
    spsrABT = 0;
    regABT[0] = 0;
    regABT[1] = 0;

    // Interrupt Registers.
    spsrIRQ = 0;
    regIRQ[0] = 0;
    regIRQ[1] = 0;

    // Undefined Registers.
    spsrUND = 0;
    regUND[0] = 0;
    regUND[1] = 0;

    // Other regs.
    postBoot = 0;

    // Control vars.
    fetchCooldown = 0;
    executeCooldown = 0;
    currentCycle = 0;
    cyclesElapsed = 0;
    targetCycle = 0;
    hasExecutionLimit = 0;
    executionLimit = 0;
    justBranched = false;
    justHitBreakpoint = false;

    // Inter Process Communication.
    IPCSYNC = 0;
    IPCFIFOCNT = 0;
    while (!IPCFIFOSEND.empty()) IPCFIFOSEND.pop();
    // Remotes should be reset via the sister CPU.

    // Interrupt control.
    IME = 0;
    IE = 0;
    IF = 0;

    // DMA.
    dmaController.reset();

    // Timers.
    for (int i = 0; i < NUM_TIMERS_PER_CPU; i++) {
        timers[i].reset();
    }

    // CPU instruction Pipeline.
    clearInstructionPipeline();

    previousCodeAddr = 0;
    previousDataAddr = 0;

    setProcessorState(ProcessorStates::Running);
    setProcessorMode(ProcessorModes::System);

    if (bios != nullptr) bios->onInit();
}
// ==================================================================================================
bool ARM::shouldExecute() const {
    return executeCooldown == 0 && instuctionPipeLine[0].inst != NO_INSTRUCT &&
           (readReg(PC_REGISTER_NUM) ==
            instuctionPipeLine[0].addr +
                (getThumbMode() ? THUMB_MODE_INST_SIZE : ARM_MODE_INST_SIZE) * 2);
}
// ==================================================================================================
cycles ARM::execute() {
    LogDebug("Executing in " << (getThumbMode() ? "THUMB" : "ARM") << " mode!");
    return getThumbMode() ? THUMB_execute() : ARM_execute();
}
// ==================================================================================================
cycles ARM::ARM_execute() {
    // Make space in the pipeline.
    uint32_t nextInstruction = instuctionPipeLine[0].inst;
    instuctionPipeLine[0] = {.inst = NO_INSTRUCT, .addr = 0};
    uint8_t condition = readBits(nextInstruction, 28, 31);
    LogDebug("Executing ARM: " << PrintHex(nextInstruction) << " - "
                               << dissembleARMInstruction(nextInstruction).toString() << "...");
    // Check the condition code skip opcodes which do not pass.
    if (!checkIfConditionPassed(ConditionMnemonics::ConditionMnemonics(condition))) {
        return 1;
    }
    // Decode and execute the instuction.
    uint8_t opCode = readBits(nextInstruction, 26, 27);
    // https://developer.arm.com/documentation/ddi0406/cb/Application-Level-Architecture/ARM-Instruction-Set-Encoding/ARM-instruction-set-encoding?lang=en
    switch (opCode) {
        // Data-processing and miscellaneous instructions.
        case 0b00:
            return ARM_dataProcessingDecodeAndExecute(nextInstruction, condition);
        // Load/store word and unsigned byte.
        case 0b01:
            return ARM_loadStoreDecodeAndExecute(nextInstruction, condition);
        // 	Branch, branch with link, and block data transfer.
        case 0b10:
            return ARM_branchAndBlockDataTransferDecodeAndExecute(nextInstruction, condition);
        // Coprocessor instructions, and Supervisor Call
        case 0b11:
            return ARM_coprocessorAndSupervisorDecodeAndExecute(nextInstruction, condition);
        default:
            break;
    }
    return ARM_UNDEFINED_INST(nextInstruction);
}
// ==================================================================================================
cycles ARM::THUMB_execute() {
    // Make space in the pipeline.
    uint32_t nextInstruction = instuctionPipeLine[0].inst;
    bool wideEncoding = Core::readBits(nextInstruction, 11, 15) == 0b11110;
    if (wideEncoding && instuctionPipeLine[1].inst == NO_INSTRUCT) {
        return 1;
    }
    instuctionPipeLine[0] = {.inst = NO_INSTRUCT, .addr = 0};
    LogDebug("Executing THUMB: " << PrintHex(nextInstruction) << " - "
                                 << dissembleTHUMBInstruction(nextInstruction).toString() << "...");
    // Catch 32-bit thumb instructions.
    if (wideEncoding) {
        // Pop the next instruction and combine with the initial instruction.
        uint32_t second = instuctionPipeLine[1].inst;
        instuctionPipeLine[1] = {.inst = NO_INSTRUCT, .addr = 0};
        uint32_t wide = (nextInstruction << 16) | second;
        return THUMB_32BitWideDecodeAndExecute(wide) + 1;
    }

    // Decode and execute the instuction.
    uint8_t opCode = readBits(nextInstruction, 10, 15);
    // https://developer.arm.com/documentation/ddi0406/cb/Application-Level-Architecture/Thumb-Instruction-Set-Encoding/16-bit-Thumb-instruction-encoding?lang=en
    switch (opCode) {
        // Shift (immediate), add, subtract, move, and compare
        case 0b000000:
        case 0b000001:
        case 0b000010:
        case 0b000011:
        case 0b000100:
        case 0b000101:
        case 0b000110:
        case 0b000111:
        case 0b001000:
        case 0b001001:
        case 0b001010:
        case 0b001011:
        case 0b001100:
        case 0b001101:
        case 0b001110:
        case 0b001111:
            return THUMB_shiftAddSubtractMoveCompareDecodeAndExecute(nextInstruction);
        // Data-processing
        case 0b010000:
            return THUMB_dataProcessingDecodeAndExecute(nextInstruction);
        // Special data instructions and branch and exchange
        case 0b010001:
            return THUMB_specialDataAndBranchDecodeAndExecute(nextInstruction);
        // LDR (literal)
        case 0b010010:
        case 0b010011:
            return THUMB_LDR_LIT(nextInstruction);
        // Load/store single data item
        case 0b010100:
        case 0b010101:
        case 0b010110:
        case 0b010111:
        case 0b011000:
        case 0b011001:
        case 0b011010:
        case 0b011011:
        case 0b011100:
        case 0b011101:
        case 0b011110:
        case 0b011111:
        case 0b100000:
        case 0b100001:
        case 0b100010:
        case 0b100011:
        case 0b100100:
        case 0b100101:
        case 0b100110:
        case 0b100111:
            return THUMB_loadStoreDecodeAndExecute(nextInstruction);
        // Generate PC-relative address
        case 0b101000:
        case 0b101001:
            return THUMB_ADR(nextInstruction);
        // Generate SP-relative address,
        case 0b101010:
        case 0b101011:
            return THUMB_ADD_SP_IMM8(nextInstruction);
        // Miscellaneous 16-bit instructions
        case 0b101100:
        case 0b101101:
        case 0b101110:
        case 0b101111:
            return THUMB_miscDecodeAndExecute(nextInstruction);
        // Store multiple registers
        case 0b110000:
        case 0b110001:
            return THUMB_STM(nextInstruction);
        // Load multiple registers
        case 0b110010:
        case 0b110011:
            return THUMB_LDM(nextInstruction);
        // Conditional branch, and Supervisor Call
        case 0b110100:
        case 0b110101:
        case 0b110110:
        case 0b110111:
            return THUMB_condBranchAndSupervisorCallDecodeAndExecute(nextInstruction);
        // Unconditional Branch
        case 0b111000:
        case 0b111001:
            return THUMB_B(nextInstruction);
        // 32-bit Thumb instructions -> Unsupported on DS's arm7 and arm9 cores.
        case 0b111010:
        case 0b111011:
        case 0b111100:
        case 0b111101:
        case 0b111110:
        case 0b111111:
            return THUMB_UNDEFINED_INST(nextInstruction);
        default:
            break;
    }
    return THUMB_UNDEFINED_INST(nextInstruction);
}
// ==================================================================================================
cycles ARM::fetch() {
    if (justBranched) return 1;
    if (shouldStallBeforeFetch(getActiveMemoryCheckFlags())) return 1;
    cycles cycleCount = 1;
    if (instructionQueue.empty()) {
        cycleCount = 0;
        // Fetch the next 32 bits and increment PC.
        LogDebug("Fetching instruction at: " << PrintHex(pc()) << "...");

        // Handle virtual bios executions.
        if (bios->hasVirtualIRQHandler()) {
            if (pc() == getIRQVectorAddress()) {
                cycleCount += bios->enterIRQHandler();
            } else if (pc() == bios->getAddrForReturnToIRQHandler()) {
                cycleCount += bios->exitIRQHandler();
            }
        }

        busPayload readResult = readBus(pc(), 32, true);
        cycleCount += readResult.numCycles;
        uint32_t fetchAddr = pc();
        if (getThumbMode()) {
            // Fill the instruction queue with half words.
            if (!(pc() & 2)) {
                // Only take the top half when PC is aligned
                instructionQueue.push({.inst = readResult.data & 0xFFFF, .addr = fetchAddr});
                instructionQueue.push(
                    {.inst = readResult.data >> 16, .addr = fetchAddr + THUMB_MODE_INST_SIZE});
            } else {
                instructionQueue.push({.inst = readResult.data >> 16, .addr = fetchAddr});
            }
        } else {
            instructionQueue.push({.inst = readResult.data, .addr = fetchAddr});
        }
    }
    // Get the next instruction onto the pipeline.
    instuctionPipeLine[2] = instructionQueue.front();
    instructionQueue.pop();
    LogDebug("Fetched instruction: " << PrintHex(instuctionPipeLine[2]) << "!");
    pc() += getThumbMode() ? THUMB_MODE_INST_SIZE : ARM_MODE_INST_SIZE;
    // Get the fetch cooldown.
    return cycleCount;
}
// ==================================================================================================
cycles ARM::cycle() {
    LogError("Unimplemented cycle()");
    return 0;
}
// ==================================================================================================
void ARM::cyclePeripherals(cycles cyclesElapsed) {
    progressDMA(cyclesElapsed);
    for (int i = 0; i < NUM_TIMERS_PER_CPU; i++) {
        timers[i].cycle(cyclesElapsed);
    }
}
// ==================================================================================================
cycles ARM::fetchAndExecute(int numExecutions) {
    cycles cycleCount = 0;
    while (numExecutions) {
        justBranched = false;
        advanceInstructionPipeline();
        cycles exeCycles = 0;
        if (shouldExecute()) {
            exeCycles = execute();
            numExecutions--;
        }
        // Fetch the next instruction.
        cycles fetchCycles = fetch();

        cycleCount += std::max(exeCycles, fetchCycles);
    }
    return cycleCount;
}
// ==================================================================================================
void ARM::writeDMASourceAddress(uint32_t channel, uint32_t address) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);
    dmaController.channels[channel].sourceAddress = address;
}
// ==================================================================================================
uint32_t ARM::readDMASourceAddress(uint32_t channel) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);
    return dmaController.channels[channel].sourceAddress;
}
// ==================================================================================================
void ARM::writeDMADestAddress(uint32_t channel, uint32_t address) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);
    dmaController.channels[channel].destinationAddress = address;
}
// ==================================================================================================
uint32_t ARM::readDMADestAddress(uint32_t channel) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);
    return dmaController.channels[channel].destinationAddress;
}
// ==================================================================================================
void ARM::writeDMAControl(uint32_t channel, uint32_t value, bool low) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);

    DMAChannelConfig& targetedChannel = dmaController.channels[channel];

    bool currEnable = targetedChannel.enable;
    if (currEnable && targetedChannel.state == DMAState::TRIGGERED) {
        LogWarning("writeDMAControl() has been called on a triggered channel: " << channel << "!");
    }

    if (low) {
        writeBits(targetedChannel.wordCount, readBits(value, 0, 15), 0, 15);
        return;
    }
    // 0-4 unused.
    targetedChannel.destControl = readBits(value, 5, 6);
    targetedChannel.sourceControl = readBits(value, 7, 8);
    targetedChannel.repeat = readBit(value, 9);
    targetedChannel.dataSize = readBit(value, 10);
    targetedChannel.bit11 = readBit(value, 11);
    targetedChannel.startCondition = readBits(value, 12, 13);
    targetedChannel.irqEnable = readBit(value, 14);
    // Handle enable.
    bool nextEnable = readBit(value, 15);
    targetedChannel.enable = nextEnable;

    // 1 -> 0.
    if (currEnable && !nextEnable) {
        targetedChannel.state = DMAState::DISABLED;
    }
    // 0 -> 1.
    else if (!currEnable && nextEnable) {
        targetedChannel.state = DMAState::PENDING;
        targetedChannel.currentSource = targetedChannel.sourceAddress;
        targetedChannel.currentDest = targetedChannel.destinationAddress;
        targetedChannel.cooldown = 0;
        targetedChannel.progress = 0;
    }
}
// ==================================================================================================
uint16_t ARM::readDMAControl(uint32_t channel, bool low) {
    assert(channel >= 0 && channel < NUM_DMA_CHANNELS);
    if (low) return readBits((uint16_t)dmaController.channels[channel].wordCount, 0, 15);
    uint16_t result = 0;
    writeBits(result, (uint16_t)dmaController.channels[channel].destControl, 5, 6);
    writeBits(result, (uint16_t)dmaController.channels[channel].sourceControl, 7, 8);
    writeBit(result, dmaController.channels[channel].repeat, 9);
    writeBit(result, dmaController.channels[channel].dataSize, 10);
    writeBit(result, dmaController.channels[channel].bit11, 11);
    writeBits(result, (uint16_t)dmaController.channels[channel].startCondition, 12, 13);
    writeBit(result, dmaController.channels[channel].irqEnable, 14);
    writeBit(result, dmaController.channels[channel].enable, 15);
    return result;
}
// ==================================================================================================
void ARM::handleDMATriggers() {
    for (uint32_t i = 0; i < NUM_DMA_CHANNELS; ++i) {
        if (dmaController.channels[i].state != DMAState::PENDING) continue;
        switch (dmaController.channels[i].startCondition) {
            case 0:  // Start Immediately.
                dmaController.channels[i].state = DMAState::TRIGGERED;
                break;
            default:
                LogError("Unsupported DMA start condition: "
                         << PrintHex(dmaController.channels[i].startCondition));
                break;
        }
    }
}
// ==================================================================================================
int ARM::getActiveDMAChannel() const {
    for (uint32_t i = 0; i < NUM_DMA_CHANNELS; ++i) {
        if (dmaController.channels[i].state != DMAState::TRIGGERED) continue;
        return i;
    }
    return -1;
}
// ==================================================================================================
uint32_t ARM::getCostOfNextDMAStep(uint32_t source, uint32_t dest, bool first,
                                   bool fullWord) const {
    uint8_t srcRegion = source >> 24;
    uint8_t destRegion = dest >> 24;

    bool mainToMain =
        srcRegion == ARM7MemoryRegionNum::MAIN_RAM && destRegion == ARM7MemoryRegionNum::MAIN_RAM;
    bool sequential = !first && !mainToMain;

    uint32_t readCycles = 0;
    uint32_t writeCycles = 0;
    if (fullWord) {
        readCycles = sequential ? data_sequencial32BitAccessTimings[srcRegion]
                                : data_nonSequencial32BitAccessTimings[srcRegion];

        writeCycles = sequential ? data_sequencial32BitAccessTimings[destRegion]
                                 : data_nonSequencial32BitAccessTimings[destRegion];
    } else {
        readCycles = sequential ? data_sequencial16BitAccessTimings[srcRegion]
                                : data_nonSequencial16BitAccessTimings[srcRegion];

        writeCycles = sequential ? data_sequencial16BitAccessTimings[destRegion]
                                 : data_nonSequencial16BitAccessTimings[destRegion];
    }

    return readCycles + writeCycles;
}
// ==================================================================================================
void ARM::doDMAStep(uint32_t source, uint32_t dest, bool fullWord) {
    LogError("Unimplemented doDMAStep()");
}
// ==================================================================================================
uint32_t ARM::getDMAsNextSourceAddr(DMAChannelConfig& targetedChannel) const {
    // Transfer size.
    uint8_t numBytes = targetedChannel.dataSize ? 4 : 2;
    uint32_t sourceAddr = targetedChannel.currentSource;
    switch (targetedChannel.sourceControl) {
        case 0:
        case 3:  // Increment.
            sourceAddr += targetedChannel.progress * numBytes;
            break;

        case 1:  // Decrement.
            sourceAddr -= targetedChannel.progress * numBytes;
            break;

        case 2:  // Fixed.
        default:
            break;
    }
    return sourceAddr;
}
// ==================================================================================================
uint32_t ARM::getDMAsNextDestinationAddr(DMAChannelConfig& targetedChannel) const {
    uint8_t numBytes = targetedChannel.dataSize ? 4 : 2;
    uint32_t destAddr = targetedChannel.currentDest;
    switch (targetedChannel.destControl) {
        case 0:
        case 3:  // Increment.
            destAddr += targetedChannel.progress * numBytes;
            break;

        case 1:  // Decrement.
            destAddr -= targetedChannel.progress * numBytes;
            break;

        case 2:  // Fixed.
        default:
            break;
    }
    return destAddr;
}
// ==================================================================================================
void ARM::progressDMA(cycles numCycles) {
    int dmaChannelToRun = getActiveDMAChannel();
    if (dmaChannelToRun < 0) return;  // No DMA work to do.

    DMAChannelConfig& targetedChannel = dmaController.channels[dmaChannelToRun];
    while (numCycles > 0) {
        cycles workBudget = underflowSafeSubtract(numCycles, targetedChannel.cooldown);
        targetedChannel.cooldown = underflowSafeSubtract(targetedChannel.cooldown, numCycles);
        if (targetedChannel.cooldown > 0) return;  // DMA is still "working" on the previous chunk.
        numCycles = workBudget;

        // Get source and destination address,
        uint32_t sourceAddr = getDMAsNextSourceAddr(targetedChannel);
        uint32_t destAddr = getDMAsNextDestinationAddr(targetedChannel);
        LogDebug("DMA Transfer Tick:" << "\n\tChannel: " << dmaChannelToRun
                                      << "\n\tSource Address: " << PrintHex(sourceAddr)
                                      << "\n\tDestination Address: " << PrintHex(destAddr)
                                      << "\n\tProgress: " << targetedChannel.progress << " / "
                                      << targetedChannel.wordCount);

        // Progress the DMA by a single write.
        cycles cost = getCostOfNextDMAStep(sourceAddr, destAddr, targetedChannel.progress == 0,
                                           targetedChannel.dataSize);
        doDMAStep(sourceAddr, destAddr, targetedChannel.dataSize);
        targetedChannel.progress++;

        // Assign cycle delay to the DMA channel.
        // To account for the last chunk finishing the channel and exiting early, the second last
        // chunk is charged with the last chunk's delay.
        if (targetedChannel.progress == targetedChannel.wordCount - 1) {
            sourceAddr = getDMAsNextSourceAddr(targetedChannel);
            destAddr = getDMAsNextDestinationAddr(targetedChannel);
            cost += getCostOfNextDMAStep(sourceAddr, destAddr, targetedChannel.progress == 0,
                                         targetedChannel.dataSize);
        }
        targetedChannel.cooldown = cost;

        // Check for finish condition.
        if (targetedChannel.progress < targetedChannel.wordCount) continue;
        // Exit the work loop.
        if (targetedChannel.repeat) {
            LogError("DMA repeat currently not supported!");
        } else {
            // Disable the channel.
            targetedChannel.state = DMAState::DISABLED;
            targetedChannel.enable = 0;
        }
        break;  // Since we charged n-1 with the cost of n, we dont need to update num cycles.
    }

    // DMA Transfer fully finished. Move to the next transfer with the remaining budget.
    if (numCycles > 0) progressDMA(numCycles);
}
// ==================================================================================================
busPayload ARM::readBus(uint32_t address, uint32_t size, bool codeRead) {
    LogError("Unimplemented readBus()");
    return {0, 0, 0};
}
// ==================================================================================================
busPayload ARM::writeBus(uint32_t address, uint32_t data, uint32_t size) {
    LogError("Unimplemented writeBus()");
    return {0, 0, 0};
}
// ==================================================================================================
void ARM::connectToSisterCPU(ARM* d_sisterCPU) {
    sisterCPU = d_sisterCPU;
    remote_IPCSYNC = &sisterCPU->IPCSYNC;
    remote_IPCFIFOCNT = &sisterCPU->IPCFIFOCNT;
    IPCFIFORECV = &sisterCPU->IPCFIFOSEND;
}
// ==================================================================================================
cycles ARM::ARM_UNDEFINED_INST(uint32_t instruct) {
    DEBUG_pauseExecution();
    LogError("Unsupported ARM instuction: " << PrintHex(instruct) << PrintHex(instruct) << " at "
                                            << PrintHex(pc() - ARM_MODE_INST_SIZE * 2) << "!");
    return 1;
}
// ==================================================================================================
cycles ARM::THUMB_UNDEFINED_INST(uint32_t instruct) {
    DEBUG_pauseExecution();
    LogError("Unsupported THUMB instuction: " << PrintHex(instruct) << " at "
                                              << PrintHex(pc() - THUMB_MODE_INST_SIZE * 2) << "!");
    return 1;
}
// ==================================================================================================
void ARM::setProcessorState(ProcessorStates::ProcessorStates d_state) {
    state = d_state;
}
// ==================================================================================================
void ARM::setProcessorMode(ProcessorModes::ProcessorModes mode) {
    uint8_t currentMode = readBits(cpsr, MODE_LOWER_BIT, MODE_UPPER_BIT);
    if (currentMode == mode) return;
    writeBits(cpsr, (uint32_t)mode, MODE_LOWER_BIT, MODE_UPPER_BIT);
    handleProcessorModeChange();
}
// ==================================================================================================
void ARM::handleProcessorModeChange() {
    uint8_t currentMode = readBits(cpsr, MODE_LOWER_BIT, MODE_UPPER_BIT);
    // 0 - 8 are always left unchanged. Same With PC (15).
    switch (currentMode) {
        // System and user use the same registers.
        case ProcessorModes::System:
        case ProcessorModes::User: {
            spsr = nullptr;
            activeRegs[8] = &reg[8];
            activeRegs[9] = &reg[9];
            activeRegs[10] = &reg[10];
            activeRegs[11] = &reg[11];
            activeRegs[12] = &reg[12];
            activeRegs[13] = &reg[13];
            activeRegs[14] = &reg[14];
            break;
        }
        case ProcessorModes::FIQ: {
            spsr = &spsrFIQ;
            activeRegs[8] = &regFIQ[0];
            activeRegs[9] = &regFIQ[1];
            activeRegs[10] = &regFIQ[2];
            activeRegs[11] = &regFIQ[3];
            activeRegs[12] = &regFIQ[4];
            activeRegs[13] = &regFIQ[5];
            activeRegs[14] = &regFIQ[6];
            break;
        }
        case ProcessorModes::IRQ: {
            spsr = &spsrIRQ;
            activeRegs[8] = &reg[8];
            activeRegs[9] = &reg[9];
            activeRegs[10] = &reg[10];
            activeRegs[11] = &reg[11];
            activeRegs[12] = &reg[12];
            activeRegs[13] = &regIRQ[0];
            activeRegs[14] = &regIRQ[1];
            break;
        }
        case ProcessorModes::Supervisor: {
            spsr = &spsrSVC;
            activeRegs[8] = &reg[8];
            activeRegs[9] = &reg[9];
            activeRegs[10] = &reg[10];
            activeRegs[11] = &reg[11];
            activeRegs[12] = &reg[12];
            activeRegs[13] = &regSVC[0];
            activeRegs[14] = &regSVC[1];
            break;
        }
        case ProcessorModes::Abort: {
            spsr = &spsrABT;
            activeRegs[8] = &reg[8];
            activeRegs[9] = &reg[9];
            activeRegs[10] = &reg[10];
            activeRegs[11] = &reg[11];
            activeRegs[12] = &reg[12];
            activeRegs[13] = &regABT[0];
            activeRegs[14] = &regABT[1];
            break;
        }
        case ProcessorModes::Undefined: {
            spsr = &spsrUND;
            activeRegs[8] = &reg[8];
            activeRegs[9] = &reg[9];
            activeRegs[10] = &reg[10];
            activeRegs[11] = &reg[11];
            activeRegs[12] = &reg[12];
            activeRegs[13] = &regUND[0];
            activeRegs[14] = &regUND[1];
            break;
        }
        default: {
            LogError("Unsupported Processor Mode: " << PrintHex(currentMode) << "!");
        }
    }
}
// ==================================================================================================
void ARM::branch(uint32_t dest, bool exchange) {
    justBranched = true;
    if (exchange) {  // Determine if we are going to thumb mode.
        bool thumb = readBit(dest, 0);
        setThumbMode(thumb);
        LogDebug("Thumb mode after branch: " << thumb << "!");
    }
    // Mask the bottom bit (thumb mode) or bottom 2 bits (arm mode).
    uint32_t pcMask = getThumbMode() ? ~(0b1) : ~(0b11);
    LogDebug("Branching - PC currently at: " << PrintHex(pc()) << "...");
    LogDebug("Moving PC to: " << PrintHex(dest & pcMask) << "!");
    pc() = dest & pcMask;
    clearInstructionPipeline();
}
// ==================================================================================================
void ARM::clearInstructionPipeline() {
    // Clear the instuction pipeline.
    instuctionPipeLine[0] = {.inst = NO_INSTRUCT, .addr = 0};
    instuctionPipeLine[1] = {.inst = NO_INSTRUCT, .addr = 0};
    instuctionPipeLine[2] = {.inst = NO_INSTRUCT, .addr = 0};
    while (!instructionQueue.empty()) {
        instructionQueue.pop();
    }
    // Reset the previous instruction to force a non-consecutive read.
    uint32_t previousCodeAddr = 0;
    uint32_t previousDataAddr = 0;
}
// ==================================================================================================
void ARM::advanceInstructionPipeline() {
    // Move pipeline.
    if (instuctionPipeLine[0].inst == NO_INSTRUCT) {
        instuctionPipeLine[0] = instuctionPipeLine[1];
        instuctionPipeLine[1] = {.inst = NO_INSTRUCT, .addr = 0};
    }
    if (instuctionPipeLine[1].inst == NO_INSTRUCT) {
        instuctionPipeLine[1] = instuctionPipeLine[2];
        instuctionPipeLine[2] = {.inst = NO_INSTRUCT, .addr = 0};
    }
}
// ==================================================================================================
uint32_t ARM::getAddrOfNextInstructionToExecute() const {
    if (instuctionPipeLine[0].inst != NO_INSTRUCT) return instuctionPipeLine[0].addr;
    if (instuctionPipeLine[1].inst != NO_INSTRUCT) return instuctionPipeLine[1].addr;
    if (instuctionPipeLine[2].inst != NO_INSTRUCT) return instuctionPipeLine[2].addr;
    return readReg(PC_REGISTER_NUM);
}
// ==================================================================================================
uint32_t ARM::readModeReg(ProcessorModes::ProcessorModes mode, uint32_t regNum) const {
    switch (mode) {
        case ProcessorModes::System:
        case ProcessorModes::User:
            if (regNum >= 0 && regNum <= PC_REGISTER_NUM) return reg[regNum];
            if (regNum == 16) return cpsr;
            break;
        case ProcessorModes::FIQ:
            if (regNum >= 8 && regNum <= 14) return regFIQ[regNum - 8];
            if (regNum == 17) return spsrFIQ;
            break;
        case ProcessorModes::IRQ:
            if (regNum >= 13 && regNum <= 14) return regIRQ[regNum - 13];
            if (regNum == 17) return spsrIRQ;
            break;
        case ProcessorModes::Supervisor:
            if (regNum >= 13 && regNum <= 14) return regSVC[regNum - 13];
            if (regNum == 17) return spsrSVC;
            break;
        case ProcessorModes::Abort:
            if (regNum >= 13 && regNum <= 14) return regABT[regNum - 13];
            if (regNum == 17) return spsrABT;
            break;
        case ProcessorModes::Undefined:
            if (regNum >= 13 && regNum <= 14) return regUND[regNum - 13];
            if (regNum == 17) return spsrUND;
            break;
        default:
            break;
    }
    LogError("No register '" << reg << "' exists for mode '" << ProcessorModes::toString(mode)
                             << "'!");
    return 0;
}
// ==================================================================================================
void ARM::setCPSR(uint32_t data) {
    bool modeSwitch = readBits(data, MODE_LOWER_BIT, MODE_UPPER_BIT) != getProcessorMode();
    bool thumbChange = readBit(data, T_BIT) != getThumbMode();
    cpsr = data & 0xF80000FF;  // Protect reserved bits.
    if (modeSwitch) handleProcessorModeChange();
    if (thumbChange) {
        clearInstructionPipeline();
    }
}
// ==================================================================================================
void ARM::setAPSR(uint32_t data) {
    // Clear flags.
    cpsr = cpsr & ~(0xF0000000);
    // Set flags.
    cpsr = cpsr | (data & (0xF0000000));
}
// ==================================================================================================
uint32_t ARM::readIPCSYNC() {
    LogDebug("ARM9 - " << isARM9() << " Reading IPCSYNC " << PrintHex(IPCSYNC)
                       << " PC: " << PrintHex(pc()));
    return IPCSYNC;
}
// ==================================================================================================
void ARM::writeIPCSYNC(uint32_t data) {
    LogDebug("ARM9 - " << isARM9() << " Writing " << PrintHex(data) << " to IPCSYNC "
                       << " PC: " << PrintHex(pc()));
    uint32_t dataToRemote = readBits(data, 8, 11);
    // Handle the 4 bit message.
    writeBits(IPCSYNC, dataToRemote, 8, 11);
    writeBits(*remote_IPCSYNC, dataToRemote, 0, 3);
    // Send IRQ if set.
    if (readBit(data, 13)) {
        LogError("IPCSYNC IRQ currently unsupported!");
    }
    // Enable IRQ.
    writeBit(IPCSYNC, readBit(data, 14), 14);
}
// ==================================================================================================
uint32_t ARM::readIPCFIFOCNT() {
    // Update the register given teh current state of IPC FIFOs.
    writeBit(IPCFIFOCNT, IPCFIFOSEND.empty(), 0);
    writeBit(IPCFIFOCNT, IPCFIFOSEND.size() >= IPCFIFO_SIZE, 1);
    writeBit(IPCFIFOCNT, IPCFIFORECV->empty(), 8);
    writeBit(IPCFIFOCNT, IPCFIFORECV->size() >= IPCFIFO_SIZE, 9);

    return IPCFIFOCNT;
}
// ==================================================================================================
void ARM::writeIPCFIFOCNT(uint32_t data) {
    LogDebug("Writing " << PrintHex(data) << " to IPCFIFOCNT");
    // Enable send Fifo Empty IRQ.
    writeBit(IPCFIFOCNT, readBit(data, 2), 2);
    // Flush send FIFO.
    if (readBit(data, 3)) {
        while (!IPCFIFOSEND.empty()) IPCFIFOSEND.pop();
    }
    // Enable receive Fifo Not Empty IRQ.
    writeBit(IPCFIFOCNT, readBit(data, 10), 10);
    // Handle ack fifo error.
    if (readBit(IPCFIFOCNT, 14) && readBit(data, 14)) {
        writeBit(IPCFIFOCNT, 0, 14);
    }
    // Enable Send/Receive Fifo.
    writeBit(IPCFIFOCNT, readBit(data, 15), 15);
}
// ==================================================================================================
void ARM::writeIPCFIFOSEND(uint32_t data) {
    // Ignore sends when disabled.
    if (!readBit(IPCFIFOCNT, 15)) {
        return;
    }
    // Handle max capcity.
    if (IPCFIFOSEND.size() >= IPCFIFO_SIZE) {
        // Set error bit.
        writeBit(IPCFIFOCNT, 1, 14);
        return;
    }
    bool wasEmpty = IPCFIFOSEND.empty();
    // Send the data.
    IPCFIFOSEND.push(data);
    // Send interrupt if requested.
    if (wasEmpty && readBit(*remote_IPCFIFOCNT, 10)) {
        sisterCPU->interruptRequest(InterruptFlags::IPC_RecvFIFONotEmpty);
    }
}
// ==================================================================================================
uint32_t ARM::readIPCFIFORECV() {
    // Ignore receives when disabled.
    if (!readBit(IPCFIFOCNT, 15)) {
        return INVALID_MEM_32BIT;
    }
    // Handle empty capcity.
    if (IPCFIFORECV->empty()) {
        // Set error bit.
        writeBit(IPCFIFOCNT, 1, 14);
        return INVALID_MEM_32BIT;
    }
    // Receive and pop the data from the FIFO.
    uint32_t recvData = IPCFIFORECV->front();
    IPCFIFORECV->pop();
    // Send interrupt if requested.
    if (IPCFIFORECV->empty() && readBit(*remote_IPCFIFOCNT, 2)) {
        sisterCPU->interruptRequest(InterruptFlags::IPC_SendFIFOEmpty);
    }
    return recvData;
}
// ==================================================================================================
void ARM::fixupIfTargetingPC(uint32_t destReg, bool setFlags) {
    if (destReg != PC_REGISTER_NUM) return;
    if (setFlags && spsr) {
        setCPSR(*spsr);  // restores mode, flags, I/F and T
    }
    branch(pc());
}
// ==================================================================================================
// https://developer.arm.com/documentation/ddi0487/maa/-Part-J-Architectural-Pseudocode/-Chapter-J1-A-profile-Architecture-Pseudocode/-J1-3-Shared-pseudocode/-J1-3-672-SignedSatQ?lang=en
int64_t ARM::signedSaturatedQ(int64_t operand, uint8_t bitSize) {
    int64_t max = ((int64_t)std::pow(2, bitSize - 1)) - 1;
    int64_t min = -((int64_t)std::pow(2, bitSize - 1));
    if (operand > max) {
        setFlag(Q_BIT, 1);
        return max;
    }
    if (operand < min) {
        setFlag(Q_BIT, 1);
        return min;
    }
    // Do not clear the Q Flag.
    return operand;
}
// ==================================================================================================
uint32_t ARM::getIRQVectorAddress() {
    return 0x18;
}
// ==================================================================================================
busPayload ARM::getIRQHandlerAddress() {
    return readBus(0x0380FFFC, 32);
}
// ==================================================================================================
void ARM::interruptRequest(InterruptFlags::InterruptFlags id) {
    writeBit(IF, 1, static_cast<uint32_t>(id));
}
// ==================================================================================================
void ARM::handleInterrupts() {
    // Check to see if there is a valid interrupt.
    if (IME == 0) return;
    uint32_t interruptMasked = (IE & IF);
    if (interruptMasked == 0) return;
    if (readBit(cpsr, I_BIT)) return;
    // An interrupt has been triggered and passed any masking.
    LogDebug("An interrupt has been triggered: " << PrintHex(interruptMasked));

    // Change the processor mode to IRQ and save cpsr into the new mode's spsr.
    uint32_t oldCPSR = cpsr;
    setProcessorMode(ProcessorModes::IRQ);
    (*spsr) = oldCPSR;

    // Save the return address.
    writeReg(14, getAddrOfNextInstructionToExecute() + ARM_MODE_INST_SIZE);

    // Disable IRQ and enter ARM state.
    writeBit(cpsr, true, I_BIT);
    writeBit(cpsr, false, T_BIT);

    // Wake the CPU up if its halted.
    setProcessorState(ProcessorStates::Running);

    // Jump to IRQ handler.
    branch(getIRQVectorAddress());
}
// ==================================================================================================
void ARM::DEBUG_pauseExecution() {
    LogError(getCPUName() << " - Hit Debug Breakpoint!");
    DEBUG_dumpCPUState();
    hasExecutionLimit = true;
    executionLimit = 0;
}
// ==================================================================================================
void ARM::DEBUG_dumpCPUState() {
    LogMsg("=======================================");
    LogMsg(getCPUName() << " - CPU State:");
    LogMsg("  R0: " << PrintHex(*activeRegs[0]));
    LogMsg("  R1: " << PrintHex(*activeRegs[1]));
    LogMsg("  R2: " << PrintHex(*activeRegs[2]));
    LogMsg("  R3: " << PrintHex(*activeRegs[3]));
    LogMsg("  R4: " << PrintHex(*activeRegs[4]));
    LogMsg("  R5: " << PrintHex(*activeRegs[5]));
    LogMsg("  R6: " << PrintHex(*activeRegs[6]));
    LogMsg("  R7: " << PrintHex(*activeRegs[7]));
    LogMsg("  R8: " << PrintHex(*activeRegs[8]));
    LogMsg("  R9: " << PrintHex(*activeRegs[9]));
    LogMsg("  R10: " << PrintHex(*activeRegs[10]));
    LogMsg("  R11: " << PrintHex(*activeRegs[11]));
    LogMsg("  R12: " << PrintHex(*activeRegs[12]));
    LogMsg("  SP: " << PrintHex(*activeRegs[13]));
    LogMsg("  LR: " << PrintHex(*activeRegs[14]));
    uint32_t pc = *activeRegs[15];
    LogMsg("  PC (actual): " << PrintHex(pc));
    uint32_t correctedPC =
        getThumbMode() ? pc - THUMB_MODE_INST_SIZE * 2 : pc - ARM_MODE_INST_SIZE * 2;
    LogMsg("  PC (corrected): " << PrintHex(correctedPC));
    LogMsg("  CPSR: " << PrintHex(cpsr));
    LogMsg("  State: " << ProcessorModes::toString(getProcessorMode()));
    LogMsg("  Thumb Mode: " << (getThumbMode() ? "Thumb" : "ARM"));
    LogMsg("=======================================");
}
// ==================================================================================================
void ARM::DEBUG_dumpInstructionPipeline() {
    LogMsg("=======================================");
    LogMsg(getCPUName() << " - Instruction Pipeline:");
    LogMsg("  0 - Instruction: " << PrintHexPadded(instuctionPipeLine[0].inst, 8)
                                 << " / PC:" << PrintHexPadded(instuctionPipeLine[0].addr, 8)
                                 << ((instuctionPipeLine[0].inst == NO_INSTRUCT)
                                         ? " (No Instruction)"
                                         : ""));
    LogMsg("  1 - Instruction: " << PrintHexPadded(instuctionPipeLine[1].inst, 8)
                                 << " / PC:" << PrintHexPadded(instuctionPipeLine[1].addr, 8)
                                 << ((instuctionPipeLine[1].inst == NO_INSTRUCT)
                                         ? " (No Instruction)"
                                         : ""));
    LogMsg("  2 - Instruction: " << PrintHexPadded(instuctionPipeLine[2].inst, 8)
                                 << " / PC:" << PrintHexPadded(instuctionPipeLine[2].addr, 8)
                                 << ((instuctionPipeLine[2].inst == NO_INSTRUCT)
                                         ? " (No Instruction)"
                                         : ""));
    LogMsg("=======================================");
}
// ==================================================================================================
bool ARM::checkIfConditionPassed(ConditionMnemonics::ConditionMnemonics condition) const {
    bool Z = readBit(cpsr, Z_FLAG);
    bool C = readBit(cpsr, C_FLAG);
    bool N = readBit(cpsr, N_FLAG);
    bool V = readBit(cpsr, V_FLAG);
    switch (condition) {
        case ConditionMnemonics::EQ:
            if (Z) return true;
            LogDebug("Condition EQ not passed!");
            return false;
        case ConditionMnemonics::NE:
            if (!Z) return true;
            LogDebug("Condition NE not passed!");
            return false;
        case ConditionMnemonics::CS:
            if (C) return true;
            LogDebug("Condition CS not passed!");
            return false;
        case ConditionMnemonics::CC:
            if (!C) return true;
            LogDebug("Condition CC not passed!");
            return false;
        case ConditionMnemonics::MI:
            if (N) return true;
            LogDebug("Condition MI not passed!");
            return false;
        case ConditionMnemonics::PL:
            if (!N) return true;
            LogDebug("Condition PL not passed!");
            return false;
        case ConditionMnemonics::VS:
            if (V) return true;
            LogDebug("Condition VS not passed!");
            return false;
        case ConditionMnemonics::VC:
            if (!V) return true;
            LogDebug("Condition VC not passed!");
            return false;
        case ConditionMnemonics::HI:
            if (C && !Z) return true;
            LogDebug("Condition HI not passed!");
            return false;
        case ConditionMnemonics::LS:
            if (!C || Z) return true;
            LogDebug("Condition LS not passed!");
            return false;
        case ConditionMnemonics::GE:
            if (N == V) return true;
            LogDebug("Condition GE not passed!");
            return false;
        case ConditionMnemonics::LT:
            if (N != V) return true;
            LogDebug("Condition LT not passed!");
            return false;
        case ConditionMnemonics::GT:
            if (!Z && N == V) return true;
            LogDebug("Condition GT not passed!");
            return false;
        case ConditionMnemonics::LE:
            if (Z || N != V) return true;
            LogDebug("Condition LE not passed!");
            return false;
        case ConditionMnemonics::AL:
        case ConditionMnemonics::SPECIAL:
            return true;  // Unconditional execution.
        default:
            LogError("Unknown condition mnemonic" << condition << "!");
            return false;
    }
    return false;
}
// ==================================================================================================

}  // namespace Core
}  // namespace RedPandaDS
