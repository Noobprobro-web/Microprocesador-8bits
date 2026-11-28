#include "program_counter.h"

void ProgramCounter::update() {

    if (reset.read()) {
        // Reset asincrono: prioridad maxima
        pc_reg = 0;
    }
    else if (clk.read()) {
        if (pc_load.read()) {
            pc_reg = pc_in.read();
        }
        else if (pc_en.read()) {
            pc_reg = pc_reg + 1;
        }
    }

    // Un solo lugar escribe las salidas — resuelve E115
    pc_out.write(pc_reg);
    pc_next.write(pc_reg + 1);
}