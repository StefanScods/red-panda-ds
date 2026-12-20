#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

// Forward Declares.
class ARM;


// ==================================================================================================
// Controller.
// ==================================================================================================
class NDS_Controller {
private:
public:
    /**
     * @brief Resets the NDS_Controller to its initial state.
     */
    void reset();
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
