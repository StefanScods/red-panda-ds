#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "spi.h"
#include "types.h"

namespace RedPandaDS {
namespace Core {

#define BUTTON_ACCESSOR_DEFINITIONS(name)     \
    bool is_##name##_button_released() {      \
        return name##_ButtonReleased;         \
    }                                         \
    void set_##name##_button(bool released) { \
        name##_ButtonReleased = released;     \
    }                                         \
    void release_##name##_button() {          \
        name##_ButtonReleased = true;         \
    }                                         \
    void press_##name##_button() {            \
        name##_ButtonReleased = false;        \
    }

// Forward Declares.
class ARM;

// ==================================================================================================
// Controller.
// ==================================================================================================
class NDS_Controller : public SPIDevice {
private:
    bool a_ButtonReleased;
    bool b_ButtonReleased;
    bool x_ButtonReleased;
    bool y_ButtonReleased;

    bool leftDPad_ButtonReleased;
    bool rightDPad_ButtonReleased;
    bool upDPad_ButtonReleased;
    bool downDPad_ButtonReleased;

    bool r_ButtonReleased;
    bool l_ButtonReleased;
    bool start_ButtonReleased;
    bool select_ButtonReleased;

    bool DEBUG_ButtonReleased;

    bool penDown;
    bool foldedHinge;

    uint16_t KEYCNT;

public:
    NDS_Controller();
    /**
     * @brief Resets the NDS_Controller to its initial state.
     */
    void reset();

    // Button accessors.
    BUTTON_ACCESSOR_DEFINITIONS(a);
    BUTTON_ACCESSOR_DEFINITIONS(b);
    BUTTON_ACCESSOR_DEFINITIONS(x);
    BUTTON_ACCESSOR_DEFINITIONS(y);
    BUTTON_ACCESSOR_DEFINITIONS(l);
    BUTTON_ACCESSOR_DEFINITIONS(r);
    BUTTON_ACCESSOR_DEFINITIONS(start);
    BUTTON_ACCESSOR_DEFINITIONS(select);
    BUTTON_ACCESSOR_DEFINITIONS(leftDPad);
    BUTTON_ACCESSOR_DEFINITIONS(rightDPad);
    BUTTON_ACCESSOR_DEFINITIONS(upDPad);
    BUTTON_ACCESSOR_DEFINITIONS(downDPad);

    // Accessors.
    uint16_t readKEYINPUT();
    uint16_t readKEYCNT();
    void writeKEYCNT(uint16_t data);
    uint16_t readEXTKEYIN();

    // Function overrides.
    void startTransaction() override;
    uint8_t transfer(uint8_t value) override;
    void endTransaction() override;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
