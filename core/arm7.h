#ifndef ARM7_H
#define ARM7_H

#include "arm.h"
#include "rtc.h"
#include "sound.h"
#include "spi.h"
#include "wifi.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
// ARM7TDMI Peripherals
// ==================================================================================================
class ARM7TDMI_RCNT {
private:
    uint8_t mode;
    bool siIRQEnable;
    bool soDirection;
    bool siDirection;
    bool sdDirection;
    bool scDirection;
    bool soData;
    bool siData;
    bool sdData;
    bool scData;

public:
    /**
     * @brief Set all vars back to their initial value.
     */
    void reset();

    // Accessors.
    uint16_t read() const;
    void write(uint16_t data);

    friend class ARM7TDMI;
};
// ==================================================================================================
// ARM7TDMI
// ==================================================================================================
/**
 * @brief CPU model for the ARM7TDMI. The ARM7TDMI is mainly responsible for handling NDS I/O and
 * is the primary processor of the GBA. CPU targets the ARMv4 instruction set.
 */
class ARM7TDMI : public ARM {
private:
    ARM7TDMI_SPIController spi{this};
    ARM7TDMI_SoundSubsystem sound;
    ARM7TDMI_WiFiSubsystem wifi;
    ARM7TDMI_RCNT RCNT;
    ARM7TDMI_RealTimeClock rtc;

public:
    ARM7TDMI(BIOS* d_bios);
    ~ARM7TDMI();

    friend class Interconnect;

    /**
     * @brief Binds an SPI device to this CPU's SPI controller.
     *
     * @param device The SPI device to "connect" to.
     */
    void connectSPIDevice(SPIDevice* device) { spi.bindSPIDevice(device); }

    // Additional reg accessors.
    uint16_t readSPICNT() { return spi.readSPICNT(); }
    void writeSPICNT(uint16_t data) { spi.writeSPICNT(data); }
    uint16_t readSPIDATA() { return spi.readSPIDATA(); }
    void writeSPIDATA(uint16_t data) { spi.writeSPIDATA(data); }
    uint16_t readRCNT() { return RCNT.read(); }
    void writeRCNT(uint16_t data) { RCNT.write(data); }
    uint16_t readRTC() { return rtc.read(); }
    void writeRTC(uint16_t data) { rtc.write(data); }
    uint32_t readPOWCNT2();
    void writePOWCNT2(uint32_t data);

    // Function overrides.
    void reset() override;
    cycles cycle() override;
    void cyclePeripherals(cycles cyclesElapsed) override;
    std::string getCPUName() override { return "ARM7TDMI"; }
    busPayload readBus(uint32_t address, uint32_t size = 32, bool codeRead = false) override;
    busPayload writeBus(uint32_t address, uint32_t data, uint32_t size = 32) override;
    void doDMAStep(uint32_t source, uint32_t dest, bool fullWord) override;
};

}  // namespace Core
}  // namespace RedPandaDS

#endif
