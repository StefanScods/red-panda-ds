#include "timer.h"

#include "cpu.h"
#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

static constexpr uint32_t TIMER_PRESCALE_VALUES[] = {1, 64, 256, 1024};

// ==================================================================================================
void Timer::bindCPU(ARM* target, uint16_t index, uint16_t rate, Timer* nextTimerPtr) {
    cpu = target;
    timerIndex = index;
    clockDivider = rate;
    nextTimer = nextTimerPtr;
}
// ==================================================================================================
void Timer::reset() {
    value = 0;
    reloadValue = 0;
    active = 0;
    irqEnable = 0;
    countUpScalling = 0;
    scale = TimerPrescalerSelection::Fdiv1;

    prescalerCounter = 0;
}
// ==================================================================================================
void Timer::cycle(cycles count) {
    if (!active || countUpScalling) return;

    prescalerCounter += count;

    const cycles cyclesNeededForTick = TIMER_PRESCALE_VALUES[scale] * clockDivider;
    while (prescalerCounter >= cyclesNeededForTick) {
        prescalerCounter -= cyclesNeededForTick;
        increment();
    }
}
// ==================================================================================================
void Timer::increment() {
    value++;
    if (value != 0) return;
    // Catch overflow.

    value = reloadValue;

    // Request timer interrupt.
    if (irqEnable && cpu != nullptr) {
        LogDebug("Timer " << timerIndex << " is requesting an interrupt!");
        InterruptFlags::InterruptFlags irqFlag = static_cast<InterruptFlags::InterruptFlags>(
            static_cast<uint32_t>(InterruptFlags::Timer0Overflow) + timerIndex);
        cpu->interruptRequest(irqFlag);
    }

    // Handle cascades.
    if (nextTimer != nullptr) {
        if (!nextTimer->active || !nextTimer->countUpScalling) return;
        nextTimer->increment();
    }
}
// ==================================================================================================
void Timer::writeCNT_H(uint16_t data) {
    bool wasActive = active;

    scale = static_cast<TimerPrescalerSelection::TimerPrescalerSelection>(readBits(data, 0, 1));
    countUpScalling = readBit(data, 2);
    irqEnable = readBit(data, 6);
    active = readBit(data, 7);

    // Catch 0->1 edge.
    if (!wasActive && active) {
        value = reloadValue;
    }
}
// ==================================================================================================
uint16_t Timer::readCNT_H() const {
    uint16_t result = 0;

    writeBits(result, static_cast<uint16_t>(scale), 0, 2);
    writeBit(result, countUpScalling, 2);
    writeBit(result, irqEnable, 6);
    writeBit(result, active, 7);

    return result;
}
// ==================================================================================================
void Timer::writeCNT_L(uint16_t data) {
    reloadValue = data;
}
// ==================================================================================================
uint16_t Timer::readCNT_L() const {
    return value;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
