#ifndef TIMER_H
#define TIMER_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

#define NUM_TIMERS_PER_CPU 4
#define TIMER_0_IRQ_ID 3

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

    uint16_t value = 0;
    uint16_t reloadValue = 0;
    bool active = false;
    bool irqEnable = false;
    bool countUpScalling = false;
    TimerPrescalerSelection::TimerPrescalerSelection scale = TimerPrescalerSelection::Fdiv1;

    cycles prescalerCounter = 0;

public:
    /**
     * @brief Binds this timer to a CPU and sets up cascading.
     *
     * @param target Pointer to the ARM CPU this timer belongs to.
     * @param index Timer index (0-3).
     * @param rate Clock divider rate.
     * @param nextTimerPtr Pointer to the next timer in cascade chain (or nullptr).
     */
    void bindCPU(ARM* target, uint16_t index, uint16_t rate, Timer* nextTimerPtr);

    /**
     * @brief Resets the timer to its initial state.
     */
    void reset();

    /**
     * @brief Advances the timer by the specified number of cycles.
     *
     * @param count Number of cycles to advance.
     */
    void cycle(cycles count);

    /**
     * @brief Increments the timer value and handles overflow/cascade.
     */
    void increment();

    /**
     * @brief Checks if the timer is currently active.
     *
     * @return true if active, false otherwise.
     */
    bool isActive() const { return active; }

    /**
     * @brief Writes to the timer's control register (CNT_H).
     *
     * @param data 16-bit value to write.
     */
    void writeCNT_H(uint16_t data);

    /**
     * @brief Reads from the timer's control register (CNT_H).
     *
     * @return 16-bit control register value.
     */
    uint16_t readCNT_H() const;

    /**
     * @brief Writes to the timer's counter/reload register (CNT_L).
     *
     * @param data 16-bit value to write.
     */
    void writeCNT_L(uint16_t data);

    /**
     * @brief Reads from the timer's counter register (CNT_L).
     *
     * @return Current 16-bit counter value.
     */
    uint16_t readCNT_L() const;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
