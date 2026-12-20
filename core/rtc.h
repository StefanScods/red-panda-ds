#ifndef RTC_H
#define RTC_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

class ARM;

namespace RealTimeClockState {
enum RealTimeClockState : uint8_t { Idle = 0, Command, Write, Read };
}

class ARM7TDMI_RealTimeClock {
private:
    bool io = false;
    bool clk = false;
    bool select = false;
    bool ioDir = false;
    bool clkDir = false;
    bool selectDir = false;

    // Transfer state
    uint8_t shiftReg = 0;   // Byte being assembled or shifted out
    uint8_t bitIndex = 0;   // Bits done in the current byte
    uint8_t byteIndex = 0;  // Data byte within the selected register
    uint8_t regIndex = 0;   // Register chosen by the command
    bool msbFirst = false;  // Game sends the command and data bytes MSB first
    bool pendingCommit = false;  // Date/time registers were written during this transfer

    // Seconds added to the host clock (set when a game writes the date/time)
    int64_t timeOffset = 0;

    RealTimeClockState::RealTimeClockState state = RealTimeClockState::Idle;
    uint8_t status1;
    uint8_t status2;
    uint8_t date[4];
    uint8_t time[3];
    uint8_t alarm1[3];
    uint8_t alarm2[3];
    uint8_t clockAdjust;
    uint8_t free;

public:
    /**
     * @brief Resets the RTC to its initial state.
     */
    void reset();
    /**
     * @brief Resets all register values to their initial state.
     */
    void resetRegisters();

    /**
     * @brief Converts a decimal value to BCD encoding.
     * @param value Decimal value to convert.
     */
    static uint8_t toBCD(uint8_t value);
    /**
     * @brief Converts a BCD-encoded value to decimal.
     * @param value BCD-encoded value to convert.
     */
    static uint8_t fromBCD(uint8_t value);
    /**
     * @brief Reverses the bit order of a byte.
     * @param value Byte whose bits are reversed.
     */
    static uint8_t reverseBits(uint8_t value);

    /**
     * @brief Number of data bytes in a register (1, 3 or 7).
     */
    static uint8_t regSize(uint8_t index);

    /**
     * @brief Updates the date/time registers from the host clock plus timeOffset.
     */
    void updateDateTime();

    /**
     * @brief Applies a date/time written by the game by adjusting timeOffset.
     * @param fullDate true for the Date and Time register, false for the Time register.
     */
    void commitDateTime(bool fullDate);

    /**
     * @brief Ends the current transfer (select went low).
     */
    void endTransfer();

    /**
     * @brief Loads the next byte of the selected register into the shift register.
     */
    void loadReadByte();

    /**
     * @brief Reads one data byte from a register.
     * @param index Register index.
     * @param byte Byte index within the register.
     * @return The register byte value.
     */
    uint8_t readRegByte(uint8_t index, uint8_t byte) const;
    /**
     * @brief Writes one data byte to a register.
     * @param index Register index.
     * @param byte Byte index within the register.
     * @param value Value to write.
     */
    void writeRegByte(uint8_t index, uint8_t byte, uint8_t value);

    // Accessors
    uint16_t read();
    void write(uint16_t data);
};

}  // namespace Core
}  // namespace RedPandaDS

#endif