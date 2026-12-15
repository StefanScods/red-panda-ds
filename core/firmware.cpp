#include "firmware.h"

#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {
// ==================================================================================================
NDS_Firmware::NDS_Firmware() : SPIDevice(SPIDeviceType::Firmware) {
}
// ==================================================================================================
NDS_Firmware::~NDS_Firmware() {
}
void NDS_Firmware::startTransaction() {
}
// ==================================================================================================
uint8_t NDS_Firmware::transfer(uint8_t value) {
    return 0;
}
// ==================================================================================================
void NDS_Firmware::endTransaction() {
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
