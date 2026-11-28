#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(FlagsRegister) {

    // ── Entradas ──────────────────────────────────────
    sc_in<bool> clk;
    sc_in<bool> reset;
    sc_in<bool> flags_wr;   // Habilita captura de flags (solo en EX)

    // Flags que vienen de la ALU
    sc_in<bool> in_Z;       // Zero
    sc_in<bool> in_C;       // Carry
    sc_in<bool> in_V;       // Overflow
    sc_in<bool> in_N;       // Negative
    sc_in<bool> in_H;       // Half-carry

    // ── Salidas (para Unidad de Control) ──────────────
    sc_out<bool> out_Z;
    sc_out<bool> out_C;
    sc_out<bool> out_V;
    sc_out<bool> out_N;
    sc_out<bool> out_H;

    // ── Estado interno ────────────────────────────────
    bool reg_Z, reg_C, reg_V, reg_N, reg_H;

    SC_CTOR(FlagsRegister) {
        reg_Z = false;
        reg_C = false;
        reg_V = false;
        reg_N = false;
        reg_H = false;

        // Escritura sincrona
        SC_METHOD(update);
        sensitive << clk.pos() << reset;

        // Lectura combinacional
        SC_METHOD(drive_output);
        sensitive << reset << flags_wr
            << in_Z << in_C << in_V << in_N << in_H;
    }

    void update();
    void drive_output();
};