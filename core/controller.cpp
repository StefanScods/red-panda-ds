#include "controller.h"

#include "cpu.h"
#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {
// ==================================================================================================
// Controller.
// ==================================================================================================
NDS_Controller::NDS_Controller() : SPIDevice(SPIDeviceType::Touchscreen) {
}
// ==================================================================================================
void NDS_Controller::reset() {
    a_ButtonReleased = false;
    b_ButtonReleased = false;
    x_ButtonReleased = false;
    y_ButtonReleased = false;

    leftDPad_ButtonReleased = false;
    rightDPad_ButtonReleased = false;
    upDPad_ButtonReleased = false;
    downDPad_ButtonReleased = false;

    r_ButtonReleased = false;
    l_ButtonReleased = false;
    start_ButtonReleased = false;
    select_ButtonReleased = false;

    DEBUG_ButtonReleased = false;

    penDown = false;
    foldedHinge = false;
}
// ==================================================================================================
uint16_t NDS_Controller::readKEYINPUT() {
    uint16_t result = 0;
    writeBit(result, a_ButtonReleased, 0);
    writeBit(result, b_ButtonReleased, 1);
    writeBit(result, select_ButtonReleased, 2);
    writeBit(result, start_ButtonReleased, 3);
    writeBit(result, rightDPad_ButtonReleased, 4);
    writeBit(result, leftDPad_ButtonReleased, 5);
    writeBit(result, upDPad_ButtonReleased, 6);
    writeBit(result, downDPad_ButtonReleased, 7);
    writeBit(result, r_ButtonReleased, 8);
    writeBit(result, l_ButtonReleased, 9);
    return result;
}
// ==================================================================================================
uint16_t NDS_Controller::readKEYCNT() {
    return KEYCNT;
}
// ==================================================================================================
void NDS_Controller::writeKEYCNT(uint16_t data) {
    KEYCNT = data & 0b1100001111111111;
}
// ==================================================================================================
uint16_t NDS_Controller::readEXTKEYIN() {
    uint16_t result = 0;
    writeBit(result, x_ButtonReleased, 0);
    writeBit(result, y_ButtonReleased, 1);
    writeBit(result, 1, 2);
    writeBit(result, DEBUG_ButtonReleased, 3);
    writeBit(result, 1, 4);
    writeBit(result, 1, 5);
    writeBit(result, penDown, 6);
    writeBit(result, foldedHinge, 7);
    return result;
}
// ==================================================================================================
// Touchscreen.
// ==================================================================================================
void NDS_Controller::startTransaction() {
}
// ==================================================================================================
uint8_t NDS_Controller::transfer(uint8_t value) {
    return 0;
}
// ==================================================================================================
void NDS_Controller::endTransaction() {
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
