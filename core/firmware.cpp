#include "firmware.h"

#include <cstring>

#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "../common/common.h"
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// Firmware User Settings.
// ==================================================================================================
void FirmwareUserSettings::populateFirmwareMem(uint8_t* dest, uint16_t updateCounter) const {
    assert(dest != nullptr);

    // Clear the whole slot so unused bytes are zero.
    std::memset(dest, 0, 0x100);

    writeField(dest, 0x00, version);
    writeField(dest, 0x02, favColour);
    writeField(dest, 0x03, bdayMonth);
    writeField(dest, 0x04, bdayData);
    writeField(dest, 0x06, nickname);
    writeField(dest, 0x1A, nicknameLength);
    writeField(dest, 0x1C, message);
    writeField(dest, 0x50, messageLength);
    writeField(dest, 0x52, alarmHour);
    writeField(dest, 0x53, alarmMin);
    writeField(dest, 0x56, alarmEnable);
    writeField(dest, 0x58, tcCalADC11);
    writeField(dest, 0x5C, tcCalSRC11);
    writeField(dest, 0x5E, tcCalADC22);
    writeField(dest, 0x62, tcCalSRC22);
    writeField(dest, 0x64, langFlags);
    writeField(dest, 0x66, year);
    writeField(dest, 0x68, rtcOffset);
    writeField(dest, 0x70, updateCounter);

    const uint16_t crc = getCRC16(dest, 0x70);
    writeField(dest, 0x72, crc);
}
// ==================================================================================================
// Firmware.
// ==================================================================================================
NDS_Firmware::NDS_Firmware() : SPIDevice(SPIDeviceType::Firmware) {
}
// ==================================================================================================
NDS_Firmware::~NDS_Firmware() {
    DELETE_DYNAMIC_ARRAY_POINTER(firmware);
}
// ==================================================================================================
bool NDS_Firmware::init() {
    firmware = new uint8_t[FIRMWARE_SIZE];
    if (firmware == nullptr) {
        return false;
    }
    return true;
}
// ==================================================================================================
void NDS_Firmware::reset() {
    state = NDS_FirmwareState::IDLE;
    commandByte = 0x00;
    addressParam = 0;
    paramIdx = 0;
    resultIdx = 0;

    writeEnableLatch = false;
    busy = false;

    // Set the firmware memory.
    std::memset(firmware, 0, FIRMWARE_SIZE);
    firmware[0x1d] = 0xFF;
    firmware[0x20] = USER_SETTINGS_LOCATION_L;
    firmware[0x21] = USER_SETTINGS_LOCATION_H;
    firmware[0x2C] = CONFIG_LENGTH_L;
    firmware[0x2D] = CONFIG_LENGTH_H;
    std::memcpy(&firmware[0x36], DEFAULT_WIFI_MAC_ADDRESS, 6);
    firmware[0x3C] = 0xFE;
    firmware[0x3D] = 0x3F;
    userSettings.populateFirmwareMem(firmware + 0x03FE00, 0);
    userSettings.populateFirmwareMem(firmware + 0x03FE00 + FIRMWARE_USER_SETTINGS_SIZE, 1);

    // Do CRCs after writing all the other data.
    uint16_t wifiHeaderCRC = getCRC16(firmware + 0x2C, CONFIG_LENGTH, 0);
    // TODO!!! Support WIFI, by doing an invalid CRC, bootup skips wifi related stuff.
    // firmware[0x2A] = wifiHeaderCRC & 0xFF;
    // firmware[0x2B] = (wifiHeaderCRC >> 8) & 0xFF;
}
// ==================================================================================================
void NDS_Firmware::startTransaction() {
    LogDebug("SPI bus acquired NDS Firmware");
    state = NDS_FirmwareState::COMMAND;

    addressParam = 0;
    paramIdx = 0;
    resultIdx = 0;
}
// ==================================================================================================
void NDS_Firmware::endTransaction() {
    LogDebug("SPI bus released NDS Firmware");
    state = NDS_FirmwareState::IDLE;
}
// ==================================================================================================
// Read Memory Map.
// ==================================================================================================
uint8_t NDS_Firmware::read(uint32_t address) {
    if (address >= FIRMWARE_SIZE) {
        LogError("Unsupportred NDS Firmware read at address : " << PrintHex(address));
        return INVALID_MEM_8BIT;
    }
    LogDebug("NDS Firmware Read: " << PrintHex(address));
    return firmware[address];
}
// ==================================================================================================
// Write Memory Map.
// ==================================================================================================
void NDS_Firmware::write(uint32_t address, uint8_t data) {
    LogError("Unsupportred NDS Firmware write at address : " << PrintHex(address));
}
// ==================================================================================================
// State Machine + transfer.
// ==================================================================================================
uint8_t NDS_Firmware::state_PARAM(uint8_t value) {
    paramIdx++;
    switch (commandByte) {
        case 0x03:  // Read
            addressParam = addressParam << CHAR_BIT;
            addressParam = addressParam | value;
            if (paramIdx == 3) state = NDS_FirmwareState::SERVE;
            break;

        case 0x05:  // RDSR Read Status Register
            // Go straight to serve.
            state = NDS_FirmwareState::SERVE;
            return state_SERVE(value);

        default:
            LogError("Unsupported NDS Firmware SPI command: " << PrintHex(commandByte));
    }
    return 0;
}
// ==================================================================================================
uint8_t NDS_Firmware::state_SERVE(uint8_t value) {
    resultIdx++;
    switch (commandByte) {
        case 0x03:  // Read
            return read(addressParam + (resultIdx - 1));

        case 0x05:  // RDSR Read Status Register
            return (writeEnableLatch << 1) | (busy);

        default:
            LogError("Unsupported NDS Firmware SPI command: " << PrintHex(commandByte));
    }

    return INVALID_MEM_8BIT;
}
// ==================================================================================================
uint8_t NDS_Firmware::transfer(uint8_t value) {
    LogDebug("NDS Firmware Transfer (state - " << state << "): " << PrintHex(value));
    switch (state) {
        case NDS_FirmwareState::COMMAND:
            commandByte = value;
            state = NDS_FirmwareState::PARAMS;
            return 0;

        case NDS_FirmwareState::PARAMS:
            return state_PARAM(value);

        case NDS_FirmwareState::SERVE:
            return state_SERVE(value);

        case NDS_FirmwareState::IDLE:
            LogError("Transfering to Firmware without starting an SPI transfer!");
            return INVALID_MEM_8BIT;

        default:
            // Unreachable.
            assert(0);
    }

    // Unreachable.
    return 0;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
