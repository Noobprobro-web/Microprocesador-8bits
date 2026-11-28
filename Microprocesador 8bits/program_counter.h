#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(ProgramCounter) {

    sc_in<bool>               clk;
    sc_in<bool>               reset;
    sc_in<bool>               pc_en;
    sc_in<bool>               pc_load;
    sc_in<sc_uint<ADDR_SIZE>> pc_in;

    sc_out<sc_uint<ADDR_SIZE>> pc_out;
    sc_out<sc_uint<ADDR_SIZE>> pc_next;

    sc_uint<ADDR_SIZE> pc_reg;

    SC_CTOR(ProgramCounter) {
        pc_reg = 0;
        // UN solo metodo maneja todo — resuelve E115
        SC_METHOD(update);
        sensitive << clk.pos() << reset;
    }

    void update();
};