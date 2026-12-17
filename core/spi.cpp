#include "spi.h"

#include <cassert>

#include "cpu.h"
#include "utils.h"

// Control print statements.
#define LOG_LEVEL 1
#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
void ARM7TDMI_SPIController::reset() {
    baudrate = 0;
    dsiBaudrate = false;
    selectedDevice = SPIDeviceType::Reserved;
    busy = false;
    transferSize = false;
    irqRequest = false;
    spiBusEnable = false;

    SPIDATA_out = 0;
    SPIDATA_in = 0;
    cyclesRemaining = 0;
    activeTransaction = false;
}
// ==================================================================================================
void ARM7TDMI_SPIController::bindSPIDevice(SPIDevice* device) {
    assert(device->getType() < SPIDeviceType::Reserved);
    if (spiDevices[device->getType()] != nullptr) {
        LogError("Failed to bind device: " << device);
    }
    spiDevices[device->getType()] = device;
}
// ==================================================================================================
cycles ARM7TDMI_SPIController::getTransferCycleDelay() const {
    constexpr uint32_t ARM7_CLOCK_HZ = 33513982;
    constexpr uint32_t TRANSFER_BITS = 8;
    constexpr uint32_t SPI_CLOCKS[] = {
        4000000,  // 4 MHz
        2000000,  // 2 MHz
        1000000,  // 1 MHz
        512000    // 512 kHz
    };

    const uint32_t frequency = SPI_CLOCKS[baudrate];
    const uint32_t totalCycles = ARM7_CLOCK_HZ * TRANSFER_BITS;

    return (totalCycles + frequency - 1) / frequency;  // Ceil.
}
// ==================================================================================================
void ARM7TDMI_SPIController::cycle(cycles cyclesElapsed) {
    if (!spiBusEnable || !busy) return;  // No work to do.
    cyclesRemaining = underflowSafeSubtract(cyclesRemaining, cyclesElapsed);
    if (cyclesRemaining > 0) return;  // Still waiting.

    // Do the full duplex transfer,
    SPIDATA_out = spiDevices[selectedDevice]->transfer(SPIDATA_in);
    busy = false;

    // End the transaction if hold is low.
    if (!hold) {
        activeTransaction = false;
        spiDevices[selectedDevice]->endTransaction();
    }

    // Send an interrupt if requested.
    if (irqRequest) {
        cpu->interruptRequest(InterruptFlags::SPI);
    }
}
// ==================================================================================================
uint16_t ARM7TDMI_SPIController::readSPICNT() {
    uint16_t result;
    writeBits(result, (uint16_t)baudrate, 0, 1);
    writeBit(result, (uint16_t)dsiBaudrate, 2);
    writeBit(result, (uint16_t)busy, 7);
    writeBits(result, (uint16_t)selectedDevice, 8, 9);
    writeBit(result, (uint16_t)transferSize, 10);
    writeBit(result, (uint16_t)hold, 11);
    writeBit(result, (uint16_t)irqRequest, 14);
    writeBit(result, (uint16_t)spiBusEnable, 15);
    return result;
}
// ==================================================================================================
void ARM7TDMI_SPIController::writeSPICNT(uint16_t data) {
    baudrate = readBits(data, 0, 1);
    dsiBaudrate = readBit(data, 2);
    // busy is read only.
    selectedDevice = static_cast<SPIDeviceType::SPIDeviceType>(readBits(data, 8, 9));
    transferSize = readBit(data, 10);
    hold = readBit(data, 11);
    irqRequest = readBit(data, 14);
    spiBusEnable = readBit(data, 15);
}
// ==================================================================================================
uint16_t ARM7TDMI_SPIController::readSPIDATA() {
    return SPIDATA_out;
}
// ==================================================================================================
void ARM7TDMI_SPIController::writeSPIDATA(uint16_t data) {
    if (!spiBusEnable || busy) return;  // Drop writes if the bus is disabled or busy.
    // Check if the selected device exists.
    if (spiDevices[selectedDevice] == nullptr) {
        LogError("Unsupported SPI Device: " << SPIDeviceType::toString(selectedDevice));
        return;
    }
    // Initiate a transfer if one if this is the first byte.
    if (!activeTransaction) {
        activeTransaction = true;
        spiDevices[selectedDevice]->startTransaction();
    }
    // Capture the next data packet.
    SPIDATA_in = data;
    busy = true;
    cyclesRemaining = getTransferCycleDelay();
}
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
