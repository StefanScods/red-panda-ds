#ifndef GPU_H
#define GPU_H

#include <functional>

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

namespace NDS_GPUFrameState {
enum NDS_GPUFrameState : uint32_t {
    DrawStart = 0,
    Draw,
    HBlankStart,
    HBlank,
    VBlankStart,
    VBlank,
};
}  // namespace NDS_GPUFrameState

// ==================================================================================================
// Control Regs.
// ==================================================================================================
class NDS_GPU_DISPSTAT {
private:
    bool hBlank;
    bool vBlank;
    bool vCountComp;
    uint8_t vBlankIRQEnable;
    uint8_t hBlankIRQEnable;
    uint8_t vCountCompIRQEnable;
    uint16_t vCountCompSetting;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint16_t read() const;
    void write(uint16_t data);

    friend class NDS_GPU;
};
// ==================================================================================================
// NDS GPU.
// ==================================================================================================
class NDS_GPU {
private:
    // Components.
    Interconnect* bus = nullptr;
    NDS_LCD* lcd = nullptr;

    std::function<void()> postFrameEndCallback = nullptr;

    // Cycle trackers + main logic.
    uint32_t currentDot = 0;
    cycles currentCycle = 0;
    cycles targetCycle = 0;
    NDS_GPUFrameState::NDS_GPUFrameState state;

    // Internal registers.
    NDS_GPU_DISPSTAT DISPSTAT;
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
     * @brief Set the post VBlank callback function.
     */
    void setPostFrameEndCallback(const std::function<void()>& callback) {
        assert(postFrameEndCallback == nullptr && "postFrameEndCallback already set!");
        postFrameEndCallback = callback;
    }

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
    uint16_t readDISPSTAT() { return DISPSTAT.read(); }
    void writeDISPSTAT(uint16_t data) { DISPSTAT.write(data); }
    uint16_t readVCOUNT() { return VCOUNT; }
};

}  // namespace Core
}  // namespace RedPandaDS
#endif
