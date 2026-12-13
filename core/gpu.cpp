#include "gpu.h"

#include "interconnect.h"
#include "lcd.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
NDS_GPU::NDS_GPU() {
}
// ==================================================================================================
NDS_GPU::~NDS_GPU() {
}
// ==================================================================================================
void NDS_GPU::reset() {
    currentDot = 0;
    currentCycle = 0;
    targetCycle = 0;

    VCOUNT = 0;
}
// ==================================================================================================
cycles NDS_GPU::cycle() {
    cycles cyclesRan = 0;
    while (currentCycle < targetCycle) {
        renderDot();
        currentCycle += CYCLES_PER_DOT;
    }
    return cyclesRan;
}
// ==================================================================================================
void NDS_GPU::renderDot() {
    VCOUNT = currentDot / DOTS_PER_SCANLINE;
    uint32_t currentDotInScanline = currentDot % DOTS_PER_SCANLINE;

    if (VCOUNT >= VISIBLE_SCANLINES) {
        // VBlanking.
    } else {
        // Dots 0-255 are visible.
        if (currentDotInScanline < DOTS_PER_HDRAW) {
            // HDrawing.
        } else {
            // HBlanking.
        }
    }
    // Update the current dot to draw next cycle.
    currentDot = (currentDot + 1) % DOTS_PER_FRAME;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
