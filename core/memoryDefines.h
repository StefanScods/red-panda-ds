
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

}  // namespace Core
}  // namespace RedPandaDS

#endif
