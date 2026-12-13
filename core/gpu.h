#ifndef GPU_H
#define GPU_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

// Forward declarations.
class Interconnect;
class NDS_LCD;

class NDS_GPU {
private:
    Interconnect* bus = nullptr;
    NDS_LCD* lcd = nullptr;

    cycles currentCycle = 0;
    cycles targetCycle = 0;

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
};

}  // namespace Core
}  // namespace RedPandaDS
#endif
