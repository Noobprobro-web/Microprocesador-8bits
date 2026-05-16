#pragma once
#include <systemc.h>
#include "config.h"

// Opcodes de la ALU (4 bits = 16 operaciones)
#define ALU_ADD  0x0
#define ALU_SUB  0x1
#define ALU_AND  0x2
#define ALU_OR   0x3
#define ALU_XOR  0x4
#define ALU_NOT  0x5
#define ALU_SHL  0x6
#define ALU_SHR  0x7
#define ALU_NOP  0xF

SC_MODULE(ALU) {

    // ── Entradas ──────────────────────────────────────
    sc_in<sc_uint<WORD_SIZE>> A;      // Operando A
    sc_in<sc_uint<WORD_SIZE>> B;      // Operando B
    sc_in<sc_uint<4>>         alu_op; // Operacion

    // ── Salidas ───────────────────────────────────────
    sc_out<sc_uint<WORD_SIZE>> result; // Resultado
    sc_out<bool>               flag_Z; // Zero
    sc_out<bool>               flag_C; // Carry
    sc_out<bool>               flag_V; // Overflow (con signo)
    sc_out<bool>               flag_N; // Negative
    sc_out<bool>               flag_H; // Half-carry

    SC_CTOR(ALU) {
        SC_METHOD(compute);
        sensitive << A << B << alu_op;
    }

    void compute();
};