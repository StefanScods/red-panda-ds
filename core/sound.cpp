#include "sound.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// DS Sound Control Registers
// ==================================================================================================
void ARM7TDMI_SOUNDCNT::reset() {
    masterVol = 0;
    leftOutputSrc = 0;
    rightOutputSrc = 0;
    chan1Dest = 0;
    chan3Dest = 0;
    masterEnable = 0;
}
// ==================================================================================================
uint32_t ARM7TDMI_SOUNDCNT::read() const {
    uint32_t result = 0;
    return result;
}
// ==================================================================================================
void ARM7TDMI_SOUNDCNT::write(uint32_t data) {
}
// ==================================================================================================
// DS Sound Subsystem.
// ==================================================================================================
void ARM7TDMI_SoundSubsystem::reset() {
    SOUNDCNT.reset();
    SOUNDBIAS = 0;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
