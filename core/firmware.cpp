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
    DELETE_DYNAMIC_ARRAY_POINTER(userSettingsMem);
}
// ==================================================================================================
bool NDS_Firmware::init() {
    userSettingsMem = new uint8_t[FIRMWARE_USER_SETTINGS_SIZE * 2];
    if (userSettingsMem == nullptr) {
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

    // Set the firmware memory.
    userSettings.populateFirmwareMem(userSettingsMem, 0);
    userSettings.populateFirmwareMem(userSettingsMem + FIRMWARE_USER_SETTINGS_SIZE, 1);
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
    LogDebug("NDS Firmware Read: " << PrintHex(address));
    if (address >= 0x000000 && address <= 0x000029) return read_header(address);
    if (address >= 0x00002A && address <= 0x0001FF) return read_wifiCalibration(address);
    if (address >= 0x03FE00 && address <= 0x03FFFF) return read_user(address);

    LogError("Unsupportred NDS Firmware read at address : " << PrintHex(address));
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
uint8_t NDS_Firmware::read_header(uint32_t address) {
    switch (address) {
        // Console type
        case 0x1d:
            return 0xFF;  // For nds.
        // User Settings Offset (div8)
        case 0x20:
            return USER_SETTINGS_LOCATION_L;
        case 0x21:
            return USER_SETTINGS_LOCATION_H;
        default:
            break;
    }
    LogError("Unsupportred NDS Firmware read (header) at address : " << PrintHex(address));
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
uint8_t NDS_Firmware::read_wifiCalibration(uint32_t address) {
    switch (address) {
        // 48bit MAC address
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:
            return DEFAULT_WIFI_MAC_ADDRESS[address - 0x36];
        // list of enabled channels
        case 0x3C:
            return 0xFE;
        case 0x3D:
            return 0x3F;

        default:
            break;
    }
    LogError(
        "Unsupportred NDS Firmware read (wifi calibration) at address : " << PrintHex(address));
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
uint8_t NDS_Firmware::read_user(uint32_t address) {
    if (address < 0x03FE00 || address > 0x03FFFF) {
        LogError("Unsupportred NDS Firmware read (user) at address : " << PrintHex(address));
        return INVALID_MEM_8BIT;
    }
    address = address - 0x03FE00;
    return userSettingsMem[address];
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
