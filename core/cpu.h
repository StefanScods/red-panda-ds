#ifndef CPU_H
#define CPU_H

#include <cstdint>
#include <queue>
#include <unordered_set>

#include "bios.h"
#include "dma.h"
#include "rtc.h"
#include "sound.h"
#include "spi.h"
#include "timer.h"
#include "types.h"
#include "utils.h"

namespace RedPandaDS {
namespace Core {

// Forward declarations.
class Interconnect;

// TODO!!! Make sure this is an invalid instruction for both CPUs
#define NO_INSTRUCT 0b11101100000000000000000000000000

#define NUM_OF_STANDARD_REGISTERS 16
#define NUM_OF_FIQ_REGISTERS 7
#define NUM_OF_SVC_REGISTERS 2
#define NUM_OF_ABT_REGISTERS 2
#define NUM_OF_IRQ_REGISTERS 2
#define NUM_OF_UND_REGISTERS 2

#define INSTUCTION_PIPELINE_LENGTH 3

// Negative Condition Flag.
#define N_FLAG 31
// Zero Condition Flag
#define Z_FLAG 30
// Carry Condition Flag
#define C_FLAG 29
// Overflow Condition Flag
#define V_FLAG 28
// Cumulative saturation Flag
#define Q_BIT 27
// Disable IRQ interrupts
#define I_BIT 7
// Disable FIQ interrupts
#define F_BIT 6
// Thumb execution state bit
#define T_BIT 5
// Mode upper bound
#define MODE_UPPER_BIT 4
// Mode lower bound
#define MODE_LOWER_BIT 0

#define SP_REGISTER_NUM 13
#define LR_REGISTER_NUM 14
#define PC_REGISTER_NUM 15

// Condition codes
// https://developer.arm.com/documentation/ddi0406/c/Application-Level-Architecture/Instruction-Details/Conditional-execution?lang=en#Chdcgdjb
namespace ConditionMnemonics {
enum ConditionMnemonics : uint8_t {
    EQ = 0b0000,
    NE = 0b0001,
    CS = 0b0010,
    CC = 0b0011,
    MI = 0b0100,
    PL = 0b0101,
    VS = 0b0110,
    VC = 0b0111,
    HI = 0b1000,
    LS = 0b1001,
    GE = 0b1010,
    LT = 0b1011,
    GT = 0b1100,
    LE = 0b1101,
    AL = 0b1110,
    SPECIAL = 0b1111
};
inline const char* toString(ConditionMnemonics code) {
    switch (code) {
        case EQ:
            return "eq";
        case NE:
            return "ne";
        case CS:
            return "cs";
        case CC:
            return "cc";
        case MI:
            return "mi";
        case PL:
            return "pl";
        case VS:
            return "vs";
        case VC:
            return "vc";
        case HI:
            return "hi";
        case LS:
            return "ls";
        case GE:
            return "ge";
        case LT:
            return "lt";
        case GT:
            return "gt";
        case LE:
            return "le";
        // Dont render these.
        case AL:
        case SPECIAL:
            return "";
        default:
            return "unknown";
    }
}
inline const char* toString(uint8_t code) {
    return toString(ConditionMnemonics(code));
}
}  // namespace ConditionMnemonics
// https://developer.arm.com/documentation/ddi0406/c/System-Level-Architecture/The-System-Level-Programmers--Model/ARM-processor-modes-and-ARM-core-registers/Program-Status-Registers--PSRs-?lang=en#CIHBFGJG
namespace ProcessorModes {
enum ProcessorModes : uint8_t {
    User = 0b10000,
    FIQ = 0b10001,
    IRQ = 0b10010,
    Supervisor = 0b10011,
    Abort = 0b10111,
    Undefined = 0b11011,
    System = 0b11111,
};
inline const char* toString(ProcessorModes mode) {
    switch (mode) {
        case User:
            return "User";
        case FIQ:
            return "FIQ";
        case IRQ:
            return "IRQ";
        case Supervisor:
            return "Supervisor";
        case Abort:
            return "Abort";
        case Undefined:
            return "Undefined";
        case System:
            return "System";
        default:
            return "Unknown";
    }
}
}  // namespace ProcessorModes

namespace ProcessorStates {
enum ProcessorStates : uint8_t { Running = 0, Halted, Stopped };
inline const char* toString(ProcessorStates mode) {
    switch (mode) {
        case Running:
            return "Running";
        case Halted:
            return "Halted";
        case Stopped:
            return "Stopped";
        default:
            return "Unknown";
    }
}
}  // namespace ProcessorStates

struct PipelineStage {
    uint32_t inst = NO_INSTRUCT;
    uint32_t addr = 0;
};

namespace InterruptFlags {
enum InterruptFlags : uint8_t {
    LCD_VBlank = 0,
    LCD_HBlank = 1,
    LCD_VCounterMatch = 2,
    Timer0Overflow = 3,
    Timer1Overflow = 4,
    Timer2Overflow = 5,
    Timer3Overflow = 6,
    SIO_RTC = 7,
    DMA0 = 8,
    DMA1 = 9,
    DMA2 = 10,
    DMA3 = 11,
    Keypad = 12,
    GBA_Slot = 13,
    IPC_Sync = 16,
    IPC_SendFIFOEmpty = 17,
    IPC_RecvFIFONotEmpty = 18,
    NDS_SlotTransferComplete = 19,
    NDS_SlotIREQ_MC = 20,
    GeometryFIFO = 21,
    ScreensUnfolding = 22,
    SPI = 23,
    Wifi = 24,
};
}

extern std::vector<std::string> g_regNames;

// Used in Bus Contention logic.
namespace MemoryAccessCheck {
enum MemoryAccessCheck : uint8_t {
    MEMORY_CHECK_NONE = 0,
    MEMORY_CHECK_DMA = 1 << 0,
};
inline MemoryAccessCheck& operator|=(MemoryAccessCheck& lhs, MemoryAccessCheck rhs) {
    lhs = static_cast<MemoryAccessCheck>(lhs | rhs);
    return lhs;
}
}  // namespace MemoryAccessCheck
struct MemoryAccessPacket {
    uint32_t addr;
    uint32_t size;
    bool write;
};
struct InstructionMemoryAccessPattern {
    MemoryAccessPacket accesses[2];
    uint8_t count = 0;

    void addAccess(uint32_t addr, uint32_t size, bool write);
};

// ==================================================================================================
// Base CPU class.
// ==================================================================================================
/**
 * @brief The base CPU object to implement common logic shared between the NDS's
 * two CPUs.
 */
class ARM {
protected:
    bool arm9 = false;
    Interconnect* bus = nullptr;
    BIOS* bios = nullptr;
    ARM* sisterCPU = nullptr;

    ProcessorStates::ProcessorStates state;

    uint32_t reg[NUM_OF_STANDARD_REGISTERS];
    uint32_t cpsr;
    // Banked registers.
    uint32_t spsrFIQ;
    uint32_t regFIQ[NUM_OF_FIQ_REGISTERS];
    uint32_t spsrSVC;
    uint32_t regSVC[NUM_OF_SVC_REGISTERS];
    uint32_t spsrABT;
    uint32_t regABT[NUM_OF_ABT_REGISTERS];
    uint32_t spsrIRQ;
    uint32_t regIRQ[NUM_OF_IRQ_REGISTERS];
    uint32_t spsrUND;
    uint32_t regUND[NUM_OF_UND_REGISTERS];

    // Active registers.
    uint32_t* activeRegs[NUM_OF_STANDARD_REGISTERS] = {
        &(reg[0]),  &(reg[1]),  &(reg[2]),  &(reg[3]), &(reg[4]),  &(reg[5]),
        &(reg[6]),  &(reg[7]),  &(reg[8]),  &(reg[9]), &(reg[10]), &(reg[11]),
        &(reg[12]), &(reg[13]), &(reg[14]), &(reg[15])};
    uint32_t* spsr = nullptr;

    // Program counter maps to the 15th standard register in all modes.
    inline uint32_t& pc() { return *activeRegs[PC_REGISTER_NUM]; }
    // Link register maps to the 14th register.
    inline uint32_t& lr() { return *activeRegs[LR_REGISTER_NUM]; }
    // Stack pointer maps to the 13th register.
    inline uint32_t& sp() { return *activeRegs[SP_REGISTER_NUM]; }

    // Other regs.
    uint8_t postBoot;

    // Keep track of the component's cycle time.
    cycles fetchCooldown = 0;
    cycles executeCooldown = 0;
    cycles cyclesElapsed = 0;
    cycles currentCycle = 0;
    cycles targetCycle = 0;
    bool hasExecutionLimit = 0;
    int32_t executionLimit = 0;
    bool justBranched = false;
    bool justHitBreakpoint = false;

    // Used to keep track of sequencial vs non sequencial accesss.
    uint32_t previousCodeAddr = 0;
    uint32_t previousDataAddr = 0;

    std::queue<PipelineStage> instructionQueue;
    PipelineStage instuctionPipeLine[INSTUCTION_PIPELINE_LENGTH];

    // Cycle timing map.
    cycles code_sequencial32BitAccessTimings[0x100] = {0xFF};
    cycles code_nonSequencial32BitAccessTimings[0x100] = {0xFF};
    cycles code_sequencial16BitAccessTimings[0x100] = {0xFF};
    cycles code_nonSequencial16BitAccessTimings[0x100] = {0xFF};
    cycles data_sequencial32BitAccessTimings[0x100] = {0xFF};
    cycles data_nonSequencial32BitAccessTimings[0x100] = {0xFF};
    cycles data_sequencial16BitAccessTimings[0x100] = {0xFF};
    cycles data_nonSequencial16BitAccessTimings[0x100] = {0xFF};
    cycles cacheMissPenaltyTimings[0x100] = {0xFF};
    cycles cacheWriteBackPenaltyTimings[0x100] = {0xFF};

    // Inter Process Communication.
    static const int IPCFIFO_SIZE = 16;
    uint32_t IPCSYNC;
    uint32_t* remote_IPCSYNC;
    uint32_t IPCFIFOCNT;
    uint32_t* remote_IPCFIFOCNT;
    std::queue<uint32_t> IPCFIFOSEND;
    std::queue<uint32_t>* IPCFIFORECV;

    // Interrupt control.
    bool IME;
    uint32_t IE;
    uint32_t IF;

    // DMA.
    DMAController dmaController;
    // Timer.
    Timer timers[NUM_TIMERS_PER_CPU];

    // Breakpoints.
    std::unordered_set<uint32_t> breakpoints;

    /**
     * @brief adds the current value of `cyclesElapsed` to the `currentCycle` and reduces fetch
     * and execute cooldowns. Zeros `cyclesElapsed`.
     *
     */
    inline void addCyclesElapsed() {
        currentCycle += cyclesElapsed;
        fetchCooldown = underflowSafeSubtract(fetchCooldown, cyclesElapsed);
        executeCooldown = underflowSafeSubtract(executeCooldown, cyclesElapsed);
        cyclesElapsed = 0;
    }

public:
    ARM(BIOS* d_bios);
    ~ARM();

    friend class Interconnect;
    friend class BIOS;
    friend class NDS_BIOS;

    /**
     * @brief Get the name of the CPU.
     *
     * @return std::string
     */
    virtual std::string getCPUName() { return "ARM"; }

    /**
     * @brief Returns true if this CPU implements arm7.
     */
    bool isARM7() { return !arm9; }
    /**
     * @brief Returns true if this CPU implements arm9.
     */
    bool isARM9() { return arm9; }

    /**
     * @brief Set all vars back to their initial value.
     */
    virtual void reset();

    /**
     * @brief True if the CPU is in a state where it can safely execute.
     *
     * @return bool
     */
    bool shouldExecute() const;

    /**
     * @brief Execute the instruction at instuctionPipeLine[0]. This clears instuctionPipeLine[0].
     *  Returns the number of cycles the execution took.
     *
     * @return cycles
     */
    virtual cycles execute();

    /**
     * @brief Execute the instruction at instuctionPipeLine[0] during ARM Mode.
     *
     * @return cycles
     */
    virtual cycles ARM_execute();

    /**
     * @brief Execute the instruction at instuctionPipeLine[0] during THUMB Mode.
     *
     * @return cycles
     */
    virtual cycles THUMB_execute();

    /**
     * @brief Fetch the next instuction. This increments PC and fills
     * instuctionPipeLine[2]. Returns the number of cycles the fetching took.
     *
     * @return cycles
     */
    virtual cycles fetch();

    /**
     * @brief Main cycle logic of the module.
     *
     * @return cycles
     */
    virtual cycles cycle();

    /**
     * @brief Cycles all peripherals (DMA, timers) attached to this CPU.
     *
     * @param cyclesElapsed Number of cycles to advance peripherals.
     */
    virtual void cyclePeripherals(cycles cyclesElapsed);

    /**
     * @brief Keep cycling until the next instuction is executed. Cycle behaviour may not be
     * correct so use for testing.
     *
     * @param numExecutions The number of time to fetch and execute
     *
     * @return cycles
     */
    cycles fetchAndExecute(int numExecutions = 1);

    /**
     * @brief Clear the instruction pipeline.
     */
    void clearInstructionPipeline();

    /**
     * @brief Move the instruction pipeline by one stage.
     */
    void advanceInstructionPipeline();

    /**
     * @brief Removes any breakpoints from the CPU,
     */
    void clearBreakpoints() { breakpoints.clear(); }

    /**
     * @brief Sets a new group of breakpoints.
     *
     * @param newBreakpoints Breakpoints to set.
     */
    void setBreakpoints(std::unordered_set<uint32_t> newBreakpoints) {
        breakpoints = std::move(newBreakpoints);
    }
    /**
     * @brief Returns `true` if the CPU hit a breakpoint and the core should pause.
     */
    bool hitBreakpoint() { return justHitBreakpoint; }

    /**
     * @brief Debug function to force PC to a value.
     * @param value
     */
    void setPC(uint32_t value) {
        pc() = value;
        clearInstructionPipeline();
    }

    /**
     * @brief Gets the address of the next instruction to execute.
     *
     * @return `uint32_t`
     */
    uint32_t getAddrOfNextInstructionToExecute() const;

    /**
     * @brief Read a register value.
     * @param regNum (0-15)
     */
    uint32_t readReg(uint32_t regNum) const { return *activeRegs[regNum]; }
    /**
     * @brief Read a register value form a specific mode.
     *
     * @param mode The mode to read from.
     * @param regNum (0-15) (16 - CPSR) (17 - SPSR)
     */
    uint32_t readModeReg(ProcessorModes::ProcessorModes mode, uint32_t regNum) const;

    /**
     * @brief Write to a register.
     * @param regNum (0-15)
     * @param data Data to write
     */
    void writeReg(uint32_t regNum, uint32_t data) { *activeRegs[regNum] = data; }

    /**
     * @brief Read a cpu flag value.
     * @param flagBit
     */
    bool readFlag(uint32_t flagBit) const { return readBit(cpsr, flagBit); }

    /**
     * @brief Write to a cpu flag value.
     * @param flagBit
     */
    void setFlag(uint32_t flagBit, bool data) { writeBit(cpsr, data, flagBit); }

    /**
     * @brief Get the current processor state.
     *
     * @return `ProcessorStates::ProcessorStates`
     */
    ProcessorStates::ProcessorStates getProcessorState() { return state; }
    /**
     * @brief Set the current processor state.
     *
     * @param state State to switch too.
     */
    void setProcessorState(ProcessorStates::ProcessorStates d_state);

    /**
     * @brief Get the current processor mode.
     *
     * @return `ProcessorModes::ProcessorModes`
     */
    ProcessorModes::ProcessorModes getProcessorMode() {
        return ProcessorModes::ProcessorModes(cpsr & 0x1F);
    }
    /**
     * @brief Set the current processor mode.
     *
     * @param mode Mode to switch too.
     */
    void setProcessorMode(ProcessorModes::ProcessorModes mode);

    /**
     * @brief Get whether the processor is in thumb mode.
     *
     * @return `bool`
     */
    bool getThumbMode() const { return readBit(cpsr, T_BIT); }

    /**
     * @brief Set the processor's thumb mode.
     *
     * @param mode `True` if targeting thumb mode.
     */
    void setThumbMode(bool thumb) { return writeBit(cpsr, thumb, T_BIT); }

    /**
     * @brief Write to the SPSR. Will do nothing if SPSR is not
     * supported in the current mode.
     *
     * @param data The data to write.
     */
    void setSPSR(uint32_t data) {
        if (spsr == nullptr) return;
        *spsr = data;
    }

    /**
     * @brief Read from the SPSR. Will always return 0 if SPSR is
     *  not supported in the current mode.
     *
     * @return `uint32_t`
     */
    uint32_t readSPSR() const {
        if (spsr == nullptr) return 0;
        return *spsr;
    }

    /**
     * @brief Write to the CPSR.
     *
     * @param data The data to write.
     */
    void setCPSR(uint32_t data);

    /**
     * @brief Read from the CPSR.
     *
     * @return `uint32_t`
     */
    uint32_t readCPSR() const { return cpsr; }

    /**
     * @brief Write to the APSR.
     *
     * @param data The data to write.
     */
    void setAPSR(uint32_t data);

    /**
     * @brief Read from the APSR.
     *
     * @return `uint32_t`
     */
    uint32_t readAPSR() const { return cpsr & 0xF0000000; }

    /**
     * @brief Read from the IPCSYNC.
     *
     * @return `uint32_t`
     */
    uint32_t readIPCSYNC();
    /**
     * @brief Write to the IPCSYNC.
     *
     * @param data The data to write.
     */
    void writeIPCSYNC(uint32_t data);

    /**
     * @brief Read from the IPCFIFOCNT.
     *
     * @return `uint32_t`
     */
    uint32_t readIPCFIFOCNT();
    /**
     * @brief Write to the IPCFIFOCNT.
     *
     * @param data The data to write.
     */
    void writeIPCFIFOCNT(uint32_t data);
    /**
     * @brief Write to the IPCFIFOSEND.
     *
     * @param data The data to write.
     */
    void writeIPCFIFOSEND(uint32_t data);
    /**
     * @brief Read from the IPCFIFORECV.
     *
     * @return `uint32_t`
     */
    uint32_t readIPCFIFORECV();

    /**
     * @brief Write to the IME.
     *
     * @param data The data to write.
     */
    void writeIME(uint32_t data) { IME = (data & 0b1); }
    /**
     * @brief Read from the IME.
     *
     * @return `uint32_t`
     */
    uint32_t readIME() { return IME & 0b1; }

    /**
     * @brief Write to the IE.
     *
     * @param data The data to write.
     */
    void writeIE(uint32_t data) { IE = data; }
    /**
     * @brief Read from the IE.
     *
     * @return `uint32_t`
     */
    uint32_t readIE() { return IE; }

    /**
     * @brief Write to the IF.
     *
     * @param data The data to write.
     */
    void writeIF(uint32_t data) { IF &= ~data; }
    /**
     * @brief Read from the IF.
     *
     * @return `uint32_t`
     */
    uint32_t readIF() { return IF; }

    // DMA.
    /**
     * @brief Write to a DMA channel's source address.
     *
     * @param channel DMA channel number (0-3).
     * @param address Source address bit pattern to write.
     */
    void writeDMASourceAddress(uint32_t channel, uint32_t address);
    /**
     * @brief Read a DMA channel's source address.
     *
     * @param channel DMA channel number (0-3).
     *
     * @return `uint32_t`
     */
    uint32_t readDMASourceAddress(uint32_t channel);
    /**
     * @brief Write to a DMA channel's destination address.
     *
     * @param channel DMA channel number (0-3).
     * @param address Destination address bit pattern to write.
     */
    void writeDMADestAddress(uint32_t channel, uint32_t address);
    /**
     * @brief Read a DMA channel's destination address.
     *
     * @param channel DMA channel number (0-3).
     *
     * @return `uint32_t`
     */
    uint32_t readDMADestAddress(uint32_t channel);
    /**
     * @brief Write to a DMA channel's control register.
     *
     * @param channel DMA channel number (0-3).
     * @param value Value to write.
     * @param low True to write the low halfword, false for the high halfword.
     */
    virtual void writeDMAControl(uint32_t channel, uint32_t value, bool low);
    /**
     * @brief Read from a DMA channel's control register.
     *
     * @param channel DMA channel number (0-3).
     * @param low True to write the low halfword, false for the high halfword.
     *
     * @return `uint16_t`
     */
    virtual uint16_t readDMAControl(uint32_t channel, bool low);

    /**
     * @brief Handles any pending DMA triggers.
     */
    virtual void handleDMATriggers();

    /**
     * @brief Returns the currently active DMA channel. Returns -1 if no channel is active.
     *
     * @return `int`
     */
    int getActiveDMAChannel() const;

    /**
     * @brief Gets the cycle cost of the next DMA transfer step.
     *
     * @param source The source address for the DMA step.
     * @param dest The destination address for the DMA step.
     * @param first True if this is the first step of the DMA transfer.
     * @param fullWord True if transferring a full word (32-bit), false for halfword (16-bit).
     * @return `uint32_t`
     */
    uint32_t getCostOfNextDMAStep(uint32_t source, uint32_t dest, bool first, bool fullWord) const;

    /**
     * @brief Performs a single DMA transfer step on the bus.
     *
     * @param source The source address to read from.
     * @param dest The destination address to write to.
     * @param fullWord True to transfer a full word (32-bit), false for halfword (16-bit).
     */
    virtual void doDMAStep(uint32_t source, uint32_t dest, bool fullWord);

    /**
     * @brief Calculates the next source address for a DMA channel.
     *
     * @param targetedChannel Reference to the DMA channel configuration.
     * @return `uint32_t`
     */
    uint32_t getDMAsNextSourceAddr(DMAChannelConfig& targetedChannel) const;

    /**
     * @brief Calculates the next destination address for a DMA channel.
     *
     * @param targetedChannel Reference to the DMA channel configuration.
     * @return `uint32_t`
     */
    uint32_t getDMAsNextDestinationAddr(DMAChannelConfig& targetedChannel) const;

    /**
     * @brief Progresses DMA transfers by the specified number of cycles.
     *
     * @param numCycles Number of cycles to advance DMA.
     */
    virtual void progressDMA(cycles numCycles);

    /**
     * @brief Returns the active memory access check flags.
     *
     * @return `MemoryAccessCheck::MemoryAccessCheck`
     */
    virtual MemoryAccessCheck::MemoryAccessCheck getActiveMemoryCheckFlags() const;

    /**
     * @brief Extracts the effective address from an instruction.
     *
     * @param instruction The instruction to decode.
     * @return `uint32_t`
     */
    uint32_t extractAddressFromInstruction(uint32_t instruction) const;

    /**
     * @brief Determines the memory access pattern of a THUMB single data transfer instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_THUMB_SingleData(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of a THUMB PUSH or POP instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_THUMB_PushPop(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of a THUMB block data transfer instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_THUMB_BlockData(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of a THUMB instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_THUMB(uint32_t instruction,
                                                  InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of an ARM halfword transfer instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_ARM_HalfWord(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of an ARM single data transfer instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_ARM_SingleData(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of an ARM block data transfer instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_ARM_BlockData(
        uint32_t instruction, InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Determines the memory access pattern of an ARM instruction.
     *
     * @param instruction The instruction to decode.
     * @param pattern Reference to the memory access pattern.
     */
    void getMemoryAccessPatternOfInstuction_ARM(uint32_t instruction,
                                                InstructionMemoryAccessPattern& pattern) const;
    /**
     * @brief Gets the memory access pattern of the next instruction.
     *
     * @return `InstructionMemoryAccessPattern`
     */
    virtual InstructionMemoryAccessPattern getMemoryAccessPatternOfNextInstuction() const;

    /**
     * @brief Checks whether an active DMA transfer stalls a memory access.
     *
     * @param check Memory access check flags.
     * @param access Memory access packet.
     * @return `bool`
     */
    bool shouldStallBeforeMemoryAccess_DMA(MemoryAccessCheck::MemoryAccessCheck check,
                                           const MemoryAccessPacket& access) const;
    /**
     * @brief Checks whether a memory access must stall.
     *
     * @param check Memory access check flags.
     * @param access Memory access packet.
     * @return `bool`
     */
    bool shouldStallBeforeMemoryAccess(MemoryAccessCheck::MemoryAccessCheck check,
                                       const MemoryAccessPacket& access) const;
    /**
     * @brief Checks whether any memory access in an instruction's access pattern must stall.
     *
     * @param check Memory access check flags.
     * @param pattern Instruction memory access pattern.
     * @return `bool`
     */
    bool shouldStallBeforeMemoryAccess(MemoryAccessCheck::MemoryAccessCheck check,
                                       const InstructionMemoryAccessPattern& pattern) const;

    /**
     * @brief Checks whether an instruction fetch must stall.
     *
     * @param check Memory access check flags.
     * @return `bool`
     */
    bool shouldStallBeforeFetch(MemoryAccessCheck::MemoryAccessCheck check) const;

    /**
     * @brief Read the bus.
     *
     * @param address Address to read. Address should be word-aligned for 32bit reads or
     * halfword-aligned for 16 bit reads.
     * @param size Size of data to fetch in bits (32, 16, or 8). Default is 32 bits.
     * @param codeRead Whether this read is apart of an opcode fetch. Effects cycle time.
     * @return busPayload
     */
    virtual busPayload readBus(uint32_t address, uint32_t size = 32, bool codeRead = false);

    /**
     * @brief Write to the bus.
     *
     * @param address Address to write. Address should be word-aligned for 32bit writes or
     * halfword-aligned for 16 bit writes.
     * @param data The data to write.
     * @param size Size of data to write in bits (32, 16, or 8). Default is 32 bits.
     * @return busPayload
     */
    virtual busPayload writeBus(uint32_t address, uint32_t data, uint32_t size = 32);

    /**
     * @brief Sets the `bus` property to the supplied argument. This function must be called
     * before any execution takes place.
     *
     * @param d_bus The interconnect to "connect" to.
     */
    void connectToInterconnect(Interconnect* d_bus) { bus = d_bus; }

    /**
     * @brief Connect's to a sister CPU. This function must be called
     * before any execution takes place.
     *
     * @param d_bus The CPU to "connect" to.
     */
    void connectToSisterCPU(ARM* d_sisterCPU);

    /**
     * @brief Sets the target number of cycles -> determines how long to execute for.
     *
     * @param target Target number of cycles to set this component too.
     */
    void setTargetCycle(cycles target) { targetCycle = target; }

    /**
     * @brief Sets the target number of executions before hitting a "breakpoint".
     *
     * @param target Target number of executions to run before pausing the core.
     */
    void setExecutionLimit(uint32_t target) {
        hasExecutionLimit = true;
        executionLimit = target;
    }
    /**
     * @brief Clears the target number of executions before hitting a "breakpoint".
     */
    void clearExecutionLimit() {
        hasExecutionLimit = false;
        executionLimit = 0;
    }

    /**
     * @brief Given the current state of the CPU flags, check if a condition is passed. Returns
     * `true` if the condition passed.
     *
     * @param condition The mnemonic of the condition to check.
     *
     * @return `bool`
     */
    bool checkIfConditionPassed(ConditionMnemonics::ConditionMnemonics condition) const;

    /**
     * @brief Update the CPU after a processor mode change has occurred.
     */
    void handleProcessorModeChange();

    /**
     * @brief Updates PC + performs any processing after PC has been updated.
     *
     * @param dest The new address to branch to.
     * @param exchange If the processor should change modes after a branch.
     */
    void branch(uint32_t dest, bool exchange = true);

    /**
     * @brief Call after updating an arbitrary reg to ensure writes to PC are handled correctly.
     *
     * @param destReg The register being updated. No op if dest register is not the PC.
     * @param setFlags True if this op updates the flags. Used to update spsr when active.
     */
    void fixupIfTargetingPC(uint32_t destReg, bool setFlags);

    /**
     * @brief Check if the passed operand saturates the given bitwidth. If saturated, returns the
     * saturated value and sets the Q flag. If the value does not saturate, the operand will return
     * and the Q flag will be untouched (remain 0 or 1).
     *
     * @param operand Value to check saturation.
     * @param bitSize The number of bits implementing the integer.
     *
     * @return `int64_t`
     */
    int64_t signedSaturatedQ(int64_t operand, uint8_t bitSize);

    /**
     * @brief Gets the address the CPU branches to when an IRQ is taken.
     *
     * @return `uint32_t`
     */
    virtual uint32_t getIRQVectorAddress();
    /**
     * @brief Reads the user-defined IRQ handler address from memory.
     *
     * @return `busPayload`
     */
    virtual busPayload getIRQHandlerAddress();

    /**
     * @brief Raises an interrupt request for the given source.
     *
     * @param id Interrupt source/bit number to set in IF.
     */
    void interruptRequest(InterruptFlags::InterruptFlags id);

    /**
     * @brief Handles a pending IRQ if one is enabled and unmasked.
     */
    void handleInterrupts();

    /**
     * @brief Debug function to programmatically pause emulation execution. The pause takes effect
     * after the current instruction is executed.
     */
    void DEBUG_pauseExecution();
    /**
     * @brief Debug function to dump the current CPU state.
     */
    void DEBUG_dumpCPUState();
    /**
     * @brief Debug function to dump the current instruction pipeline.
     */
    void DEBUG_dumpInstructionPipeline();

    // =============================================================================================
    // ARM Instruction set.
    // =============================================================================================
    // Invalid instruction.
    cycles ARM_UNDEFINED_INST(uint32_t instruct);
    // Decode helpers.
    cycles ARM_dataProcessingDecodeAndExecute(uint32_t instruct, uint8_t cond);
    cycles ARM_loadStoreDecodeAndExecute(uint32_t instruct, uint8_t cond);
    cycles ARM_branchAndBlockDataTransferDecodeAndExecute(uint32_t instruct, uint8_t cond);
    cycles ARM_coprocessorAndSupervisorDecodeAndExecute(uint32_t instruct, uint8_t cond);
    // Data category.
    cycles ARM_AND(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_AND_REG(uint32_t instruct);
    cycles ARM_AND_REG_SHIFT(uint32_t instruct);
    cycles ARM_AND_IMM(uint32_t instruct);
    cycles ARM_EOR(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_EOR_REG(uint32_t instruct);
    cycles ARM_EOR_REG_SHIFT(uint32_t instruct);
    cycles ARM_EOR_IMM(uint32_t instruct);
    cycles ARM_SUB(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool setFlags);
    cycles ARM_SUB_REG(uint32_t instruct);
    cycles ARM_SUB_REG_SHIFT(uint32_t instruct);
    cycles ARM_SUB_IMM(uint32_t instruct);
    cycles ARM_RSB(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool setFlags);
    cycles ARM_RSB_REG(uint32_t instruct);
    cycles ARM_RSB_REG_SHIFT(uint32_t instruct);
    cycles ARM_RSB_IMM(uint32_t instruct);
    cycles ARM_ADD(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool setFlags);
    cycles ARM_ADD_REG(uint32_t instruct);
    cycles ARM_ADD_REG_SHIFT(uint32_t instruct);
    cycles ARM_ADD_IMM(uint32_t instruct);
    cycles ARM_ADC(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_ADC_REG(uint32_t instruct);
    cycles ARM_ADC_REG_SHIFT(uint32_t instruct);
    cycles ARM_ADC_IMM(uint32_t instruct);
    cycles ARM_SBC(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_SBC_REG(uint32_t instruct);
    cycles ARM_SBC_REG_SHIFT(uint32_t instruct);
    cycles ARM_SBC_IMM(uint32_t instruct);
    cycles ARM_RSC(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_RSC_REG(uint32_t instruct);
    cycles ARM_RSC_REG_SHIFT(uint32_t instruct);
    cycles ARM_RSC_IMM(uint32_t instruct);
    cycles ARM_TST(uint32_t opp1, uint32_t opp2, bool carry);
    cycles ARM_TST_REG(uint32_t instruct);
    cycles ARM_TST_REG_SHIFT(uint32_t instruct);
    cycles ARM_TST_IMM(uint32_t instruct);
    cycles ARM_TEQ(uint32_t opp1, uint32_t opp2, bool carry);
    cycles ARM_TEQ_REG(uint32_t instruct);
    cycles ARM_TEQ_REG_SHIFT(uint32_t instruct);
    cycles ARM_TEQ_IMM(uint32_t instruct);
    cycles ARM_CMP(uint32_t opp1, uint32_t opp2);
    cycles ARM_CMP_REG(uint32_t instruct);
    cycles ARM_CMP_REG_SHIFT(uint32_t instruct);
    cycles ARM_CMP_IMM(uint32_t instruct);
    cycles ARM_CMN(uint32_t opp1, uint32_t opp2);
    cycles ARM_CMN_REG(uint32_t instruct);
    cycles ARM_CMN_REG_SHIFT(uint32_t instruct);
    cycles ARM_CMN_IMM(uint32_t instruct);
    cycles ARM_ORR(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_ORR_REG(uint32_t instruct);
    cycles ARM_ORR_REG_SHIFT(uint32_t instruct);
    cycles ARM_ORR_IMM(uint32_t instruct);
    cycles ARM_MOV(uint32_t desReg, uint32_t srcValue, bool carry, bool setFlags);
    cycles ARM_MOV_REG(uint32_t instruct);
    cycles ARM_MOV_REG_SHIFT(uint32_t instruct);
    cycles ARM_MOV_IMM(uint32_t instruct);
    cycles ARM_BIC(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles ARM_BIC_REG(uint32_t instruct);
    cycles ARM_BIC_REG_SHIFT(uint32_t instruct);
    cycles ARM_BIC_IMM(uint32_t instruct);
    cycles ARM_MVN(uint32_t desReg, uint32_t opp1, bool carry, bool setFlags);
    cycles ARM_MVN_REG(uint32_t instruct);
    cycles ARM_MVN_REG_SHIFT(uint32_t instruct);
    cycles ARM_MVN_IMM(uint32_t instruct);
    cycles ARM_MUL(uint32_t instruct);
    cycles ARM_MLA(uint32_t instruct);
    cycles ARM_UMAAL(uint32_t instruct);
    cycles ARM_MLS(uint32_t instruct);
    cycles ARM_UMULL(uint32_t instruct);
    cycles ARM_UMLAL(uint32_t instruct);
    cycles ARM_SMULL(uint32_t instruct);
    cycles ARM_SMLAL(uint32_t instruct);
    cycles ARM_SMLABB(uint32_t instruct);
    cycles ARM_SMLABT(uint32_t instruct);
    cycles ARM_SMLATB(uint32_t instruct);
    cycles ARM_SMLATT(uint32_t instruct);
    cycles ARM_SMLAWB(uint32_t instruct);
    cycles ARM_SMLAWT(uint32_t instruct);
    cycles ARM_SMLA(uint32_t desReg, int32_t opp1, int32_t opp2, int32_t addend);
    cycles ARM_SMULBB(uint32_t instruct);
    cycles ARM_SMULBT(uint32_t instruct);
    cycles ARM_SMULTB(uint32_t instruct);
    cycles ARM_SMULTT(uint32_t instruct);
    cycles ARM_SMULWB(uint32_t instruct);
    cycles ARM_SMULWT(uint32_t instruct);
    cycles ARM_SMUL(uint32_t desReg, int32_t opp1, int32_t opp2);
    cycles ARM_SMLALBB(uint32_t instruct);
    cycles ARM_SMLALBT(uint32_t instruct);
    cycles ARM_SMLALTB(uint32_t instruct);
    cycles ARM_SMLALTT(uint32_t instruct);
    cycles ARM_SMLAL(uint32_t desRegLow, uint32_t desRegHigh, int64_t opp1, int64_t opp2,
                     int64_t addend);
    cycles ARM_MRS(uint32_t instruct);
    cycles ARM_MSR_REG(uint32_t instruct);
    cycles ARM_MSR_IMM(uint32_t instruct);
    cycles ARM_MSR(bool readSPSR, uint32_t value, uint32_t maskBits);
    cycles ARM_CLZ(uint32_t instruct);
    cycles ARM_QADD(uint32_t instruct);
    cycles ARM_QSUB(uint32_t instruct);
    cycles ARM_QDADD(uint32_t instruct);
    cycles ARM_QDSUB(uint32_t instruct);
    // Load and store category.
    cycles ARM_STR(uint32_t srcReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                   bool wback);
    cycles ARM_STRT(uint32_t srcReg, uint32_t baseReg, uint32_t offset, bool add);
    cycles ARM_STRB(uint32_t srcReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                    bool wback);
    cycles ARM_STRBT(uint32_t srcReg, uint32_t baseReg, uint32_t offset, bool add);
    cycles ARM_LDR(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                   bool wback);
    cycles ARM_LDRT(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool add);
    cycles ARM_LDRB(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                    bool wback);
    cycles ARM_LDRBT(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool add);
    cycles ARM_STRH_REG(uint32_t instruct);
    cycles ARM_STRH_IMM(uint32_t instruct);
    cycles ARM_STRH(uint32_t srcReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                    bool wback);
    cycles ARM_STRD_REG(uint32_t instruct);
    cycles ARM_STRD_IMM(uint32_t instruct);
    cycles ARM_STRD(uint32_t srcReg1, uint32_t srcReg2, uint32_t baseReg, uint32_t offset, bool pre,
                    bool add, bool wback);
    cycles ARM_LDRH_REG(uint32_t instruct);
    cycles ARM_LDRH_IMM(uint32_t instruct);
    cycles ARM_LDRH(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                    bool wback);
    cycles ARM_LDRD_REG(uint32_t instruct);
    cycles ARM_LDRD_IMM(uint32_t instruct);
    cycles ARM_LDRD(uint32_t desReg1, uint32_t desReg2, uint32_t baseReg, uint32_t offset, bool pre,
                    bool add, bool wback);
    cycles ARM_LDRSB_REG(uint32_t instruct);
    cycles ARM_LDRSB_IMM(uint32_t instruct);
    cycles ARM_LDRSB(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                     bool wback);
    cycles ARM_LDRSH_REG(uint32_t instruct);
    cycles ARM_LDRSH_IMM(uint32_t instruct);
    cycles ARM_LDRSH(uint32_t desReg, uint32_t baseReg, uint32_t offset, bool pre, bool add,
                     bool wback);
    cycles ARM_STMIA(uint32_t instruct);
    cycles ARM_STMIB(uint32_t instruct);
    cycles ARM_STMI(uint32_t baseReg, uint32_t registerList, bool pre, bool wback);
    cycles ARM_STMDA(uint32_t instruct);
    cycles ARM_STMDB(uint32_t instruct);
    cycles ARM_STMD(uint32_t baseReg, uint32_t registerList, bool pre, bool wback);
    cycles ARM_STM_USER_REG(uint32_t instruct);
    cycles ARM_LDMIA(uint32_t instruct);
    cycles ARM_LDMIB(uint32_t instruct);
    cycles ARM_LDMI(uint32_t baseReg, uint32_t registerList, bool pre, bool wback);
    cycles ARM_LDMDA(uint32_t instruct);
    cycles ARM_LDMDB(uint32_t instruct);
    cycles ARM_LDMD(uint32_t baseReg, uint32_t registerList, bool pre, bool wback);
    cycles ARM_LDM_USER_REG(uint32_t instruct);
    cycles ARM_SWP(uint32_t instruct);
    cycles ARM_SWPB(uint32_t instruct);
    // Branch category.
    cycles ARM_B(uint32_t instruct);
    cycles ARM_BL(uint32_t instruct);
    cycles ARM_BLX_REG(uint32_t instruct);
    cycles ARM_BLX_IMM(uint32_t instruct);
    cycles ARM_BX(uint32_t instruct);
    // Misc category.
    cycles ARM_BKPT(uint32_t instruct);
    cycles ARM_SVC(uint32_t instruct);
    cycles ARM_MCRR(uint32_t instruct);
    cycles ARM_MCR(uint32_t instruct);
    cycles ARM_MRRC(uint32_t instruct);
    cycles ARM_MRC(uint32_t instruct);
    cycles ARM_STC(uint32_t instruct);
    cycles ARM_LDC(uint32_t instruct);
    cycles ARM_CDP(uint32_t instruct);
    // =============================================================================================
    // Thumb Instruction set.
    // =============================================================================================
    // Invalid instruction.
    cycles THUMB_UNDEFINED_INST(uint32_t instruct);
    // Decode helpers.
    cycles THUMB_32BitWideDecodeAndExecute(uint32_t instruct);
    cycles THUMB_32BitWide_branchesAndMiscControlDecodeAndExecute(uint32_t instruct);
    cycles THUMB_shiftAddSubtractMoveCompareDecodeAndExecute(uint32_t instruct);
    cycles THUMB_dataProcessingDecodeAndExecute(uint32_t instruct);
    cycles THUMB_specialDataAndBranchDecodeAndExecute(uint32_t instruct);
    cycles THUMB_loadStoreDecodeAndExecute(uint32_t instruct);
    cycles THUMB_miscDecodeAndExecute(uint32_t instruct);
    cycles THUMB_condBranchAndSupervisorCallDecodeAndExecute(uint32_t instruct);
    // Data category.
    cycles THUMB_MOV_REG_HIGH(uint32_t instruct);
    cycles THUMB_MOV_REG_LOW(uint32_t instruct);
    cycles THUMB_MOV_IMM(uint32_t instruct);
    cycles THUMB_MOV(uint32_t desReg, uint32_t srcValue, bool carry, bool setFlags);
    cycles THUMB_AND_REG(uint32_t instruct);
    cycles THUMB_EOR_REG(uint32_t instruct);
    cycles THUMB_LSL_REG(uint32_t instruct);
    cycles THUMB_LSL_IMM(uint32_t instruct);
    cycles THUMB_LSL(uint32_t desReg, uint32_t operand, uint8_t amount, bool carry);
    cycles THUMB_LSR_REG(uint32_t instruct);
    cycles THUMB_LSR_IMM(uint32_t instruct);
    cycles THUMB_LSR(uint32_t desReg, uint32_t operand, uint8_t amount, bool carry);
    cycles THUMB_ASR_REG(uint32_t instruct);
    cycles THUMB_ASR_IMM(uint32_t instruct);
    cycles THUMB_ASR(uint32_t desReg, uint32_t operand, uint8_t amount, bool carry);
    cycles THUMB_ADD_REG(uint32_t instruct);
    cycles THUMB_ADD_REG_HIGH(uint32_t instruct);
    cycles THUMB_ADD_REG_LOW(uint32_t instruct);
    cycles THUMB_ADD_IMM3(uint32_t instruct);
    cycles THUMB_ADD_IMM(uint32_t instruct);
    cycles THUMB_ADD_SP_IMM7(uint32_t instruct);
    cycles THUMB_ADD_SP_IMM8(uint32_t instruct);
    cycles THUMB_ADD(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles THUMB_SBC_REG(uint32_t instruct);
    cycles THUMB_ADC_REG(uint32_t instruct);
    cycles THUMB_SUB_IMM(uint32_t instruct);
    cycles THUMB_SUB_REG(uint32_t instruct);
    cycles THUMB_SUB_IMM3(uint32_t instruct);
    cycles THUMB_SUB_SP_IMM7(uint32_t instruct);
    cycles THUMB_SUB(uint32_t desReg, uint32_t opp1, uint32_t opp2, bool carry, bool setFlags);
    cycles THUMB_ROR_REG(uint32_t instruct);
    cycles THUMB_TST_REG(uint32_t instruct);
    cycles THUMB_RSB_REG(uint32_t instruct);
    cycles THUMB_CMP_REG(uint32_t instruct);
    cycles THUMB_CMP_REG_HIGH(uint32_t instruct);
    cycles THUMB_CMP_IMM(uint32_t instruct);
    cycles THUMB_CMP(uint32_t opp1, uint32_t opp2);
    cycles THUMB_CMN_REG(uint32_t instruct);
    cycles THUMB_ORR_REG(uint32_t instruct);
    cycles THUMB_MUL(uint32_t instruct);
    cycles THUMB_BIC_REG(uint32_t instruct);
    cycles THUMB_MVN_REG(uint32_t instruct);
    cycles THUMB_ADR(uint32_t instruct);
    cycles THUMB_MSR(uint32_t instruct);
    // Load and Store category.
    cycles THUMB_STR(uint32_t srcReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_STRH(uint32_t srcReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_STRB(uint32_t srcReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_LDR(uint32_t desReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_LDRH(uint32_t desReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_LDRB(uint32_t desReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_LDRSH(uint32_t desReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_LDRSB(uint32_t desReg, uint32_t baseReg, uint32_t offset);
    cycles THUMB_STM(uint32_t instruct);
    cycles THUMB_LDM(uint32_t instruct);
    cycles THUMB_LDR_LIT(uint32_t instruct);
    cycles THUMB_PUSH(uint32_t instruct);
    cycles THUMB_POP(uint32_t instruct);
    // Branch category
    cycles THUMB_B(uint32_t instruct);
    cycles THUMB_B_COND(uint32_t instruct);
    cycles THUMB_BX(uint32_t instruct);
    cycles THUMB_BLX_REG(uint32_t instruct);
    cycles THUMB_BLX_IMM(uint32_t instruct);
    // Misc category.
    cycles THUMB_BKPT(uint32_t instruct);
    cycles THUMB_SVC(uint32_t instruct);
};
// ==================================================================================================
// ARM7TDMI Peripherals
// ==================================================================================================
class ARM7TDMI_RCNT {
private:
    uint8_t mode;
    bool siIRQEnable;
    bool soDirection;
    bool siDirection;
    bool sdDirection;
    bool scDirection;
    bool soData;
    bool siData;
    bool sdData;
    bool scData;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint16_t read() const;
    void write(uint16_t data);

    friend class ARM7TDMI;
};
// ==================================================================================================
// ARM7TDMI
// ==================================================================================================
/**
 * @brief CPU model for the ARM7TDMI. The ARM7TDMI is mainly responsible for handling NDS I/O and
 * is the primary processor of the GBA. CPU targets the ARMv4 instruction set.
 */
class ARM7TDMI : public ARM {
private:
    ARM7TDMI_SPIController spi{this};
    ARM7TDMI_SoundSubsystem sound;
    ARM7TDMI_RCNT RCNT;
    ARM7TDMI_RealTimeClock rtc;

public:
    ARM7TDMI(BIOS* d_bios);
    ~ARM7TDMI();

    friend class Interconnect;

    /**
     * @brief Binds an SPI device to this CPU's SPI controller.
     *
     * @param device The SPI device to "connect" to.
     */
    void connectSPIDevice(SPIDevice* device) { spi.bindSPIDevice(device); }

    // Additional reg accessors.
    uint16_t readSPICNT() { return spi.readSPICNT(); }
    void writeSPICNT(uint16_t data) { spi.writeSPICNT(data); }
    uint16_t readSPIDATA() { return spi.readSPIDATA(); }
    void writeSPIDATA(uint16_t data) { spi.writeSPIDATA(data); }
    uint16_t readRCNT() { return RCNT.read(); }
    void writeRCNT(uint16_t data) { RCNT.write(data); }
    uint16_t readRTC() { return rtc.read(); }
    void writeRTC(uint16_t data) { rtc.write(data); }

    // Function overrides.
    void reset() override;
    cycles cycle() override;
    void cyclePeripherals(cycles cyclesElapsed) override;
    std::string getCPUName() override { return "ARM7TDMI"; }
    busPayload readBus(uint32_t address, uint32_t size = 32, bool codeRead = false) override;
    busPayload writeBus(uint32_t address, uint32_t data, uint32_t size = 32) override;
    void doDMAStep(uint32_t source, uint32_t dest, bool fullWord) override;
};
// ==================================================================================================
// ARM946ES Control Register
// ==================================================================================================
/**
 * @brief Layout of ARM946E-S's control register.
 */
struct ARM946ES_ControlReg_Layout {
    bool puEnable = false;
    bool dataCacheEnable = false;
    bool endianness = false;
    bool instructionCacheEnable = false;
    bool exceptionVectors = false;
    bool cacheReplacement = false;
    bool preARMv5Mode = false;
    bool dtcmEnable = false;
    bool dtcmLoadEnable = false;
    bool itcmEnable = false;
    bool itcmLoadEnable = false;

    uint32_t read();
    void write(uint32_t data);
};
// ==================================================================================================
// ARM946ES Cache
// ==================================================================================================
constexpr unsigned int ARM946ES_CacheLine_Bytes = 32;
constexpr unsigned int ARM946ES_Cache_LinesPerSet = 4;

constexpr unsigned int ARM946ES_DataCache_Size = 4 * 1024;
constexpr unsigned int ARM946ES_InstructionCache_Size = 8 * 1024;

constexpr unsigned int ARM946ES_DataCache_NumLines =
    ARM946ES_DataCache_Size / ARM946ES_CacheLine_Bytes;
constexpr unsigned int ARM946ES_DataCache_NumSets =
    ARM946ES_DataCache_NumLines / ARM946ES_Cache_LinesPerSet;
constexpr unsigned int ARM946ES_InstructionCache_NumLines =
    ARM946ES_InstructionCache_Size / ARM946ES_CacheLine_Bytes;
constexpr unsigned int ARM946ES_InstructionCache_NumSets =
    ARM946ES_InstructionCache_NumLines / ARM946ES_Cache_LinesPerSet;

/**
 * @brief Layout of a ARM946E-S's cache line.
 */
struct ARM946ES_CacheLine {
    bool dirty;
    bool valid;
    uint32_t tag;
    uint8_t data[ARM946ES_CacheLine_Bytes];
};
/**
 * @brief Layout of a ARM946E-S's cache set.
 */
struct ARM946ES_CacheSet {
    ARM946ES_CacheLine ways[ARM946ES_Cache_LinesPerSet];
    uint16_t rrCounter;  // Counter used for round robin replacement.
    uint16_t lfsr;       // Counter used for psudo random replacement.
};
// ==================================================================================================
// ARM946ES Protection Unit
// ==================================================================================================
constexpr unsigned int ARM946ES_PU_NumRegions = 8;

/**
 * @brief PU Region control layout.
 */
struct ARM946ES_PU_Region {
    bool enabled;
    uint32_t size;
    uint32_t baseAddress;
};

// ==================================================================================================
// ARM946ES Math
// ==================================================================================================
class ARM9_DivisionUnit {
public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();
    /**
     * @brief Progresses computation by the specified number of cycles.
     *
     * @param cyclesElapsed Number of cycles to advance computation by.
     */
    void cycle(cycles cyclesElapsed);
    /**
     * @brief Starts a new computation.
     */
    void startCompute();

    // Accessors.
    void writeDIVCNT(uint32_t data);
    uint32_t readDIVCNT();
    void writeDIV_NUMER_L(uint32_t data);
    uint32_t readDIV_NUMER_L();
    void writeDIV_NUMER_H(uint32_t data);
    uint32_t readDIV_NUMER_H();
    void writeDIV_DENOM_L(uint32_t data);
    uint32_t readDIV_DENOM_L();
    void writeDIV_DENOM_H(uint32_t data);
    uint32_t readDIV_DENOM_H();
    void writeDIV_RESULT_L(uint32_t data);
    uint32_t readDIV_RESULT_L();
    uint32_t readDIV_RESULT_H();
    uint32_t readDIV_REM_RESULT_L();
    uint32_t readDIV_REM_RESULT_H();

private:
    // DIVCNT.
    uint8_t mode;
    bool divByZero;
    bool busy;

    // Main Regs.
    uint32_t DIV_NUMER_L;
    uint32_t DIV_NUMER_H;
    uint32_t DIV_DENOM_L;
    uint32_t DIV_DENOM_H;
    uint32_t DIV_RESULT_L;
    uint32_t DIV_RESULT_H;
    uint32_t DIV_REM_RESULT_L;
    uint32_t DIV_REM_RESULT_H;

    // Other.
    cycles cyclesRemaining = 0;
    int64_t numerator;
    int64_t denominator;
};

class ARM9_SquareRootUnit {
public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();
    /**
     * @brief Progresses computation by the specified number of cycles.
     *
     * @param cyclesElapsed Number of cycles to advance computation by.
     */
    void cycle(cycles cyclesElapsed);
    /**
     * @brief Starts a new computation.
     */
    void startCompute();

    // Accessors.
    void writeSQRTCNT(uint32_t data);
    uint32_t readSQRTCNT();
    uint32_t readSQRT_RESULT();
    uint32_t readSQRT_PARAM_L();
    void writeSQRT_PARAM_L(uint32_t data);
    uint32_t readSQRT_PARAM_H();
    void writeSQRT_PARAM_H(uint32_t data);

private:
    // SQRTCNT
    uint8_t mode;
    bool busy;

    // Main Regs.
    uint32_t SQRT_RESULT;
    uint32_t SQRT_PARAM_L;
    uint32_t SQRT_PARAM_H;

    // Other.
    uint64_t parameter = 0;
    cycles cyclesRemaining = 0;
};

// ==================================================================================================
// ARM946ES
// ==================================================================================================
/**
 * @brief CPU model for the ARM946E-S. The ARM946E-S is NDS primary processor. CPU targets the
 * ARMv5TE instuction set.
 */
class ARM946ES : public ARM {
private:
    // Instruciton tightly coupled memory.
    uint8_t* itcm;
    uint32_t itcmBase;
    uint32_t itcmVirtSize;
    // Data tightly coupled memory.
    uint8_t* dtcm;
    uint32_t dtcmBase;
    uint32_t dtcmVirtSize;

    // Data cache.
    ARM946ES_CacheSet instructionCache[ARM946ES_InstructionCache_NumSets];
    ARM946ES_CacheSet dataCache[ARM946ES_DataCache_NumSets];

    // Protection unit.
    ARM946ES_PU_Region puInstructionRegion[ARM946ES_PU_NumRegions];
    ARM946ES_PU_Region puDataRegion[ARM946ES_PU_NumRegions];

    // Coprocessor registers.
    uint32_t co_mainIdReg;
    uint32_t co_cacheTypeAndSize;
    uint32_t co_TCMPhysicalSize;
    ARM946ES_ControlReg_Layout co_controlReg;
    uint32_t co_puDataUnifiedCachabilityBits;
    uint32_t co_puInstructionCachabilityBits;
    uint32_t co_puDataWriteBufferabilityBits;
    uint32_t co_puDataUnifiedAccessPermissions;
    uint32_t co_puInstructionAccessPermissions;
    uint32_t co_puDataUnifiedExtendedAccessPermissions;
    uint32_t co_puInstructionExtendedAccessPermissions;

    // DS Memory Control
    uint8_t WRAMCNT;
    uint16_t EXMEMCNT;

    // Math.
    ARM9_DivisionUnit divEngine;
    ARM9_SquareRootUnit sqrtEngine;

public:
    ARM946ES(BIOS* d_bios);
    ~ARM946ES();

    friend class Interconnect;

    // Coprocessor access functions.
    busPayload readFromCP15(uint8_t Cn, uint8_t Cm, uint8_t op1, uint8_t op2);
    busPayload writeToCP15(uint8_t Cn, uint8_t Cm, uint8_t op1, uint8_t op2, uint32_t data);

    // TCM control functions.
    void setITCMBaseAndSize(uint32_t data);
    void setDTCMBaseAndSize(uint32_t data);

    /**
     * @brief Invalidates the entire instruction cache.
     */
    void invalidateInstructionCache();
    /**
     * @brief Invalidates a single instruction cache line.
     *
     * @param address The address from the cache to invalidate.
     * @param setIndexAddressing True if using set index addressing. False to use standard address
     * lookup.
     */
    void invalidateInstructionCacheLine(uint32_t address, bool setIndexAddressing = false);
    /**
     * @brief Invalidates the entire data cache.
     */
    void invalidateDataCache();
    /**
     * @brief Invalidates a single data cache line.
     *
     * @param address The address from the cache to invalidate.
     * @param setIndexAddressing True if using set index addressing. False to use standard address
     * lookup.
     */
    void invalidateDataCacheLine(uint32_t address, bool setIndexAddressing = false);
    /**
     * @brief Cleans a single data cache line.
     *
     * @param address The address from the cache to clean.
     * @param workPayload work payload to modify which captures delay.
     * @param setIndexAddressing True if using set index addressing. False to use standard address
     * lookup.
     */
    void cleanDataCacheLine(uint32_t address, busPayload& workPayload,
                            bool setIndexAddressing = false);
    /**
     * @brief Check if an address is cachable given the current PU configuration. This function
     * assumes the control register's PU and relevent cache enable bits have already been checked.
     *
     * @param isInstruction True if this is an instructio access. False for data.
     * @param address The address to check.
     *
     * @return bool
     */
    bool isCacheable(bool isInstruction, uint32_t address);
    /**
     * @brief Select a cache line to replace in a set.
     *
     * @param set Cache set to choose from.
     */
    ARM946ES_CacheLine& findCacheLineToReplace(ARM946ES_CacheSet& set);
    /**
     * @brief Fill a cache line from memory.
     *
     * @param cacheLine Line to fill.
     * @param address Address to fetch from.
     */
    busPayload fillCacheLine(ARM946ES_CacheLine& cacheLine, uint32_t address);
    /**
     * @brief Read from a cache set (hit/miss handling included).
     *
     * @param cacheSet Cache set being accessed.
     * @param address Full memory address.
     * @param size Number of bits.
     * @param tag Address tag.
     * @param offset Offset within cache line.
     */
    busPayload readFromCacheSet(ARM946ES_CacheSet& cacheSet, uint32_t address, uint32_t size,
                                uint32_t tag, uint32_t offset);
    /**
     * @brief Read from data cache.
     *
     * @param address Memory address.
     * @param size Number of bits.
     */
    busPayload readFromDataCache(uint32_t address, uint32_t size);
    /**
     * @brief Write to data cache.
     *
     * @param address Memory address.
     * @param data Data to write.
     * @param size Number of bits.
     * @param writeBack Whether write-back mode is used.
     */
    busPayload writeToDataCache(uint32_t address, uint32_t data, uint32_t size, bool writeBack);
    /**
     * @brief Read from instruction cache.
     *
     * @param address Instruction address.
     * @param size Number of bits.
     */
    busPayload readFromInstructionCache(uint32_t address, uint32_t size);

    /**
     * @brief Writes to a Protection Unit's region control.
     *
     * @param instruction True if editing the intruction region. False for data region.
     * @param regionNum The region number between 0-7.
     * @param data The data to write to the region control.
     */
    void writeToPURegionControl(bool instruction, uint8_t regionNum, uint32_t data);
    /**
     * @brief Find highest priority matching data PU region.
     *
     * @param address Memory address.
     * @return region index or -1 if none.
     */
    int findHighestPriorityDataPURegion(uint32_t address);
    /**
     * @brief Find highest priority matching instruction PU region.
     *
     * @param address Memory address.
     * @return region index or -1 if none.
     */
    int findHighestPriorityInstructionPURegion(uint32_t address);

    // IO accessors.
    void writeEXMEMCNT(uint16_t data);
    uint16_t readEXMEMCNT();
    void writeWRAMCNT(uint8_t data);
    uint8_t readWRAMCNT();

    // Function overrides.
    void reset() override;
    void cyclePeripherals(cycles cyclesElapsed) override;
    cycles cycle() override;
    void writeDMAControl(uint32_t channel, uint32_t value, bool low) override;
    uint16_t readDMAControl(uint32_t channel, bool low) override;
    std::string getCPUName() override { return "ARM946ES"; }
    busPayload readBus(uint32_t address, uint32_t size = 32, bool codeRead = false) override;
    busPayload writeBus(uint32_t address, uint32_t data, uint32_t size = 32) override;
    void doDMAStep(uint32_t source, uint32_t dest, bool fullWord) override;
    uint32_t getIRQVectorAddress() override;
    busPayload getIRQHandlerAddress() override;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
