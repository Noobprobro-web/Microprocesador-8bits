#include "register_file.h"

void RegisterFile::read_regs() {
    regs[0] = 0;

    sc_uint<3> i1 = rs1.read();
    sc_uint<3> i2 = rs2.read();

    sc_uint<WORD_SIZE> out1, out2;

    if (i1 == 0) {
        out1 = 0;
    }
    else if (reg_wr.read() && rd.read() == i1) {
        out1 = wr_data.read();
    }
    else {
        out1 = regs[i1];
    }

    if (i2 == 0) {
        out2 = 0;
    }
    else if (reg_wr.read() && rd.read() == i2) {
        out2 = wr_data.read();
    }
    else {
        out2 = regs[i2];
    }

    rd_data1.write(out1);
    rd_data2.write(out2);
}

void RegisterFile::write_reg() {

    if (reset.read()) {
        // Reset: limpiar todos los registros
        for (int i = 0; i < REG_COUNT; i++)
            regs[i] = 0;
        return;
    }

    if (clk.read() && reg_wr.read()) {
        sc_uint<3> idx = rd.read();
        if (idx != 0) {
            regs[idx] = wr_data.read();
        }
    }
}