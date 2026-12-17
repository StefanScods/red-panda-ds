#ifndef FIRMWARE_H
#define FIRMWARE_H

#include "spi.h"

namespace RedPandaDS {
namespace Core {

class ARM;

namespace NDS_FirmwareState {
enum NDS_FirmwareState : uint32_t { IDLE = 0, COMMAND, PARAMS, SERVE };
}  // namespace NDS_FirmwareState

// Important addresses.
constexpr uint32_t USER_SETTINGS_LOCATION = 0x3FE00;
constexpr uint32_t USER_SETTINGS_LOCATION_L = (USER_SETTINGS_LOCATION / 8) & 0xFF;
constexpr uint32_t USER_SETTINGS_LOCATION_H = ((USER_SETTINGS_LOCATION / 8) >> 8) & 0xFF;

constexpr uint8_t DEFAULT_WIFI_MAC_ADDRESS[6] = {0x00, 0xAB, 0xCD, 0x12, 0x34, 0x56};

// User Settings layout.
constexpr uint32_t FIRMWARE_USER_SETTINGS_SIZE = 0x100;
constexpr uint32_t FIRMWARE_USER_SETTINGS_NICKNAME_LENGTH = 20;
constexpr uint32_t FIRMWARE_USER_SETTINGS_MESSAGE_LENGTH = 52;
struct FirmwareUserSettings {
    uint16_t version;
    uint8_t favColour;
    uint8_t bdayMonth;
    uint8_t bdayData;
    uint8_t nickname[FIRMWARE_USER_SETTINGS_NICKNAME_LENGTH];
    uint16_t nicknameLength;
    uint8_t message[FIRMWARE_USER_SETTINGS_MESSAGE_LENGTH];
    uint16_t messageLength;
    uint8_t alarmHour;
    uint8_t alarmMin;
    uint8_t alarmEnable;
    uint32_t tcCalADC11;
    uint16_t tcCalSRC11;
    uint32_t tcCalADC22;
    uint16_t tcCalSRC22;
    uint16_t langFlags;
    uint8_t year;
    uint32_t rtcOffset;

    /**
     * @brief Populates firmware memory with the current settings.
     *
     * @param dest Destination memory buffer to populate.
     * @param updateCounter The update counter to write.
     */
    void populateFirmwareMem(uint8_t* dest, uint16_t updateCounter) const;
};

// ==================================================================================================
class NDS_Firmware : public SPIDevice {
private:
    uint8_t* userSettingsMem = nullptr;

    uint8_t commandByte;
    uint32_t addressParam;
    uint16_t paramIdx;
    uint16_t resultIdx;
    NDS_FirmwareState::NDS_FirmwareState state;

public:
    NDS_Firmware();
    ~NDS_Firmware();

    // Public Data.
    FirmwareUserSettings userSettings = {0};

    /**
     * @brief Allocates memory for the user settings. True if allocation succeeded.
     *
     * @return `bool`
     */
    bool init();

    /**
     * @brief Resets the firmware state and populates user settings memory.
     */
    void reset();

    /**
     * @brief Reads a byte from firmware memory.
     *
     * @param address Address to read from.
     *
     * @return `uint8_t`
     */
    uint8_t read(uint32_t address);

    /**
     * @brief Reads a byte from the firmware header.
     *
     * @param address Address to read from.
     *
     * @return `uint8_t`
     */
    uint8_t read_header(uint32_t address);

    /**
     * @brief Reads a byte from the WiFi calibration memory.
     *
     * @param address Address to read from.
     *
     * @return `uint8_t`
     */
    uint8_t read_wifiCalibration(uint32_t address);

    /**
     * @brief Reads a byte from the user settings memory.
     *
     * @param address Address to read from.
     *
     * @return `uint8_t`
     */
    uint8_t read_user(uint32_t address);

    /**
     * @brief Writes a byte to firmware memory.
     *
     * @param address Address to write to.
     * @param data Data to write.
     */
    void write(uint32_t address, uint8_t data);

    /**
     * @brief Handles the PARAM state of the firmware state machine.
     *
     * @param value The parameter value.
     *
     * @return `uint8_t`
     */
    uint8_t state_PARAM(uint8_t value);

    /**
     * @brief Handles the SERVE state of the firmware state machine.
     *
     * @param value The value to transfer.
     *
     * @return `uint8_t`
     */
    uint8_t state_SERVE(uint8_t value);

    // Function overrides.
    void startTransaction() override;
    uint8_t transfer(uint8_t value) override;
    void endTransaction() override;
};
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
#endif
