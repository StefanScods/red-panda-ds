#ifndef BIOS_H
#define BIOS_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

class ARM;

/**
 * @brief Virtual BIOS class.
 */
class BIOS {
public:
    BIOS();
    ~BIOS();

    /**
     * @brief Sets cpu `bus` property to the supplied argument. This function must be called
     * before any execution takes place.
     *
     * @param target The ARM cpu to "connect" to.
     */
    void bindCPU(ARM* target) { cpu = target; }

    /**
     * @brief Handle a software interrupt call.
     *
     * @param vector The immediate argument of the SWI (SVC) call.
     * @return cycles
     */
    virtual cycles handleSWI(uint32_t vector) = 0;

    /**
     * @brief Called after BIOS initialization to perform post-boot setup.
     */
    virtual void onInit() {}

    // IRQ handlers.
    virtual bool hasVirtualIRQHandler() { return false; }
    virtual cycles enterIRQHandler() = 0;
    virtual cycles exitIRQHandler() = 0;
    virtual uint32_t getAddrForReturnToIRQHandler() = 0;

    // Read accessors (address starts at 0).
    virtual uint32_t read32(uint32_t address) = 0;
    virtual uint16_t read16(uint32_t address) = 0;
    virtual uint8_t read8(uint32_t address) = 0;

protected:
    ARM* cpu = nullptr;
};

/**
 * @brief Virtual NDS BIOS class.
 */
class NDS_BIOS : public BIOS {
public:
    NDS_BIOS();
    ~NDS_BIOS();

    /**
     * @brief Helper function for cleaning up the instruction pipeline and rebuilding registers.
     */
    void cleanup();

    /**
     * @brief Invalid SWI handler.
     *
     * @param vector The immediate argument of the SWI (SVC) call.
     *
     * @return cycles
     */
    cycles unknownSWI(uint32_t vector);

    // Emulated SWI handlers.
    cycles WaitByLoop();
    cycles IntrWait();
    cycles Halt();
    cycles CpuSet();
    cycles GetCRC16();

    // Overrides.
    void onInit() override;
    bool hasVirtualIRQHandler() override { return true; }
    cycles enterIRQHandler() override;
    cycles exitIRQHandler() override;
    uint32_t getAddrForReturnToIRQHandler() override;
    uint32_t read32(uint32_t address) override;
    uint16_t read16(uint32_t address) override;
    uint8_t read8(uint32_t address) override;

private:
    const uint32_t BIOS_IRQ_RETURN_ADDRESS = 0xFFFFF100;
};
/**
 * @brief NDS's ARM9 BIOS emulation model.
 */
class NDS_ARM9_BIOS : public NDS_BIOS {
public:
    NDS_ARM9_BIOS();
    ~NDS_ARM9_BIOS();

    // Overrides.
    cycles handleSWI(uint32_t vector) override;
};

/**
 * @brief NDS's ARM7 BIOS emulation model.
 */
class NDS_ARM7_BIOS : public NDS_BIOS {
public:
    NDS_ARM7_BIOS();
    ~NDS_ARM7_BIOS();

    // Overrides.
    cycles handleSWI(uint32_t vector) override;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
