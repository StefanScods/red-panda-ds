#include "wifi.h"

#include "utils.h"

// Control print statements.
#define LOG_LEVEL 3
#include "logger.h"

namespace RedPandaDS {
namespace Core {
// ==================================================================================================
// DS WiFi Control Registers.
// ==================================================================================================
// ==================================================================================================
// WIFIWAITCNT.
// ==================================================================================================
void ARM7TDMI_WIFIWAITCNT::reset() {
}
uint16_t ARM7TDMI_WIFIWAITCNT::read() {
    LogDebugPrefixed("Reading WIFIWAITCNT", "WiFiSubsystem");
    return 0;
}
void ARM7TDMI_WIFIWAITCNT::write(uint16_t data) {
    LogDebugPrefixed("Writing (" << PrintHex(data) << ") WIFIWAITCNT", "WiFiSubsystem");
}
// ==================================================================================================
// DS WiFi Subsystem.
// ==================================================================================================
void ARM7TDMI_WiFiSubsystem::reset() {
    enableWiFi = false;
    WIFIWAITCNT.reset();
}
// ==================================================================================================
uint16_t ARM7TDMI_WiFiSubsystem::readWIFIWAITCNT() {
    if (!enableWiFi) return INVALID_MEM_16BIT;  // Catch accesses when system is disabled.
    return WIFIWAITCNT.read();
}
// ==================================================================================================
void ARM7TDMI_WiFiSubsystem::writeWIFIWAITCNT(uint16_t data) {
    if (!enableWiFi) return;  // Catch accesses when system is disabled.
    WIFIWAITCNT.write(data);
}
// ==================================================================================================
bool ARM7TDMI_WiFiSubsystem::isValidWaitStateAddress(uint32_t addr) {
    return (addr >= WIFI_WAIT_STATE_0_ADDR_START &&
            addr < WIFI_WAIT_STATE_0_ADDR_START + WIFI_WAIT_STATE_0_ADDR_SIZE) ||
           (addr >= WIFI_WAIT_STATE_1_ADDR_START &&
            addr < WIFI_WAIT_STATE_1_ADDR_START + WIFI_WAIT_STATE_1_ADDR_SIZE);
}
// ==================================================================================================
uint32_t ARM7TDMI_WiFiSubsystem::read32(uint32_t addr) {
    LogDebugPrefixed("Read 32-bit at " << PrintHex(addr), "WiFiSubsystem");
    if (!enableWiFi) return INVALID_MEM_32BIT;  // Catch accesses when system is disabled.

    return INVALID_MEM_32BIT;
}
// ==================================================================================================
uint16_t ARM7TDMI_WiFiSubsystem::reade16(uint32_t addr) {
    LogDebugPrefixed("Read 16-bit at " << PrintHex(addr), "WiFiSubsystem");
    if (!enableWiFi) return INVALID_MEM_16BIT;  // Catch accesses when system is disabled.

    return INVALID_MEM_16BIT;
}
// ==================================================================================================
uint8_t ARM7TDMI_WiFiSubsystem::read8(uint32_t addr) {
    LogDebugPrefixed("Read 8-bit at " << PrintHex(addr), "WiFiSubsystem");
    if (!enableWiFi) return INVALID_MEM_8BIT;  // Catch accesses when system is disabled.

    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void ARM7TDMI_WiFiSubsystem::write32(uint32_t addr, uint32_t data) {
    LogDebugPrefixed("Write (" << PrintHex(data) << ")  32-bit at " << PrintHex(addr),
                     "WiFiSubsystem");
    if (!enableWiFi) return;  // Catch accesses when system is disabled.
}
void ARM7TDMI_WiFiSubsystem::write16(uint32_t addr, uint16_t data) {
    LogDebugPrefixed("Write (" << PrintHex(data) << ")  16-bit at " << PrintHex(addr),
                     "WiFiSubsystem");
    if (!enableWiFi) return;  // Catch accesses when system is disabled.
}
void ARM7TDMI_WiFiSubsystem::write8(uint32_t addr, uint8_t data) {
    LogDebugPrefixed("Write (" << PrintHex(data) << ")  8-bit at " << PrintHex(addr),
                     "WiFiSubsystem");
    if (!enableWiFi) return;  // Catch accesses when system is disabled.
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
