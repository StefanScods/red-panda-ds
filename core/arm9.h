#ifndef ARM9_H
#define ARM9_H

#include "arm.h"

namespace RedPandaDS {
namespace Core {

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
