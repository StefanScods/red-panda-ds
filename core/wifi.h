#ifndef WIFI_H
#define WIFI_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

constexpr uint32_t WIFI_WAIT_STATE_0_ADDR_START = 0x04800000;
constexpr uint32_t WIFI_WAIT_STATE_0_ADDR_SIZE = 0x8000;
constexpr uint32_t WIFI_WAIT_STATE_1_ADDR_START = 0x04808000;
constexpr uint32_t WIFI_WAIT_STATE_1_ADDR_SIZE = 0x8000;

// ==================================================================================================
// DS WiFi Control Registers.
// ==================================================================================================
class ARM7TDMI_WIFIWAITCNT {
private:
public:
    /**
     * @brief Resets the WIFIWAITCNT control register to its initial value.
     */
    void reset();
    /**
     * @brief Reads the current WIFIWAITCNT register value.
     * @return The 16-bit WIFIWAITCNT register value.
     */
    uint16_t read();
    /**
     * @brief Writes a 16-bit value to the WIFIWAITCNT control register.
     * @param data The 16-bit value to write.
     */
    void write(uint16_t data);
};
// ==================================================================================================
// DS Sound Subsystem.
// ==================================================================================================
class ARM7TDMI_WiFiSubsystem {
private:
    bool enableWiFi;

    ARM7TDMI_WIFIWAITCNT WIFIWAITCNT;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint16_t readWIFIWAITCNT();
    void writeWIFIWAITCNT(uint16_t data);

    /**
     * @brief Checks whether an address falls within the WiFi wait-state memory region.
     * @param addr Address to validate.
     * @return true
     */
    static bool isValidWaitStateAddress(uint32_t addr);

    /**
     * @brief Reads a 32-bit value from a WiFi memory-mapped address.
     * @param addr Address to read from.
     * @return The 32-bit value read, or INVALID_MEM_32BIT if WiFi is disabled.
     */
    uint32_t read32(uint32_t addr);
    /**
     * @brief Reads a 16-bit value from a WiFi memory-mapped address.
     * @param addr Address to read from.
     * @return The 16-bit value read, or INVALID_MEM_16BIT if WiFi is disabled.
     */
    uint16_t reade16(uint32_t addr);
    /**
     * @brief Reads an 8-bit value from a WiFi memory-mapped address.
     * @param addr Address to read from.
     * @return The 8-bit value read, or INVALID_MEM_8BIT if WiFi is disabled.
     */
    uint8_t read8(uint32_t addr);

    /**
     * @brief Writes a 32-bit value to a WiFi memory-mapped address.
     * @param addr Address to write to.
     * @param data The 32-bit value to write.
     */
    void write32(uint32_t addr, uint32_t data);
    /**
     * @brief Writes a 16-bit value to a WiFi memory-mapped address.
     * @param addr Address to write to.
     * @param data The 16-bit value to write.
     */
    void write16(uint32_t addr, uint16_t data);
    /**
     * @brief Writes an 8-bit value to a WiFi memory-mapped address.
     * @param addr Address to write to.
     * @param data The 8-bit value to write.
     */
    void write8(uint32_t addr, uint8_t data);

    friend class ARM7TDMI;
    friend class Interconnect;
};
}  // namespace Core
}  // namespace RedPandaDS

#endif
