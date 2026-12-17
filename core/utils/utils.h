#ifndef UTILS_H
#define UTILS_H

#include <assert.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <regex>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "types.h"

namespace RedPandaDS {
namespace Core {

/**
 * @brief A helper function to perform a subtraction while removing potential underflows.
 *
 *
 * @tparam T An unsigned type
 * @returns `op1` - `op2` if `op1` >= `op2` else 0
 */
template <typename T>
inline T underflowSafeSubtract(T op1, T op2) {
    return (op1 >= op2) ? (op1 - op2) : 0;
}

/**
 * @brief Helper function to get the cycle count after apply a cycle ratio.
 *
 * @param value Cycle count to apply ratio to.
 * @param ratioFactor Ratio to apply.
 * @return cycles
 */
inline cycles applyCycleRatio(cycles value, cycles ratioFactor) {
    return value / ratioFactor + (value % ratioFactor != 0);
}

/**
 * @brief Convert a value into a hexadecimal string .
 *
 *
 * @tparam T An unsigned type
 *
 * @param val The number value to convert
 * @param size The size of the string -> how many hexidecimal places after the 0x.
 * Defaults to 8 -> 0x00000000
 *
 * @returns `std::string`
 */
template <typename T>
inline std::string hexString(T val, int size = 8) {
    std::stringstream stream;
    stream << "0x" << std::setfill('0') << std::setw(size)  // Force 0 padding
           << std::hex << val;
    return stream.str();
}

/**
 * @brief Read a bit in the passed data.
 *
 * @tparam T An unsigned type
 *
 * @param data The data to read bit from.
 * @param pos The index of the bit to read (0 indexed).
 */
template <typename T = uint32_t>
inline bool readBit(T data, uint8_t pos) {
    return (data >> pos) & 0b1;
}
/**
 * @brief Write a bit to the passed data.
 *
 * @tparam T An unsigned type
 *
 * @param data The data to write to.
 * @param value The value to write.
 * @param pos The index of the bit to write to (0 indexed).
 */
template <typename T = uint32_t>
inline void writeBit(T& data, bool value, uint8_t pos) {
    data = ((data) & ~(0b1 << pos)) | (((uint32_t)value) << pos);
}
/**
 * @brief Read a section of bits from data.
 *
 * @tparam T An unsigned type
 *
 * @param data The data to read bits from.
 * @param rangeStart The first bit to begin reading from (inclusive).
 * @param rangeEnd The last bit to end reading from (inclusive).
 */
template <typename T = uint32_t>
inline T readBits(T data, uint8_t rangeStart, uint8_t rangeEnd) {
    assert(rangeStart < rangeEnd);
    uint8_t size = rangeEnd - rangeStart + 1;
    return (data >> rangeStart) & (uint32_t)((uint64_t)(1 << size) - 1);
}
/**
 * @brief Write a section of bits to data.
 *
 * @tparam T An unsigned type
 *
 * @param data The data to write to.
 * @param value The value to write.
 * @param rangeStart The first bit to begin writing to (inclusive).
 * @param rangeEnd The last bit to end reading writing to (inclusive).
 */
template <typename T = uint32_t, typename V = uint32_t>
inline void writeBits(T& data, V value, uint8_t rangeStart, uint8_t rangeEnd) {
    assert(rangeStart < rangeEnd);
    uint8_t size = rangeEnd - rangeStart + 1;
    data =
        ((data) & ~(((uint32_t)((uint64_t)(1 << size) - 1)) << rangeStart)) | (value << rangeStart);
}

/**
 * @brief Calculate the ROR (Rotate Right) of a value.
 * Note: Function does not safety check that shift <= 31.
 *
 * @param value Value to rotate.
 * @param shift Number of bits to rotate by 0-31.
 * @return u32AndBool.data_u32 - The rotated value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool ROR(uint32_t value, uint8_t shift, uint32_t bitWidth = 32) {
    shift = shift % bitWidth;
    uint32_t rotatedValue = (value >> shift) | (value << (bitWidth - shift));
    bool carryOut = (value >> (shift - 1)) & 0b1;
    return {rotatedValue, carryOut};
}

/**
 * @brief Calculate the RRX (Rotate Right with Extend) of a value.
 *
 *
 * @param value Value to rotate.
 * @param carryIn Carry in flag.
 * @return u32AndBool.data_u32 - The rotated value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool RRX(uint32_t value, uint32_t carryIn, uint32_t bitWidth = 32) {
    uint32_t rotatedValue = (value >> 1) | (carryIn << (bitWidth - 1));
    bool carryOut = (value) & 0b1;
    return {rotatedValue, carryOut};
}

/**
 * @brief Calculate the ROL (Rotate Left) of a value.
 * Note: Function does not safety check that shift <= 31.
 *
 * @param value Value to rotate.
 * @param shift Number of bits to rotate by 0-31.
 * @param bitWidth The bit width of the value.
 * @return u32AndBool.data_u32 - The rotated value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool ROL(uint32_t value, uint8_t shift, uint32_t bitWidth = 32) {
    uint32_t rotatedValue = (value << shift) | (value >> (bitWidth - shift));
    bool carryOut = (value >> (bitWidth - shift)) & 0b1;
    return {rotatedValue, carryOut};
}

/**
 * @brief Calculate the LSR (Logical shift right) of a value.
 *
 * @param value Value to rotate.
 * @param shift Number of bits to shift by.
 * @param bitWidth The bit width of the value.
 * @return u32AndBool.data_u32 - The shifted value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool LSR(uint32_t value, uint8_t shift, uint32_t bitWidth = 32) {
    if (shift >= bitWidth) return {0, readBit(value, bitWidth - 1)};
    bool carryOut = readBit(value, shift - 1);
    value = value >> shift;
    return {value, carryOut};
}

/**
 * @brief Calculate the ASR (Arithmetic shift right) of a value.
 *
 * @param value Value to rotate.
 * @param shift Number of bits to shift by.
 * @param bitWidth The bit width of the value.
 * @return u32AndBool.data_u32 - The shifted value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool ASR(uint32_t value, uint8_t shift, uint32_t bitWidth = 32) {
    bool signExtend = readBit(value, bitWidth - 1);
    if (shift >= bitWidth)
        return {signExtend ? 0xFFFFFFFF : 0x00000000, readBit(value, bitWidth - 1)};
    bool carryOut = readBit(value, shift - 1);
    value = value >> shift;
    if (signExtend) {
        value = ((0 - 1) << bitWidth - shift) | value;
    }
    return {value, carryOut};
}

// Types of ARM shifts
#define ARM_SHIFT_LSL 0b00
#define ARM_SHIFT_LSR 0b01
#define ARM_SHIFT_ASR 0b10
#define ARM_SHIFT_ROR 0b11
#define ARM_SHIFT_RRX 0b100

/**
 * @brief Implements ARM shift() function.
 * https://developer.arm.com/documentation/ddi0406/c/Application-Level-Architecture/Instruction-Details/Shifts-applied-to-a-register/Pseudocode-details-of-instruction-specified-shifts-and-rotates?lang=en
 *
 * @param type Type of shift to apply.
 * @param value Value to shift.
 * @param shift The amount to shift by.
 * @param carryIn The current carry in value.
 * @param bitWidth The bit width of the value.
 * @return u32AndBool.data_u32 - The shifted value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool ARMShift(uint8_t type, uint32_t value, uint8_t shift, bool carryIn,
                           uint32_t bitWidth = 32) {
    if (!shift) return {value, carryIn};
    switch (type) {
        // Logical shift left.
        case ARM_SHIFT_LSL: {
            bool carryOut = readBit(value, bitWidth - shift);
            value = value << shift;
            return {value, carryOut};
        }
        // Logical shift right.
        case ARM_SHIFT_LSR: {
            return LSR(value, shift, bitWidth);
        }
        // Arithmetic shift right.
        case ARM_SHIFT_ASR: {
            return ASR(value, shift, bitWidth);
        }
        // Rotate Right.
        case ARM_SHIFT_ROR: {
            return ROR(value, shift, bitWidth);
        }
        // Rotate Right with Extend.
        case ARM_SHIFT_RRX: {
            return RRX(value, carryIn, bitWidth);
        }
        default:
            break;
    }
    // Unknown shift type
    return {value, carryIn};
}
inline u32AndBool ARMShift(uint32_t value, const decodeShiftResult& shiftType, bool carryIn,
                           uint32_t bitWidth = 32) {
    return ARMShift(shiftType.shiftType, value, shiftType.shiftAmount, carryIn, bitWidth);
}

/**
 * @brief Implements ARMExpandImm_C - used to extract an 32 bit immediate from a 12 bit encoding.
 * https://developer.arm.com/documentation/ddi0406/cb/Application-Level-Architecture/ARM-Instruction-Set-Encoding/Data-processing-and-miscellaneous-instructions/Modified-immediate-constants-in-ARM-instructions
 *
 * @param imm12 Raw binary encoding of the encoding.
 * @param carryIn Carry in flag.
 *
 * @return u32AndBool.data_u32 - The decoded immediate value.
 *
 * u32AndBool.data_bool - Carry out flag.
 */
inline u32AndBool ARMExpandImm_C(uint32_t imm12, bool carryIn) {
    uint32_t amount = readBits(imm12, 8, 11) * 2;
    uint32_t imm8 = readBits(imm12, 0, 7);
    return amount == 0 ? u32AndBool{imm8, carryIn} : ROR(imm8, amount);
}
/**
 * @brief Implements AddWithCarry - used to add two numbers with a carry value.
 * https://developer.arm.com/documentation/ddi0406/c/Application-Level-Architecture/Application-Level-Programmers--Model/ARM-core-data-types-and-arithmetic/Integer-arithmetic?lang=en
 *
 * @param operand1 First operand
 * @param operand2 Second operand
 * @param carryIn
 * @return u32WithCarryAndOverflow
 */
inline u32WithCarryAndOverflow ARMAddWithCarry(uint32_t operand1, uint32_t operand2, bool carryIn) {
    uint64_t unsignedSum = uint64_t(operand1) + uint64_t(operand2) + uint64_t(carryIn);
    int64_t signedSum = int64_t(int32_t(operand1)) + int64_t(int32_t(operand2)) + uint64_t(carryIn);
    uint32_t result = uint32_t(unsignedSum & 0xFFFFFFFF);
    bool carryOut = uint64_t(result) != unsignedSum;
    bool overflow = int64_t(int32_t(result)) != signedSum;
    return {result, carryOut, overflow};
}
/**
 * @brief Implements DecodeImmShift - used to decode a shift operation.
 * https://developer.arm.com/documentation/ddi0602/2025-12/Shared-Pseudocode/aarch32-functions-common?lang=en
 *
 * @param srcType The source 2 bits used to determine type.
 * @param amount The source 5 bits used to determine amount.
 * @return decodeShiftResult.shiftType - The type of shift.
 *
 * decodeShiftResult.shiftAmount - The amount of shifting.
 */
inline decodeShiftResult ARMDecodeImmShift(uint8_t srcType, uint8_t amount) {
    uint8_t shiftType = srcType;
    uint8_t shiftAmount = amount;
    // Special cases:
    if (shiftType == ARM_SHIFT_ROR && shiftAmount == 0) {
        shiftType = ARM_SHIFT_RRX;
        shiftAmount = 1;
    }
    if ((shiftType == ARM_SHIFT_LSR || shiftType == ARM_SHIFT_ASR) && shiftAmount == 0) {
        shiftAmount = 32;
    }
    return {shiftType, shiftAmount};
}

/**
 * @brief Convert a string to lower case. Modifies the input param directly
 *
 * @param input String to modify
 */
inline void toLowerCase(std::string& input) {
    std::transform(input.begin(), input.end(), input.begin(),
                   [](unsigned char c) { return std::tolower(c); });
}

/**
 * @brief Convert a string to upper case. Modifies the input param directly
 *
 * @param input String to modify
 */
inline void toUpperCase(std::string& input) {
    std::transform(input.begin(), input.end(), input.begin(),
                   [](unsigned char c) { return std::toupper(c); });
}

/**
 * @brief Remove all leading and trailing whitespace from a string.
 *
 * @param str String to clean up.
 * @return std::string
 */
inline std::string trim(const std::string& str) {
    std::regex whiteSpaceRegex("^\\s*|\\s*$");
    return std::regex_replace(str, whiteSpaceRegex, "");
}

/**
 * @brief Check whether an element of type `T` exists in an array.
 *
 * @param vec The vector to search
 * @param element Element to find within the vector.
 *
 * @returns bool
 */
template <typename T>
inline bool vecContains(const std::vector<T>& vec, const T& element) {
    return std::find(vec.begin(), vec.end(), element) != vec.end();
}

/**
 * @brief Check whether a key exists within a map.
 *
 * @param map The map to search.
 * @param key Key to check existence of.
 * @returns bool
 */
template <typename T1, typename T2>
inline bool mapHasKey(const std::unordered_map<T1, T2>& map, const T1& key) {
    return map.find(key) != map.end();
}

/**
 * @brief Finds the most significant 1 bit in a value. Return value is 0-indexed.
 * Returns 32 if the input is 0.
 *
 * @param value The value to find MSB of.
 * @return uint32_t
 */
inline uint32_t getMSB(uint32_t value) {
    for (int i = 31; i >= 0; i--) {
        if (value & (0b1 << i)) return i;
    }
    return 32;
}

/**
 * @brief Finds the least significant 1 bit in a value. Return value is 0-indexed.
 * Returns 32 if the input is 0.
 *
 * @param value The value to find LSB of.
 * @return uint32_t
 */
inline uint32_t getLSB(uint32_t value) {
    for (int i = 0; i < 32; i++) {
        if (value & (0b1 << i)) return i;
    }
    return 32;
}

/**
 * @brief Returns the 16-Bit Cyclic Redundancy Check (CRC16) checksum of the passed data.
 * See https://problemkaputt.de/gbatek.htm#biosmiscfunctions
 *
 * @param data Data to checksum.
 * @param size The number of bytes to check.
 * @param initialData Optional argument. Set initial CRC data.
 *
 * @return uint16_t
 */
inline uint16_t getCRC16(const uint8_t* data, uint16_t size, uint32_t initialData = 0xFFFF) {
    uint16_t crc = initialData;
    for (uint32_t i = 0; i < size; i++) {
        // Process the next byte,
        crc ^= data[i];
        // Apply the polynomial and shifts.
        for (uint32_t j = 0; j < 8; j++) {
            uint16_t shifted = crc >> 1;

            bool carry = crc & 0b1;
            if (carry) shifted = shifted ^ 0xA001;

            crc = shifted;
        }
    }
    return crc;
}

/**
 * @brief Returns the integer square root (floor of the square root) of the passed value.
 *
 * @param value Unsigned 64-bit integer to calculate the square root of.
 *
 * @return uint32_t
 */
inline static uint32_t integerSquareRoot(uint64_t value) {
    uint64_t low = 0;
    uint64_t high = UINT32_MAX;

    while (low < high) {
        const uint64_t mid = low + (high - low + 1) / 2;

        if (mid <= value / mid)
            low = mid;
        else
            high = mid - 1;
    }

    return static_cast<uint32_t>(low);
}

/**
 * @brief Copy the raw bytes of a field into a buffer at the given offset.
 * Byte order is the host's, so this gives little-endian output only on a little-endian host.
 * Does not bounds check.
 *
 * @tparam T A trivially copyable type (including fixed size arrays)
 *
 * @param dest The buffer to write to.
 * @param offset Byte offset into `dest`.
 * @param field The value to copy.
 */
template <typename T>
inline void writeField(uint8_t* dest, size_t offset, const T& field) {
    static_assert(std::is_trivially_copyable_v<T>, "field must be trivially copyable");
    std::memcpy(dest + offset, &field, sizeof(field));
}

}  // namespace Core
}  // namespace RedPandaDS

#endif
