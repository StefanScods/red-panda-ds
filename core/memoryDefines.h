
#ifndef MEMORYDEFINES_H
#define MEMORYDEFINES_H

namespace RedPandaDS {
namespace Core {

#define ARM_WORD_SIZE 4
#define ARM_MODE_INST_SIZE ARM_WORD_SIZE
#define THUMB_MODE_INST_SIZE 2

#define MAIN_RAM_START 0x02000000
#define MAIN_RAM_SIZE 0x00400000  // 4 MB
#define MAIN_RAM_MASK 0x003FFFFF

#define ARM7_WRAM_START 0x03800000
#define ARM7_WRAM_SIZE 0x00010000  // 64 KB
#define ARM7_WRAM_MASK 0x0000FFFF

#define SHARED_WRAM_START 0x03000000
#define SHARED_WRAM_SIZE 0x00008000  // 32 KB
#define SHARED_WRAM_MASK 0x00007FFF

#define ARM9_BIOS_MASK 0xFFFF8000

#define ITCM_SIZE 0x8000
#define DTCM_SIZE 0x4000

namespace ARM7MemoryRegionNum {
enum ARM7MemoryRegionNum {
    BIOS = 0x00,
    MAIN_RAM = 0x02,
    WRAM = 0x03,
    IO = 0x04,
    VRAM = 0x06,
    GBAROM1 = 0x08,
    GBAROM2 = 0x09,
    GBARAM = 0x0A
};
}

namespace ARM9MemoryRegionNum {
enum ARM9MemoryRegionNum {
    TCM = 0x00,
    MAIN_RAM = 0x02,
    WRAM = 0x03,
    IO = 0x04,
    PALETTES = 0x05,
    VRAM = 0x06,
    OAM = 0x07,
    GBAROM1 = 0x08,
    GBAROM2 = 0x09,
    GBARAM = 0x0A,
    BIOS = 0xFF
};
}

// ==================================================================================================
// IO register access macros for switch cases.
// IOMAP_CASE               - case that only returns 'expr' (reads or writes)
// IOMAP_CASE_WRITE_PAIR       - one address that needs two write calls
// IOMAP_CASE_READ16_32BIT     - halfwords at addr/addr+2 of 'expr'
// IOMAP_CASE_READ8_32BIT      - bytes at addr..addr+3 of 'expr'
// IOMAP_CASE_READ8_16BIT      - bytes at addr..addr+1 of 'expr'
// IOMAP_CASE_WRITE16_RMW      - halfwords at addr/addr+2 of a 32-bit register
// IOMAP_CASE_WRITE8_RMW_16BIT - bytes of a 16-bit register
// IOMAP_CASE_WRITE8_RMW       - bytes of a 32-bit register
// For writes, 'read' gives the old value and 'write' stores 'val'.
// Use 0u as 'read' for write-1-to-clear registers such as IF.
// ==================================================================================================
#define IOMAP_CASE(addr, expr) \
    case addr: {               \
        return (expr);         \
    }

#define IOMAP_CASE_WRITE_PAIR(addr, first, second) \
    case addr: {                                   \
        first;                                     \
        second;                                    \
        break;                                     \
    }

#define IOMAP_CASE_READ16_32BIT(addr, expr) \
    case addr: {                            \
        return readBits((expr), 0, 15);     \
    }                                       \
    case (addr) + 2: {                      \
        return readBits((expr), 16, 31);    \
    }

#define IOMAP_CASE_READ8_32BIT(addr, expr) \
    case addr: {                           \
        return readBits((expr), 0, 7);     \
    }                                      \
    case (addr) + 1: {                     \
        return readBits((expr), 8, 15);    \
    }                                      \
    case (addr) + 2: {                     \
        return readBits((expr), 16, 23);   \
    }                                      \
    case (addr) + 3: {                     \
        return readBits((expr), 24, 31);   \
    }

#define IOMAP_CASE_READ8_16BIT(addr, expr) \
    case addr: {                           \
        return readBits((expr), 0, 7);     \
    }                                      \
    case (addr) + 1: {                     \
        return readBits((expr), 8, 15);    \
    }

#define IOMAP_CASE_WRITE16_RMW(addr, read, write)                 \
    case addr: {                                                  \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 0, 15);  \
        write;                                                    \
        break;                                                    \
    }                                                             \
    case (addr) + 2: {                                            \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 16, 31); \
        write;                                                    \
        break;                                                    \
    }

#define IOMAP_CASE_WRITE8_RMW_16BIT(addr, read, write)           \
    case addr: {                                                 \
        auto val = (read);                                       \
        writeBits(val, static_cast<decltype(val)>(data), 0, 7);  \
        write;                                                   \
        break;                                                   \
    }                                                            \
    case (addr) + 1: {                                           \
        auto val = (read);                                       \
        writeBits(val, static_cast<decltype(val)>(data), 8, 15); \
        write;                                                   \
        break;                                                   \
    }

#define IOMAP_CASE_WRITE8_RMW(addr, read, write)                  \
    case addr: {                                                  \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 0, 7);   \
        write;                                                    \
        break;                                                    \
    }                                                             \
    case (addr) + 1: {                                            \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 8, 15);  \
        write;                                                    \
        break;                                                    \
    }                                                             \
    case (addr) + 2: {                                            \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 16, 23); \
        write;                                                    \
        break;                                                    \
    }                                                             \
    case (addr) + 3: {                                            \
        auto val = (read);                                        \
        writeBits(val, static_cast<decltype(val)>(data), 24, 31); \
        write;                                                    \
        break;                                                    \
    }
}  // namespace Core
}  // namespace RedPandaDS
#endif
