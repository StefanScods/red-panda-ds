/**
 * @file arm7.cpp
 * @brief Implements ARM7TDMI
 */
#include "cpu.h"
#include "interconnect.h"

// Control print statements.
#define LOG_LEVEL 2
#include "arm7.h"
#include "logger.h"
#include "spi.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// ARM7TDMI Peripherals
// ==================================================================================================
void ARM7TDMI_RCNT::reset() {
    mode = 0;
    siIRQEnable = 0;
    soDirection = 0;
    siDirection = 0;
    sdDirection = 0;
    scDirection = 0;
    soData = 0;
    siData = 0;
    sdData = 0;
    scData = 0;
}
// ==================================================================================================
uint16_t ARM7TDMI_RCNT::read() const {
    uint16_t result = 0;
    writeBits(result, mode, 14, 15);
    writeBit(result, siIRQEnable, 8);
    writeBit(result, soDirection, 7);
    writeBit(result, siDirection, 6);
    writeBit(result, sdDirection, 5);
    writeBit(result, scDirection, 4);
    writeBit(result, soData, 3);
    writeBit(result, siData, 2);
    writeBit(result, sdData, 1);
    writeBit(result, scData, 0);
    return result;
}
// ==================================================================================================
void ARM7TDMI_RCNT::write(uint16_t data) {
    mode = readBits(data, 14, 15);
    siIRQEnable = readBit(data, 8);
    soDirection = readBit(data, 7);
    siDirection = readBit(data, 6);
    sdDirection = readBit(data, 5);
    scDirection = readBit(data, 4);
    soData = readBit(data, 3);
    siData = readBit(data, 2);
    sdData = readBit(data, 1);
    scData = readBit(data, 0);
}
// ==================================================================================================
// ARM7TDMI
// ==================================================================================================
ARM7TDMI::ARM7TDMI(BIOS* d_bios) : ARM(d_bios) {
    arm9 = false;
    // Inital SP values.
    reg[SP_REGISTER_NUM] = 0x03002F7C;
    regIRQ[0] = 0x03003F80;
    regSVC[0] = 0x03003FC0;

    // Memory Access timings. Based on https://problemkaputt.de/gbatek.htm#dsmemorytimings
    // BIOS.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::BIOS] = 1;
    // Main RAM.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 9;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 2;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 8;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 1;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 10;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 2;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 9;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::MAIN_RAM] = 1;
    // WRAM.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::WRAM] = 1;
    // I/O.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::IO] = 1;
    // VRAM.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 2;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 2;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 1;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 1;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 2;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 2;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 1;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::VRAM] = 1;
    // GBA ROM.
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 16;
    code_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 16;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 12;
    code_sequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 12;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 10;
    code_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 10;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 6;
    code_sequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 6;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 15;
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 15;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 12;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 12;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 9;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 9;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM1] = 6;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::GBAROM2] = 6;
    // GBA RAM.
    data_nonSequencial32BitAccessTimings[ARM7MemoryRegionNum::GBARAM] = 9;
    data_sequencial32BitAccessTimings[ARM7MemoryRegionNum::GBARAM] = 10;
    data_nonSequencial16BitAccessTimings[ARM7MemoryRegionNum::GBARAM] = 9;
    data_sequencial16BitAccessTimings[ARM7MemoryRegionNum::GBARAM] = 10;

    // Timer set up.
    for (int i = 0; i < NUM_TIMERS_PER_CPU; i++) {
        timers[i].bindCPU(this, i, 1,
                          ((i == (NUM_TIMERS_PER_CPU - 1)) ? nullptr : (&timers[i + 1])));
    }
}
// ==================================================================================================
ARM7TDMI::~ARM7TDMI() {
}
// ==================================================================================================
void ARM7TDMI::reset() {
    ARM::reset();

    spi.reset();
    sound.reset();
    RCNT.reset();
    rtc.reset();

    // Inital SP values.
    reg[SP_REGISTER_NUM] = 0x0380FD80;
    regIRQ[0] = 0x0380FF80;
    regSVC[0] = 0x0380FFC0;

    enableWifi = false;
    enableSpeakers = true;
}
// ==================================================================================================
busPayload ARM7TDMI::readBus(uint32_t address, uint32_t size, bool codeRead) {
    uint32_t& previousAddr = codeRead ? previousCodeAddr : previousDataAddr;
    /**
     * A sequential cycle requests a transfer to or from an address which is one word, or one
     * halfword greater than the address used in the preceding cycle
     */
    bool sequencial = address == previousAddr + 4 || address == previousAddr + 2;
    uint8_t memRegion = (address) >> 24;

    // Preform the read and determine the cycle map to read.
    cycles* cycleMapSequential = nullptr;
    cycles* cycleMapNonSequential = nullptr;
    uint32_t data;
    switch (size) {
        case (32):  // 32 Bit read.
            data = bus->read32ARM7(address);
            cycleMapSequential =
                codeRead ? code_sequencial32BitAccessTimings : data_sequencial32BitAccessTimings;
            cycleMapNonSequential = codeRead ? code_nonSequencial32BitAccessTimings
                                             : data_nonSequencial32BitAccessTimings;
            break;
        case (16):  // 16 Bit read.
            data = bus->read16ARM7(address);
            cycleMapSequential =
                codeRead ? code_sequencial16BitAccessTimings : data_sequencial16BitAccessTimings;
            cycleMapNonSequential = codeRead ? code_nonSequencial16BitAccessTimings
                                             : data_nonSequencial16BitAccessTimings;
            break;
        case (8):  // 8 Bit read.
            data = bus->read8ARM7(address);
            //  8bit data accesses have the same timings as 16bit data.
            // There are no code 8 bit accesses.
            cycleMapSequential = data_sequencial16BitAccessTimings;
            cycleMapNonSequential = data_nonSequencial16BitAccessTimings;
            break;
        default:
            LogError(size << " bit reads are currently unsupported");
            return {0, 0, 0};
    }

    // Update the previous address to this read to keep track of sequencial accesses.
    previousAddr = address;
    return {data, sequencial ? cycleMapSequential[memRegion] : cycleMapNonSequential[memRegion],
            size};
}
// ==================================================================================================
busPayload ARM7TDMI::writeBus(uint32_t address, uint32_t data, uint32_t size) {
    // Writes always relate to the previous data.
    uint32_t& previousAddr = previousDataAddr;
    /**
     * A sequential cycle requests a transfer to or from an address which is one word, or one
     * halfword greater than the address used in the preceding cycle
     */
    bool sequencial = address == previousAddr + 4 || address == previousAddr + 2;
    uint8_t memRegion = (address) >> 24;

    // Preform the read and determine the cycle map to read.
    cycles* cycleMapSequential = nullptr;
    cycles* cycleMapNonSequential = nullptr;
    switch (size) {
        case (32):  // 32 Bit write.
            bus->write32ARM7(address, data);
            cycleMapSequential = data_sequencial32BitAccessTimings;
            cycleMapNonSequential = data_nonSequencial32BitAccessTimings;
            break;
        case (16):  // 16 Bit write.
            bus->write16ARM7(address, data & 0xFFFF);
            cycleMapSequential = data_sequencial16BitAccessTimings;
            cycleMapNonSequential = data_nonSequencial16BitAccessTimings;
            break;
        case (8):
            bus->write8ARM7(address, data & 0xFF);
            //  8bit data accesses have the same timings as 16bit data.
            cycleMapSequential = data_sequencial16BitAccessTimings;
            cycleMapNonSequential = data_nonSequencial16BitAccessTimings;
            break;
        default:
            LogError(size << " bit writes are currently unsupported");
            return {0, 0, 0};
    }

    // Update the previous address to this write to keep track of sequencial accesses.
    previousAddr = address;
    return {data, sequencial ? cycleMapSequential[memRegion] : cycleMapNonSequential[memRegion],
            size};
}
// ==================================================================================================
void ARM7TDMI::doDMAStep(uint32_t source, uint32_t dest, bool fullWord) {
    uint32_t data = fullWord ? bus->read32ARM7(source) : bus->read16ARM7(source);
    fullWord ? bus->write32ARM7(dest, data) : bus->write16ARM7(dest, data);
}
// ==================================================================================================
cycles ARM7TDMI::cycle() {
    cycles cyclesRan = 0;
    justBranched = false;

    // CPU is running execute like normal.
    while (currentCycle < targetCycle) {
        // Handle execution limit.
        if (hasExecutionLimit && executionLimit <= 0 && !justHitBreakpoint) {
            hasExecutionLimit = false;
            justHitBreakpoint = true;
            break;
        }

        // Update DMA Triggers.
        handleDMATriggers();

        // Handle any pending interrupts.
        handleInterrupts();

        // Handle halted or stopped states.
        if (state != ProcessorStates::Running) {
            cyclesRan = underflowSafeSubtract(targetCycle, currentCycle);
            cyclesElapsed = cyclesRan;
            // Progress any CPU attached peripheral.
            cyclePeripherals(cyclesElapsed);

            addCyclesElapsed();
            break;
        }

        // Clear just branched indicator.
        justBranched = false;

        // Advance instuction pipeline.
        advanceInstructionPipeline();

        // Check if we hit a break point.
        if (instuctionPipeLine[0].inst != NO_INSTRUCT && !justHitBreakpoint &&
            breakpoints.contains(instuctionPipeLine[0].addr)) {
            justHitBreakpoint = true;
            break;
        }

        // Clear the just hit a breakpoint indicator.
        justHitBreakpoint = false;

        // Execute Stage.
        if (shouldExecute()) {
            // Determine if we should stall this cycle.
            bool shouldStall = false;
            MemoryAccessCheck::MemoryAccessCheck activeMemoryChecks = getActiveMemoryCheckFlags();
            if (activeMemoryChecks != MemoryAccessCheck::MEMORY_CHECK_NONE) {
                InstructionMemoryAccessPattern accessPattern =
                    getMemoryAccessPatternOfNextInstuction();
                shouldStall = shouldStallBeforeMemoryAccess(activeMemoryChecks, accessPattern);
            }
            if (shouldStall) {
                executeCooldown = 1;  // Stalling.
            } else {
                // Instruction is on the execute stage, execute a new instuction.
                executeCooldown = execute();
                // Decrement execution limit.
                if (hasExecutionLimit && executionLimit >= 0) {
                    executionLimit--;
                }
            }
        }

        // Fetch Stage.
        if (fetchCooldown == 0 && instuctionPipeLine[2].inst == NO_INSTRUCT &&
            (instuctionPipeLine[1].inst == NO_INSTRUCT ||
             instuctionPipeLine[0].inst == NO_INSTRUCT)) {
            // Instruction pipeline has space, fetch a new instuction.
            fetchCooldown = fetch();
        }

        // Determine how much to progress the CPU's cycle counter.
        if (fetchCooldown > 0 && executeCooldown > 0) {
            cyclesElapsed = std::min(fetchCooldown, executeCooldown);
        } else if (fetchCooldown > 0) {
            cyclesElapsed = fetchCooldown;
        } else if (executeCooldown > 0) {
            cyclesElapsed = executeCooldown;
        } else {
            // Catch cycles where no work is done -> filling pipeline.
            cyclesElapsed = 1;
        }
        // Progress any CPU attached peripheral.
        cyclePeripherals(cyclesElapsed);

        // Increment the cpu's current cycles based on the number of cycles elapsed.
        cyclesRan += cyclesElapsed;
        addCyclesElapsed();
    }

    return cyclesRan;
}
// ==================================================================================================
void ARM7TDMI::cyclePeripherals(cycles cyclesElapsed) {
    ARM::cyclePeripherals(cyclesElapsed);
    spi.cycle(cyclesElapsed);
}
// ==================================================================================================
uint32_t ARM7TDMI::readPOWCNT2() {
    uint32_t result = 0;
    writeBit(result, enableSpeakers, 0);
    writeBit(result, enableWifi, 0);
    return 0;
}
// ==================================================================================================
void ARM7TDMI::writePOWCNT2(uint32_t data) {
    enableSpeakers = readBit(data, 0);
    enableWifi = readBit(data, 1);
    if (enableWifi) {
        LogError("Enabling WiFi is currently unsupported!");
    }
}
// ==================================================================================================

}  // namespace Core
}  // namespace RedPandaDS
