#ifndef TIMER_H
#define TIMER_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

#define NUM_TIMERS_PER_CPU 4

namespace TimerPrescalerSelection {
enum TimerPrescalerSelection : uint16_t { Fdiv1 = 0, Fdiv64, Fdiv256, Fdiv1024 };
}

class ARM;

class Timer {
private:
    // Not reset in `reset()`.
    ARM* cpu = nullptr;
    Timer* nextTimer = nullptr;
    uint16_t clockDivider = 1;
    uint16_t timerIndex = 0;

    uint16_t value;
    uint16_t reloadValue;
    bool active;
    bool irqEnable;
    bool countUpScalling;
    TimerPrescalerSelection::TimerPrescalerSelection scale;

    cycles prescalerCounter;

public:
    void bindCPU(ARM* target, uint16_t index, uint16_t rate, Timer* nextTimerPtr);

    void reset();

    void cycle(cycles count);
    void increment();

    bool isActive() const { return active; }

    void writeCNT_H(uint16_t data);
    uint16_t readCNT_H() const;

    void writeCNT_L(uint16_t data);
    uint16_t readCNT_L() const;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
