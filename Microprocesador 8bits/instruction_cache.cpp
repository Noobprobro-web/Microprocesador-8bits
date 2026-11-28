#include "instruction_cache.h"

void InstructionCache::read_instr() {
    sc_uint<ADDR_SIZE> a = addr.read();
    instr.write(mem[a]);
}