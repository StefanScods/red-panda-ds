#ifndef SOUND_H
#define SOUND_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// DS Sound Control Registers
// ==================================================================================================
struct ARM7TDMI_SOUNDCNT {
private:
    uint8_t masterVol;
    uint8_t leftOutputSrc;
    uint8_t rightOutputSrc;
    uint8_t chan1Dest;
    uint8_t chan3Dest;
    bool masterEnable;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint32_t read() const;
    void write(uint32_t data);

    friend class ARM7TDMI_SoundSubsystem;
};

// ==================================================================================================
// DS Sound Subsystem.
// ==================================================================================================
class ARM7TDMI_SoundSubsystem {
private:
    bool enableSpeakers;
    ARM7TDMI_SOUNDCNT SOUNDCNT;
    uint32_t SOUNDBIAS;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint32_t readSOUNDCNT() const { return SOUNDCNT.read(); }
    void writeSOUNDCNT(uint32_t data) { SOUNDCNT.write(data); }
    uint32_t readSOUNDBIAS() const { return SOUNDBIAS; }
    void writeSOUNDBIAS(uint32_t data) { SOUNDBIAS = data & 0b1111111111; }

    friend class ARM7TDMI;
};
}  // namespace Core
}  // namespace RedPandaDS

#endif
