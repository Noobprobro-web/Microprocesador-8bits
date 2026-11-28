#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(RegisterFile) {

    // ── Entradas ──────────────────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;

    // Puerto de lectura 1
    sc_in<sc_uint<3>>         rs1;      // Indice registro fuente 1
    // Puerto de lectura 2
    sc_in<sc_uint<3>>         rs2;      // Indice registro fuente 2

    // Puerto de escritura
    sc_in<sc_uint<3>>         rd;       // Indice registro destino
    sc_in<sc_uint<WORD_SIZE>> wr_data;  // Dato a escribir
    sc_in<bool>               reg_wr;   // Habilitacion escritura

    // ── Salidas ───────────────────────────────────────
    sc_out<sc_uint<WORD_SIZE>> rd_data1; // Dato leido puerto 1
    sc_out<sc_uint<WORD_SIZE>> rd_data2; // Dato leido puerto 2

    // ── Registros internos (dentro del chip) ──────────
    sc_uint<WORD_SIZE> regs[REG_COUNT];

    SC_CTOR(RegisterFile) {
        // Lectura combinacional
        SC_METHOD(read_regs);
        sensitive << rs1 << rs2 << reg_wr << rd << wr_data;

        // Escritura sincrona con reset asincrono
        SC_METHOD(write_reg);
        sensitive << clk.pos() << reset;
    }

    void read_regs();
    void write_reg();
};