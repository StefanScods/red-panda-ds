#include "gpu.h"

#include "interconnect.h"
#include "lcd.h"
#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// Control Regs.
// ==================================================================================================
void NDS_GPU_DISPSTAT::reset() {
    hBlank = 0;
    vBlank = 0;
    vCountComp = 0;
    vBlankIRQEnable = 0;
    hBlankIRQEnable = 0;
    vCountCompIRQEnable = 0;
    vCountCompSetting = 0;
}
// ==================================================================================================
uint16_t NDS_GPU_DISPSTAT::read() const {
    uint16_t result;
    writeBit(result, hBlank, 0);
    writeBit(result, vBlank, 1);
    writeBit(result, vCountComp, 2);
    writeBit(result, vBlankIRQEnable, 3);
    writeBit(result, hBlankIRQEnable, 4);
    writeBit(result, vCountCompIRQEnable, 5);
    uint16_t vCountLayout =
        (readBits(vCountCompSetting, 0, 7) << 1) | readBit(vCountCompSetting, 8);
    writeBits(result, vCountLayout, 7, 15);
    return result;
}
// ==================================================================================================
void NDS_GPU_DISPSTAT::write(uint16_t data) {
    // hBlank read only.
    // vBlank read only.
    // vCounter read only.
    vBlankIRQEnable = readBit(data, 3);
    hBlankIRQEnable = readBit(data, 4);
    vCountCompIRQEnable = readBit(data, 5);
    vCountCompSetting = (readBit(data, 7) << 8) | readBits(data, 8, 15);
}
// ==================================================================================================
// NDS GPU.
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
    state = NDS_GPUFrameState::DrawStart;

    DISPSTAT.reset();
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
    uint32_t currentDotInScanline = currentDot % DOTS_PER_SCANLINE;

    // Handle the start of the scanline.
    if (currentDotInScanline == 0) {
        VCOUNT = currentDot / DOTS_PER_SCANLINE;
        DISPSTAT.vCountComp = 0;
        if (DISPSTAT.vCountCompSetting == VCOUNT) {
            DISPSTAT.vCountComp = 1;
            if (DISPSTAT.vCountCompIRQEnable) {
                bus->sendInterrupt(InterruptFlags::LCD_VCounterMatch);
            }
        }
    }
    // Render dot state machine.
    switch (state) {
        // Draw.
        case NDS_GPUFrameState::DrawStart: {
            DISPSTAT.hBlank = 0;
            DISPSTAT.vBlank = 0;
            state = NDS_GPUFrameState::Draw;
            [[fallthrough]];
        }
        case NDS_GPUFrameState::Draw: {
            // Push pixel....

            // Move to HBlank.
            if (currentDotInScanline >= DOTS_PER_HDRAW - 1) {
                state = NDS_GPUFrameState::HBlankStart;
            }
            break;
        }

        // HBlank
        case NDS_GPUFrameState::HBlankStart: {
            DISPSTAT.hBlank = 1;
            if (DISPSTAT.hBlankIRQEnable) {
                bus->sendInterrupt(InterruptFlags::LCD_HBlank);
            }
            DISPSTAT.vBlank = 0;
            state = NDS_GPUFrameState::HBlank;
            [[fallthrough]];
        }
        case NDS_GPUFrameState::HBlank: {
            // Scanline (HBlank) is done.
            if (currentDotInScanline >= DOTS_PER_SCANLINE - 1) {
                // Move to either the next line or
                state = (VCOUNT < VISIBLE_SCANLINES - 1) ? NDS_GPUFrameState::DrawStart
                                                         : NDS_GPUFrameState::VBlankStart;
            }
            break;
        }

        // VBlank
        case NDS_GPUFrameState::VBlankStart: {
            if (postFrameEndCallback != nullptr) postFrameEndCallback();
            DISPSTAT.hBlank = 0;
            DISPSTAT.vBlank = 1;
            if (DISPSTAT.vBlankIRQEnable) {
                bus->sendInterrupt(InterruptFlags::LCD_VBlank);
            }
            state = NDS_GPUFrameState::VBlank;
            [[fallthrough]];
        }
        case NDS_GPUFrameState::VBlank: {
            // VBlank is done.
            if (currentDotInScanline >= DOTS_PER_SCANLINE - 1 && VCOUNT >= TOTAL_SCANLINES - 1) {
                state = NDS_GPUFrameState::DrawStart;
            }
            break;
        }

        default:
            assert(0);  // Unreachable.
    }
    // Update the current dot to draw next cycle.
    currentDot = (currentDot + 1) % DOTS_PER_FRAME;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
