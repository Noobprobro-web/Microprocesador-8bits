#include "flags_register.h"

void FlagsRegister::update() {

    if (reset.read()) {
        reg_Z = false;
        reg_C = false;
        reg_V = false;
        reg_N = false;
        reg_H = false;
        return;
    }

    // Solo captura flags cuando la ALU termino su operacion
    if (clk.read() && flags_wr.read()) {
        reg_Z = in_Z.read();
        reg_C = in_C.read();
        reg_V = in_V.read();
        reg_N = in_N.read();
        reg_H = in_H.read();
    }
}

void FlagsRegister::drive_output() {

    if (reset.read()) {
        out_Z.write(false);
        out_C.write(false);
        out_V.write(false);
        out_N.write(false);
        out_H.write(false);
        return;
    }

    out_Z.write(reg_Z);
    out_C.write(reg_C);
    out_V.write(reg_V);
    out_N.write(reg_N);
    out_H.write(reg_H);
}