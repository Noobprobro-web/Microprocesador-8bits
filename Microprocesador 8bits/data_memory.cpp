#include "data_memory.h"

void DataMemory::write_mem() {

    if (reset.read()) {
        // No borrar la memoria en reset para no perder los datos precargados (ROM/RAM)
        return;
    }

    // Escritura sincrona en flanco de subida
    if (clk.read() && mem_wr.read()) {
        sc_uint<ADDR_SIZE> a = addr.read();
        mem[a] = wr_data.read();
    }
}

void DataMemory::read_mem() {

    if (!mem_rd.read()) {
        rd_data.write(0x00);
        return;
    }

    sc_uint<ADDR_SIZE> a = addr.read();
    rd_data.write(mem[a]);
}