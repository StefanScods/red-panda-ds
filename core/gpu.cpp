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
    currentCycle = 0;
    targetCycle = 0;
}
// ==================================================================================================
cycles NDS_GPU::cycle() {
    cycles cyclesRan = 0;
    while (currentCycle < targetCycle) {
        currentCycle++;
    }
    return cyclesRan;
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
