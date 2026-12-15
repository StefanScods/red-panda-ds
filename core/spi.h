#ifndef SPI_H
#define SPI_H

#include "types.h"

namespace RedPandaDS {
namespace Core {

class ARM;

// ==================================================================================================
namespace SPIDeviceType {
enum SPIDeviceType : uint32_t { PowerMan = 0, Firmware, Touchscreen, Reserved };
inline const char* toString(SPIDeviceType device) {
    switch (device) {
        case PowerMan:
            return "Power Management";
        case Firmware:
            return "Firmware";
        case Touchscreen:
            return "Touchscreen";
        default:
            return "Unknown";
    }
}
}  // namespace SPIDeviceType

// ==================================================================================================
class SPIDevice {
private:
    const SPIDeviceType::SPIDeviceType type;

public:
    SPIDevice(const SPIDeviceType::SPIDeviceType d_type) : type(d_type) {};
    virtual ~SPIDevice() {}

    /**
     * @brief Starts a transaction with the device.
     */
    virtual void startTransaction() = 0;

    /**
     * @brief Full duplex transfer between the device.
     *
     * @param value The value to transfer.
     *
     * @return `uint8_t`
     */
    virtual uint8_t transfer(uint8_t value) = 0;

    /**
     * @brief Ends a transaction with the device.
     */
    virtual void endTransaction() = 0;

    /**
     * @brief Gets the type of the device.
     *
     * @return `SPIDeviceType::SPIDeviceType`
     */
    const SPIDeviceType::SPIDeviceType getType() { return type; }
};
// ==================================================================================================
class ARM7TDMI_SPIController {
private:
    // SPICNT.
    uint8_t baudrate;
    uint8_t dsiBaudrate;
    bool busy;
    SPIDeviceType::SPIDeviceType selectedDevice;
    bool transferSize;
    bool hold;
    bool irqRequest;
    bool spiBusEnable;

    uint16_t SPIDATA_in;
    uint16_t SPIDATA_out;

    // Other.
    SPIDevice* spiDevices[3] = {nullptr, nullptr, nullptr};
    ARM* cpu;
    cycles cyclesRemaining;
    bool activeTransaction;

public:
    ARM7TDMI_SPIController(ARM* d_cpu) : cpu(d_cpu) {}

    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    /**
     * @brief Binds an SPI device to its device slot.
     *
     * @param device The SPI device to bind.
     */
    void bindSPIDevice(SPIDevice* device);

    /**
     * @brief Gets the cycle cost of a single byte SPI transfer.
     *
     * @return `cycles`
     */
    cycles getTransferCycleDelay() const;

    /**
     * @brief Progresses SPI transfers by the specified number of cycles.
     *
     * @param cyclesElapsed Number of cycles to advance SPI transfers by.
     */
    void cycle(cycles cyclesElapsed);

    /**
     * @brief Read from the SPICNT.
     *
     * @return `uint16_t`
     */
    uint16_t readSPICNT();
    /**
     * @brief Write to the SPICNT.
     *
     * @param data The data to write.
     */
    void writeSPICNT(uint16_t data);
    /**
     * @brief Read from the SPIDATA.
     *
     * @return `uint16_t`
     */
    uint16_t readSPIDATA();
    /**
     * @brief Write to the SPIDATA.
     *
     * @param data The data to write.
     */
    void writeSPIDATA(uint16_t data);
};
// ==================================================================================================
}  // namespace Core
}  // namespace RedPandaDS
#endif
