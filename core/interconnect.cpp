#include "interconnect.h"

#include <cstring>

#include "controller.h"
#include "cpu.h"
#include "gpu.h"

// Control print statements.
#define LOG_LEVEL 2
#include <common.h>

#include "logger.h"

namespace RedPandaDS {
namespace Core {

// ==================================================================================================
Interconnect::Interconnect() {
}
// ==================================================================================================
Interconnect::~Interconnect() {
    arm7 = nullptr;
    arm9 = nullptr;

    DELETE_DYNAMIC_ARRAY_POINTER(mainRAM);
    DELETE_DYNAMIC_ARRAY_POINTER(sharedWRAM);
    DELETE_DYNAMIC_ARRAY_POINTER(arm7WRAM);
}
// ==================================================================================================
bool Interconnect::init() {
    // Malloc Data.
    mainRAM = new uint8_t[MAIN_RAM_SIZE];
    if (mainRAM == nullptr) {
        return false;
    }
    arm7WRAM = new uint8_t[ARM7_WRAM_SIZE];
    if (arm7WRAM == nullptr) {
        return false;
    }
    sharedWRAM = new uint8_t[SHARED_WRAM_SIZE];
    if (sharedWRAM == nullptr) {
        return false;
    }
    return true;
}
// ==================================================================================================
void Interconnect::reset() {
    assert(mainRAM != nullptr && "Call Interconnect::init() first!");
    memset(mainRAM, 0, MAIN_RAM_SIZE);

    assert(arm7WRAM != nullptr && "Call Interconnect::init() first!");
    memset(arm7WRAM, 0, ARM7_WRAM_SIZE);

    assert(sharedWRAM != nullptr && "Call Interconnect::init() first!");
    memset(sharedWRAM, 0, SHARED_WRAM_SIZE);
}
// ==================================================================================================
void Interconnect::bindARM7(ARM* cpu) {
    arm7 = cpu;
    arm7->connectToInterconnect(this);
}
// ==================================================================================================
void Interconnect::bindARM9(ARM* cpu) {
    arm9 = cpu;
    arm9->connectToInterconnect(this);
}
// ==================================================================================================
void Interconnect::bindGPU(NDS_GPU* d_gpu) {
    gpu = d_gpu;
    gpu->connectToInterconnect(this);
}
// ==================================================================================================
void Interconnect::bindController(NDS_Controller* d_controller) {
    controller = d_controller;
}
// ==================================================================================================
void Interconnect::sendInterrupt(InterruptFlags::InterruptFlags flag, bool sendArm7,
                                 bool sendArm9) {
    if (arm7 != nullptr && sendArm7) arm7->interruptRequest(flag);
    if (arm9 != nullptr && sendArm9) arm9->interruptRequest(flag);
}
// ==================================================================================================
uint32_t Interconnect::read32ARM7(uint32_t addr, bool forceSafe) {
    // Word align mem accesses.
    addr &= ~0x3;
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            uint32_t val = *reinterpret_cast<uint32_t*>(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 32 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to read to bank" << bank1
                                                           << " of shared WRAM without ownership!");
                    return INVALID_MEM_32BIT;
                }
                uint32_t val = *reinterpret_cast<uint32_t*>(sharedWRAM + offset);
                LogDebug("Shared WRAM - 32 bit read at " << hexString(addr) << ": "
                                                         << hexString(val));
                return val;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                uint32_t val = *reinterpret_cast<uint32_t*>(arm7WRAM + (addr & ARM7_WRAM_MASK));
                LogDebug("ARM7 WRAM - 32 bit read at " << hexString(addr) << ": "
                                                       << hexString(val));
                return val;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            return read32IOARM7(addr);
        }
        case (ARM7MemoryRegionNum::GBAROM1):
        case (ARM7MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 32 bit read at " << hexString(addr) << ": "
                                                 << "0xFFFFFFFFF (No Cartrige)");
            return 0xFFFFFFFF;
        }
        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 32-bit read at " << hexString(addr));
            return INVALID_MEM_32BIT;
    }
    // Unreachable.
    return INVALID_MEM_32BIT;
}
// ==================================================================================================
uint16_t Interconnect::read16ARM7(uint32_t addr, bool forceSafe) {
    // Half word align mem accesses.
    addr &= ~0x1;
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            uint16_t val = *reinterpret_cast<uint16_t*>(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 16 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to read to bank" << bank1
                                                           << " of shared WRAM without ownership!");
                    return INVALID_MEM_16BIT;
                }
                uint16_t val = *reinterpret_cast<uint16_t*>(sharedWRAM + offset);
                LogDebug("Shared WRAM - 16 bit read at " << hexString(addr) << ": "
                                                         << hexString(val));
                return val;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                uint16_t val = *reinterpret_cast<uint16_t*>(arm7WRAM + (addr & ARM7_WRAM_MASK));
                LogDebug("ARM7 WRAM - 16 bit read at " << hexString(addr) << ": "
                                                       << hexString(val));
                return val;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            return read16IOARM7(addr);
        }
        case (ARM7MemoryRegionNum::GBAROM1):
        case (ARM7MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 32 bit read at " << hexString(addr) << ": "
                                                 << "0xFFFF (No Cartrige)");
            return 0xFFFF;
        }
        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 16-bit read at " << hexString(addr));
            return INVALID_MEM_16BIT;
    }
    // Unreachable.
    return INVALID_MEM_16BIT;
}
// ==================================================================================================
uint8_t Interconnect::read8ARM7(uint32_t addr, bool forceSafe) {
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            uint8_t val = *(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to read to bank" << bank1
                                                           << " of shared WRAM without ownership!");
                    return INVALID_MEM_8BIT;
                }

                uint8_t val = *(sharedWRAM + offset);
                LogDebug("Shared WRAM - 8 bit read at " << hexString(addr) << ": "
                                                        << hexString(val));
                return val;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                uint8_t val = *(arm7WRAM + (addr & ARM7_WRAM_MASK));
                LogDebug("ARM7 WRAM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
                return val;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            return read8IOARM7(addr);
        }
        case (ARM7MemoryRegionNum::GBAROM1):
        case (ARM7MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 32 bit read at " << hexString(addr) << ": "
                                                 << "0xFF (No Cartrige)");
            return 0xFF;
        }
        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 8-bit read at  " << hexString(addr));
            return INVALID_MEM_8BIT;
    }
    // Unreachable.
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void Interconnect::write32ARM7(uint32_t addr, uint32_t data, bool forceSafe) {
    // Byte align mem accesses.
    addr &= ~0x3;
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            *reinterpret_cast<uint32_t*>(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 32 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to write to bank"
                             << bank1 << " of shared WRAM without ownership!");
                    return;
                }
                *reinterpret_cast<uint32_t*>(sharedWRAM + offset) = data;
                LogDebug("Shared WRAM - 32 bit write at " << hexString(addr) << ": "
                                                          << hexString(data));
                break;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                *reinterpret_cast<uint32_t*>(arm7WRAM + (addr & ARM7_WRAM_MASK)) = data;
                LogDebug("ARM7 WRAM - 32 bit write at " << hexString(addr) << ": "
                                                        << hexString(data));
                break;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            write32IOARM7(addr, data);
            break;
        }

        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 32-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write16ARM7(uint32_t addr, uint16_t data, bool forceSafe) {
    // Byte align mem accesses.
    addr &= ~0x1;
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            *reinterpret_cast<uint16_t*>(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 16 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to write to bank"
                             << bank1 << " of shared WRAM without ownership!");
                    return;
                }
                *reinterpret_cast<uint16_t*>(sharedWRAM + offset) = data;
                LogDebug("Shared WRAM - 16 bit write at " << hexString(addr) << ": "
                                                          << hexString(data));
                break;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                *reinterpret_cast<uint16_t*>(arm7WRAM + (addr & ARM7_WRAM_MASK)) = data;
                LogDebug("ARM7 WRAM - 16 bit write at " << hexString(addr) << ": "
                                                        << hexString(data));
                break;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            write16IOARM7(addr, data);
            break;
        }

        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 16-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write8ARM7(uint32_t addr, uint8_t data, bool forceSafe) {
    // Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            *(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 8 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                uint8_t wramcnt = arm9 == nullptr ? 0b00 : ((ARM946ES*)arm9)->readWRAMCNT();
                uint32_t offset = (addr & SHARED_WRAM_MASK);
                bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
                if (!forceSafe && !readBit(wramcnt, bank1 ? 1 : 0)) {
                    LogError("ARM7 trying to write to bank"
                             << bank1 << " of shared WRAM without ownership!");
                    return;
                }
                *(sharedWRAM + offset) = data;
                LogDebug("Shared WRAM - 8 bit write at " << hexString(addr) << ": "
                                                         << hexString(data));
                break;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                *(arm7WRAM + (addr & ARM7_WRAM_MASK)) = data;
                LogDebug("ARM7 WRAM - 8 bit write at " << hexString(addr) << ": "
                                                       << hexString(data));
                break;
            }
            assert(0);
        }
        case (ARM7MemoryRegionNum::IO): {
            write8IOARM7(addr, data);
            break;
        }

        default:
            arm7->DEBUG_pauseExecution();
            LogError("Unsupported ARM7 8-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
uint32_t Interconnect::read32ARM9(uint32_t addr, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);
    // Word align mem accesses.
    addr &= ~0x3;

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && !arm9Interface->co_controlReg.itcmLoadEnable &&
        addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        uint32_t val = *reinterpret_cast<uint32_t*>(arm9Interface->itcm + offset);
        LogDebug("ITCM - 32 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && !arm9Interface->co_controlReg.dtcmLoadEnable &&
        addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        uint32_t val = *reinterpret_cast<uint32_t*>(arm9Interface->dtcm + offset);
        LogDebug("DTCM - 32 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            uint32_t val = *reinterpret_cast<uint32_t*>(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 32 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to read to bank" << bank1
                                                       << " of shared WRAM without ownership!");
                return INVALID_MEM_32BIT;
            }
            uint32_t val = *reinterpret_cast<uint32_t*>(sharedWRAM + offset);
            LogDebug("Shared WRAM - 32 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::IO): {
            return read32IOARM9(addr);
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::VRAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::OAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::GBAROM1):
        case (ARM9MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 32 bit read at " << hexString(addr) << ": "
                                                 << "0xFFFFFFFF (No Cartrige)");
            return 0xFFFFFFFF;
        }
        case (ARM9MemoryRegionNum::BIOS): {
            return arm9->bios->read32(addr & ARM9_BIOS_MASK);
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 32-bit read at " << hexString(addr));
            return INVALID_MEM_32BIT;
    }
    // Unreachable.
    return INVALID_MEM_32BIT;
}
// ==================================================================================================
uint16_t Interconnect::read16ARM9(uint32_t addr, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);
    // Half word align mem accesses.
    addr &= ~0x1;

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && !arm9Interface->co_controlReg.itcmLoadEnable &&
        addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        uint16_t val = *reinterpret_cast<uint16_t*>(arm9Interface->itcm + offset);
        LogDebug("ITCM - 16 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && !arm9Interface->co_controlReg.dtcmLoadEnable &&
        addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        uint16_t val = *reinterpret_cast<uint16_t*>(arm9Interface->dtcm + offset);
        LogDebug("DTCM - 16 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            uint16_t val = *reinterpret_cast<uint16_t*>(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 16 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to read to bank" << bank1
                                                       << " of shared WRAM without ownership!");
                return INVALID_MEM_16BIT;
            }
            uint16_t val = *reinterpret_cast<uint16_t*>(sharedWRAM + offset);
            LogDebug("Shared WRAM - 16 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::IO): {
            return read16IOARM9(addr);
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::VRAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::OAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::GBAROM1):
        case (ARM9MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 16 bit read at " << hexString(addr) << ": "
                                                 << "0xFFFF (No Cartrige)");
            return 0xFFFF;
        }
        case (ARM9MemoryRegionNum::BIOS): {
            return arm9->bios->read16(addr & ARM9_BIOS_MASK);
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 16-bit read at " << hexString(addr));
            return INVALID_MEM_16BIT;
    }
    // Unreachable.
    return INVALID_MEM_16BIT;
}
// ==================================================================================================
uint8_t Interconnect::read8ARM9(uint32_t addr, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && !arm9Interface->co_controlReg.itcmLoadEnable &&
        addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        uint8_t val = arm9Interface->itcm[offset];
        LogDebug("ITCM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && !arm9Interface->co_controlReg.dtcmLoadEnable &&
        addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        uint8_t val = arm9Interface->dtcm[offset];
        LogDebug("DTCM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
        return val;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            uint8_t val = *(mainRAM + (addr & MAIN_RAM_MASK));
            LogDebug("Main RAM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to read to bank" << bank1
                                                       << " of shared WRAM without ownership!");
                return INVALID_MEM_8BIT;
            }

            uint8_t val = *(sharedWRAM + offset);
            LogDebug("Shared WRAM - 8 bit read at " << hexString(addr) << ": " << hexString(val));
            return val;
        }
        case (ARM9MemoryRegionNum::IO): {
            return read8IOARM9(addr);
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::VRAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::OAM): {
            return 0;  // TODO.
        }
        case (ARM9MemoryRegionNum::GBAROM1):
        case (ARM9MemoryRegionNum::GBAROM2): {
            LogDebug("GBA ROM - 8 bit read at " << hexString(addr) << ": " << "0xFF (No Cartrige)");
            return 0xFF;
        }
        case (ARM9MemoryRegionNum::BIOS): {
            return arm9->bios->read8(addr & ARM9_BIOS_MASK);
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 8-bit read at " << hexString(addr));
            return INVALID_MEM_8BIT;
    }
    // Unreachable.
    return INVALID_MEM_8BIT;
}
// ==================================================================================================
void Interconnect::write32ARM9(uint32_t addr, uint32_t data, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);
    // Byte align mem accesses.
    addr &= ~0x3;

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        *reinterpret_cast<uint32_t*>(arm9Interface->itcm + offset) = data;
        LogDebug("ITCM - 32 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        *reinterpret_cast<uint32_t*>(arm9Interface->dtcm + offset) = data;
        LogDebug("DTCM - 32 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            *reinterpret_cast<uint32_t*>(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 32 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to write to bank" << bank1
                                                        << " of shared WRAM without ownership!");
                return;
            }
            *reinterpret_cast<uint32_t*>(sharedWRAM + offset) = data;
            LogDebug("Shared WRAM - 32 bit write at " << hexString(addr) << ": "
                                                      << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::IO): {
            write32IOARM9(addr, data);
            break;
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::VRAM): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::OAM): {
            // TODO.
            break;
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 32-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write16ARM9(uint32_t addr, uint16_t data, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);
    // Byte align mem accesses.
    addr &= ~0x1;

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        *reinterpret_cast<uint16_t*>(arm9Interface->itcm + offset) = data;
        LogDebug("ITCM - 16 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        *reinterpret_cast<uint16_t*>(arm9Interface->dtcm + offset) = data;
        LogDebug("DTCM - 16 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            *reinterpret_cast<uint16_t*>(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 16 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to write to bank" << bank1
                                                        << " of shared WRAM without ownership!");
                return;
            }
            *reinterpret_cast<uint16_t*>(sharedWRAM + offset) = data;
            LogDebug("Shared WRAM - 16 bit write at " << hexString(addr) << ": "
                                                      << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::IO): {
            write16IOARM9(addr, data);
            break;
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::VRAM): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::OAM): {
            // TODO.
            break;
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 16-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
void Interconnect::write8ARM9(uint32_t addr, uint8_t data, bool forceSafe) {
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && !arm9Interface->co_controlReg.itcmLoadEnable &&
        addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->itcmBase) & (ITCM_SIZE - 1);
        arm9Interface->itcm[offset] = data;
        LogDebug("ITCM - 8 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && !arm9Interface->co_controlReg.dtcmLoadEnable &&
        addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        uint32_t offset = (addr - arm9Interface->dtcmBase) & (DTCM_SIZE - 1);
        arm9Interface->dtcm[offset] = data;
        LogDebug("DTCM - 8 bit write at " << hexString(addr) << ": " << hexString(data));
        return;
    }

    // Standard Memory map.
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            *(mainRAM + (addr & MAIN_RAM_MASK)) = data;
            LogDebug("Main RAM - 8 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            uint8_t wramcnt = arm9 == nullptr ? 0b11 : ((ARM946ES*)arm9)->readWRAMCNT();
            uint32_t offset = (addr & SHARED_WRAM_MASK);
            bool bank1 = offset >= (SHARED_WRAM_SIZE >> 1);
            if (!forceSafe && readBit(wramcnt, bank1 ? 1 : 0)) {
                LogError("ARM9 trying to write to bank" << bank1
                                                        << " of shared WRAM without ownership!");
                return;
            }
            *(sharedWRAM + offset) = data;
            LogDebug("Shared WRAM - 8 bit write at " << hexString(addr) << ": " << hexString(data));
            break;
        }
        case (ARM9MemoryRegionNum::IO): {
            write8IOARM9(addr, data);
            break;
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::VRAM): {
            // TODO.
            break;
        }
        case (ARM9MemoryRegionNum::OAM): {
            // TODO.
            break;
        }
        default:
            arm9->DEBUG_pauseExecution();
            LogError("Unsupported ARM9 8-bit write at " << hexString(addr));
            break;
    }
}
// ==================================================================================================
bool Interconnect::isAddressValidARM7(uint32_t addr) {
    uint8_t memRegion = addr >> 24;
    switch (memRegion) {
        case (ARM7MemoryRegionNum::MAIN_RAM): {
            return true;
        }
        case (ARM7MemoryRegionNum::WRAM): {
            if (addr >= SHARED_WRAM_START && addr < ARM7_WRAM_START) {
                return true;
            }
            if (addr >= ARM7_WRAM_START && addr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
                return true;
            }
            return false;
        }
        case (ARM7MemoryRegionNum::IO): {
            return isIOAddressValidARM7(addr);
        }
        case (ARM7MemoryRegionNum::GBAROM1): {
            return true;
        }
        case (ARM7MemoryRegionNum::GBAROM2): {
            return true;
        }
        default:
            return false;
    }
    return false;
}
// ==================================================================================================
bool Interconnect::isAddressValidARM9(uint32_t addr) {
    uint8_t memRegion = addr >> 24;
    ARM946ES* arm9Interface = static_cast<ARM946ES*>(arm9);

    // Instruction TCM.
    if (arm9Interface->co_controlReg.itcmEnable && !arm9Interface->co_controlReg.itcmLoadEnable &&
        addr >= arm9Interface->itcmBase &&
        addr < (arm9Interface->itcmBase + arm9Interface->itcmVirtSize)) {
        return true;
    }
    // Data TCM.
    if (arm9Interface->co_controlReg.dtcmEnable && !arm9Interface->co_controlReg.dtcmLoadEnable &&
        addr >= arm9Interface->dtcmBase &&
        addr < (arm9Interface->dtcmBase + arm9Interface->dtcmVirtSize)) {
        return true;
    }

    switch (memRegion) {
        case (ARM9MemoryRegionNum::MAIN_RAM): {
            return true;
        }
        case (ARM9MemoryRegionNum::WRAM): {
            return true;
        }
        case (ARM9MemoryRegionNum::IO): {
            return isIOAddressValidARM9(addr);
        }
        case (ARM9MemoryRegionNum::PALETTES): {
            return true;
        }
        case (ARM9MemoryRegionNum::VRAM): {
            return true;
        }
        case (ARM9MemoryRegionNum::OAM): {
            return true;
        }
        case (ARM9MemoryRegionNum::GBAROM1): {
            return true;
        }
        case (ARM9MemoryRegionNum::GBAROM2): {
            return true;
        }
        case (ARM9MemoryRegionNum::BIOS): {
            return true;
        }
        default:
            return false;
    }
    return false;
}
// ==================================================================================================
void Interconnect::loadProgramFromROM(uint32_t destAddr, uint32_t size, uint32_t srcAddr,
                                      NDS_Cartridge* cart) {
    uint8_t* dest = nullptr;

    if (destAddr >= MAIN_RAM_START && destAddr < MAIN_RAM_START + MAIN_RAM_SIZE) {
        dest = mainRAM + (destAddr & MAIN_RAM_MASK);
    } else if (destAddr >= SHARED_WRAM_START && destAddr < ARM7_WRAM_START) {
        dest = sharedWRAM + (destAddr & SHARED_WRAM_MASK);
    } else if (destAddr >= ARM7_WRAM_START && destAddr < ARM7_WRAM_START + ARM7_WRAM_SIZE) {
        // Should be an error on ARM9.
        dest = arm7WRAM + (destAddr & ARM7_WRAM_MASK);
    } else {
        LogError("Trying to copy program into unsupported memory region! Target address: "
                 << PrintHex(destAddr));
        return;
    }

    LogDebug("Reading " << size << "byte(s) from ROM address " << PrintHex(srcAddr)
                        << " into RAM address " << PrintHex(destAddr));
    cart->readFromROM(srcAddr, size, dest);
}
// ==================================================================================================

}  // namespace Core
}  // namespace RedPandaDS
