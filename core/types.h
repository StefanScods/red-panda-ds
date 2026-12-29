#ifndef TYPES_H
#define TYPES_H

#include <cassert>
#include <cstdint>

namespace RedPandaDS {
namespace Core {

#define INVALID_MEM_32BIT 0xFFFFFFFF
#define INVALID_MEM_16BIT 0xFFFF
#define INVALID_MEM_8BIT 0xFF

typedef uint64_t cycles;

/**
 * @brief return type of bus reads / writes
 *
 * @param data The value of data read / written
 * @param numCycles The number of cycles this action took
 * @param uint32_t The size of the data in bits (32, 16 or 8)
 */
struct busPayload {
    uint32_t data;
    cycles numCycles;
    uint32_t size;
};

// ARM helper function return types.
struct u32AndBool {
    uint32_t data_u32;
    bool data_bool;
};
struct u32WithCarryAndOverflow {
    uint32_t data_u32;
    bool carry;
    bool overflow;
};
struct decodeShiftResult {
    uint8_t shiftType;
    uint8_t shiftAmount;
};

// Interrupt Flags.
namespace InterruptFlags {
enum InterruptFlags : uint8_t {
    LCD_VBlank = 0,
    LCD_HBlank = 1,
    LCD_VCounterMatch = 2,
    Timer0Overflow = 3,
    Timer1Overflow = 4,
    Timer2Overflow = 5,
    Timer3Overflow = 6,
    SIO_RTC = 7,
    DMA0 = 8,
    DMA1 = 9,
    DMA2 = 10,
    DMA3 = 11,
    Keypad = 12,
    GBA_Slot = 13,
    IPC_Sync = 16,
    IPC_SendFIFOEmpty = 17,
    IPC_RecvFIFONotEmpty = 18,
    NDS_SlotTransferComplete = 19,
    NDS_SlotIREQ_MC = 20,
    GeometryFIFO = 21,
    ScreensUnfolding = 22,
    SPI = 23,
    Wifi = 24,
};
}
}  // namespace Core
}  // namespace RedPandaDS

#endif
