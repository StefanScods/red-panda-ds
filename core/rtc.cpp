#include "rtc.h"

#include <cassert>
#include <chrono>
#include <cstring>
#include <ctime>

#include "cpu.h"
#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1

#include "logger.h"

namespace RedPandaDS {
namespace Core {
// ==================================================================================================
std::tm toLocalTime(std::time_t t) {
    std::tm out{};
#ifdef _WIN32
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
    return out;
}
std::time_t hostTime() {
    return std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::reset() {
    io = false;
    clk = false;
    select = false;
    ioDir = false;
    clkDir = false;
    selectDir = false;

    state = RealTimeClockState::Idle;

    shiftReg = 0;
    bitIndex = 0;
    byteIndex = 0;
    regIndex = 0;
    pendingCommit = false;
    timeOffset = 0;

    resetRegisters();

    // Power on default is 24 hour mode.
    writeBit(status1, true, 1);
    updateDateTime();
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::resetRegisters() {
    status1 = 0x0;
    status2 = 0x0;
    updateDateTime();
    memset(alarm1, 0, sizeof(alarm1));
    memset(alarm2, 0, sizeof(alarm2));
    clockAdjust = 0x00;
    free = 0x00;
}
// ==================================================================================================
uint8_t ARM7TDMI_RealTimeClock::toBCD(uint8_t value) {
    uint8_t result = 0;
    writeBits(result, value / 10, 4, 7);
    writeBits(result, value % 10, 0, 3);
    return result;
}
// ==================================================================================================
uint8_t ARM7TDMI_RealTimeClock::fromBCD(uint8_t value) {
    return readBits(value, 4, 7) * 10 + readBits(value, 0, 3);
}
// ==================================================================================================
uint8_t ARM7TDMI_RealTimeClock::reverseBits(uint8_t value) {
    uint8_t result = 0;
    for (uint8_t i = 0; i < 8; i++) {
        writeBit(result, readBit(value, i), 7 - i);
    }
    return result;
}
// ==================================================================================================
uint8_t ARM7TDMI_RealTimeClock::regSize(uint8_t index) {
    static constexpr uint8_t sizes[8] = {1, 3, 7, 1, 1, 3, 3, 1};
    if (index > 7) {
        return 0;
    }
    return sizes[index];
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::updateDateTime() {
    const std::tm localTime = toLocalTime(hostTime() + static_cast<std::time_t>(timeOffset));

    date[0] = toBCD(localTime.tm_year % 100);
    date[1] = toBCD(localTime.tm_mon + 1);
    date[2] = toBCD(localTime.tm_mday);
    date[3] = toBCD(localTime.tm_wday);
    // Switch between 24 and 12 hour time.
    uint8_t hour = localTime.tm_hour;
    const bool pm = hour >= 12;
    if (!readBit(status1, 1)) hour %= 12;  // 12 hour mode is 00-11 plus the PM flag.
    time[0] = toBCD(hour);
    writeBit(time[0], pm, 6);
    time[1] = toBCD(localTime.tm_min);
    time[2] = toBCD(localTime.tm_sec);
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::commitDateTime(bool fullDate) {
    // Keep ticking from the host clock, shifted so "now" matches what the game programmed.
    std::tm localTime = toLocalTime(hostTime() + static_cast<std::time_t>(timeOffset));

    if (fullDate) {
        localTime.tm_year = 100 + fromBCD(date[0]);  // 2000-2099.
        localTime.tm_mon = fromBCD(date[1]) - 1;
        localTime.tm_mday = fromBCD(date[2]);
    }

    int hour = fromBCD(readBits(time[0], 0, 5));
    if (!readBit(status1, 1)) {
        hour %= 12;
        if (readBit(time[0], 6)) hour += 12;
    }
    localTime.tm_hour = hour;
    localTime.tm_min = fromBCD(readBits(time[1], 0, 6));
    localTime.tm_sec = fromBCD(readBits(time[2], 0, 6));
    localTime.tm_isdst = -1;

    // Ignore garbage.
    if (localTime.tm_mon < 0 || localTime.tm_mon > 11 || localTime.tm_mday < 1 ||
        localTime.tm_mday > 31 || localTime.tm_hour > 23 || localTime.tm_min > 59 ||
        localTime.tm_sec > 59) {
        LogError("Ignoring invalid RTC date/time write: "
                 << localTime.tm_year + 1900 << "-" << localTime.tm_mon + 1 << "-"
                 << localTime.tm_mday << " " << localTime.tm_hour << ":" << localTime.tm_min << ":"
                 << localTime.tm_sec);
        return;
    }

    LogDebug("Commited RTC date/time: " << localTime.tm_year + 1900 << "-" << localTime.tm_mon + 1
                                        << "-" << localTime.tm_mday << " " << localTime.tm_hour
                                        << ":" << localTime.tm_min << ":" << localTime.tm_sec);

    const std::time_t target = std::mktime(&localTime);
    if (target == static_cast<std::time_t>(-1)) return;
    timeOffset = static_cast<int64_t>(target) - static_cast<int64_t>(hostTime());
}
// ==================================================================================================
uint16_t ARM7TDMI_RealTimeClock::read() {
    uint16_t result = 0;
    writeBit(result, io, 0);
    writeBit(result, clk, 1);
    writeBit(result, select, 2);
    writeBit(result, ioDir, 4);
    writeBit(result, clkDir, 5);
    writeBit(result, selectDir, 6);
    return result;
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::endTransfer() {
    // A write to the date/time registers takes effect once the whole transfer is done.
    if (state == RealTimeClockState::Write && pendingCommit) {
        commitDateTime(regIndex == 0x2);
    }
    pendingCommit = false;
    bitIndex = 0;
    state = RealTimeClockState::Idle;
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::loadReadByte() {
    // Past the end of a register there is nothing to read. Don't log for the prefetch.
    shiftReg = (byteIndex < regSize(regIndex)) ? readRegByte(regIndex, byteIndex) : 0;
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::write(uint16_t data) {
    // LogMsg("RTC Write: " << PrintHex(data));
    bool prev_clk = clk;
    bool prev_select = select;
    clk = readBit(data, 1);
    select = readBit(data, 2);
    ioDir = readBit(data, 4);
    clkDir = readBit(data, 5);
    selectDir = readBit(data, 6);
    if (ioDir) io = readBit(data, 0);

    const bool selectRising = !prev_select && select;
    const bool clkRising = !prev_clk && clk;
    const bool clkFalling = prev_clk && !clk;

    // Select low ends any transfer.
    if (!select) {
        endTransfer();
        return;
    }

    // RTC State Machine.
    switch (state) {
        case RealTimeClockState::Idle: {
            if (selectRising) {
                state = RealTimeClockState::Command;
                bitIndex = 0;
                shiftReg = 0;
            }
            break;
        }

        case RealTimeClockState::Command: {
            if (!ioDir) return;
            if (!clkRising) return;

            // Shift the new bit in at the top (the first bit received ends up in bit 0).
            shiftReg >>= 1;
            writeBit(shiftReg, io, 7);
            if (++bitIndex < 8) return;
            // Command is finished.
            bitIndex = 0;

            // The command is 0110 + 3 register bits + R/W. Games send it either LSB first.
            uint8_t cmd = 0;
            if (readBits(shiftReg, 0, 3) == 0b0110) {
                cmd = shiftReg;
            } else {
                // Detect a bad command.
                LogError("Bad RTC command: " << PrintHex(shiftReg));
                state = RealTimeClockState::Idle;
                break;
            }

            regIndex = readBits(cmd, 4, 6);
            byteIndex = 0;
            if (readBit(cmd, 7)) {
                state = RealTimeClockState::Read;
                // Latch a fresh timestamp for the whole read.
                if (regIndex == 0x2 || regIndex == 0x6) updateDateTime();
                loadReadByte();
            } else {
                state = RealTimeClockState::Write;
                pendingCommit = false;
                shiftReg = 0;
            }
            break;
        }

        case RealTimeClockState::Read: {
            if (ioDir) return;
            if (!clkFalling) return;

            // RTC drives SIO.
            io = readBit(shiftReg, 0);
            shiftReg >>= 1;
            if (++bitIndex < 8) return;
            // Move to the next byte.
            bitIndex = 0;
            byteIndex++;
            loadReadByte();
            break;
        }

        case RealTimeClockState::Write: {
            if (!ioDir) return;
            if (!clkRising) return;

            shiftReg >>= 1;
            writeBit(shiftReg, io, 7);
            if (++bitIndex < 8) return;
            // Move to the next byte.
            bitIndex = 0;

            writeRegByte(regIndex, byteIndex, shiftReg);
            byteIndex++;
            break;
        }

        default: {
            // Unreachable.
            assert(0);
            break;
        }
    }
}
// ==================================================================================================
uint8_t ARM7TDMI_RealTimeClock::readRegByte(uint8_t index, uint8_t byte) const {
    if (byte >= regSize(index)) {
        LogError("Invalid RTC byte index " << PrintHex(byte) << " for reg " << PrintHex(index));
        return INVALID_MEM_8BIT;
    }
    LogDebug("Read Index: " << PrintHex(index) << ", Byte: " << PrintHex(byte));

    switch (index) {
        case 0x0: {  // Status 1.
            return status1;
        }
        case 0x1: {  // Alarm 1 (INT1).
            return alarm1[byte];
        }
        case 0x2: {  // Date and Time (7 bytes).
            return byte < 4 ? date[byte] : time[byte - 4];
        }
        case 0x3: {  // Clock adjust.
            return clockAdjust;
        }
        case 0x4: {  // Status 2.
            return status2;
        }
        case 0x5: {  // Alarm 2 (INT2).
            return alarm2[byte];
        }
        case 0x6: {  // Time.
            return time[byte];
        }
        case 0x7: {  // Free register.
            return free;
        }
        default:
            LogError("Unsupported read from RTC Reg: " << PrintHex(index));
            break;
    }
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void ARM7TDMI_RealTimeClock::writeRegByte(uint8_t index, uint8_t byte, uint8_t value) {
    if (byte >= regSize(index)) {
        LogError("Invalid RTC byte index " << PrintHex(byte) << " for reg " << PrintHex(index));
        return;
    }
    LogDebug("Write Index: " << PrintHex(index) << ", Byte: " << PrintHex(byte)
                             << ", Value: " << PrintHex(value));

    switch (index) {
        case 0x0: {  // Status 1.
            if (readBit(value, 0)) {
                resetRegisters();
                break;
            }
            // Only the 24 hour bit and the two general purpose bits (1-3) are writable.
            writeBits(status1, readBits(value, 1, 3), 1, 3);
            break;
        }
        case 0x1: {  // Alarm 1 (INT1).
            alarm1[byte] = value;
            break;
        }
        case 0x2: {  // Date and Time (7 bytes).
            if (byte < 4)
                date[byte] = value;
            else
                time[byte - 4] = value;
            pendingCommit = true;
            break;
        }
        case 0x3: {  // Clock adjust.
            clockAdjust = value;
            break;
        }
        case 0x4: {  // Status 2.
            status2 = value;
            break;
        }
        case 0x5: {  // Alarm 2 (INT2).
            alarm2[byte] = value;
            break;
        }
        case 0x6: {  // Time.
            time[byte] = value;
            pendingCommit = true;
            break;
        }
        case 0x7: {  // Free register.
            free = value;
            break;
        }
        default:
            LogError("Unsupported write to RTC Reg: " << PrintHex(index));
            break;
    }
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
