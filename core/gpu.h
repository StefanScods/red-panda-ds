#ifndef GPU_H
#define GPU_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

// Forward declarations.
class Interconnect;
class NDS_LCD;

constexpr uint16_t CYCLES_PER_DOT = 6;

constexpr uint16_t DOTS_PER_HDRAW = 256;
constexpr uint16_t DOTS_PER_HBLANK = 99;
constexpr uint16_t DOTS_PER_SCANLINE = DOTS_PER_HDRAW + DOTS_PER_HBLANK;

constexpr uint16_t VISIBLE_SCANLINES = 192;
constexpr uint16_t HIDDEN_SCANLINES = 71;
constexpr uint16_t TOTAL_SCANLINES = VISIBLE_SCANLINES + HIDDEN_SCANLINES;

constexpr uint32_t DOTS_PER_FRAME = TOTAL_SCANLINES * DOTS_PER_SCANLINE;
constexpr uint32_t CYCLES_PER_FRAME = DOTS_PER_FRAME * CYCLES_PER_DOT;

// ==================================================================================================
// NDS GPU.
// ==================================================================================================
class NDS_GPU {
private:
    // Components.
    Interconnect* bus = nullptr;
    NDS_LCD* lcd = nullptr;

    // Cycle trackers + main logic.
    uint32_t currentDot = 0;
    cycles currentCycle = 0;
    cycles targetCycle = 0;

    // Internal registers.
    uint16_t VCOUNT;

public:
    NDS_GPU();
    ~NDS_GPU();

    /**
     * @brief Sets the `bus` property to the supplied argument. This function must be called
     * before any execution takes place.
     *
     * @param d_bus The interconnect to "connect" to.
     */
    void connectToInterconnect(Interconnect* d_bus) { bus = d_bus; }

    /**
     * @brief Sets the `lcd` property to the supplied argument. This function must be called
     * before any execution takes place.
     *
     * @param d_lcd The LCD to "connect" to.
     */
    void connectToLCD(NDS_LCD* d_lcd) { lcd = d_lcd; }

    /**
     * @brief Sets the target number of cycles -> determines how long to execute for.
     *
     * @param target Target number of cycles to set this component too.
     */
    void setTargetCycle(cycles target) { targetCycle = target; }

    /**
     * @brief Resets the GPU.
     */
    void reset();

    /**
     * @brief Main cycle logic of the module.
     *
     * @return cycles
     */
    cycles cycle();

    void renderDot();

    // Internal register accessors.
    uint16_t readVCOUNT() { return VCOUNT; }
};

}  // namespace Core
}  // namespace RedPandaDS
#endif
