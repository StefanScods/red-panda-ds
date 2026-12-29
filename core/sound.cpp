#include "sound.h"

#include "utils.h"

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
    writeBits(result, masterVol, 0, 6);
    writeBits(result, leftOutputSrc, 8, 9);
    writeBits(result, rightOutputSrc, 10, 11);
    writeBit(result, chan1Dest, 12);
    writeBit(result, chan3Dest, 13);
    writeBit(result, masterEnable, 15);
    return result;
}
// ==================================================================================================
void ARM7TDMI_SOUNDCNT::write(uint32_t data) {
    masterVol = readBits(data, 0, 6);
    leftOutputSrc = readBits(data, 8, 9);
    rightOutputSrc = readBits(data, 10, 11);
    chan1Dest = readBit(data, 12);
    chan3Dest = readBit(data, 13);
    masterEnable = readBit(data, 15);
}
// ==================================================================================================
// DS Sound Subsystem.
// ==================================================================================================
void ARM7TDMI_SoundSubsystem::reset() {
    SOUNDCNT.reset();
    SOUNDBIAS = 0;
    enableSpeakers = false;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
