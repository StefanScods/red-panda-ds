#ifndef FIRMWARE_H
#define FIRMWARE_H

#include "spi.h"

namespace RedPandaDS {
namespace Core {

class ARM;

// ==================================================================================================
class NDS_Firmware : public SPIDevice {
private:
public:
    NDS_Firmware();
    ~NDS_Firmware();

    // Function overrides.
    void startTransaction() override;
    uint8_t transfer(uint8_t value) override;
    void endTransaction() override;
};
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
#endif
