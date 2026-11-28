#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(InstructionCache) {

    // ── Entradas ──────────────────────────────────────
    sc_in<sc_uint<ADDR_SIZE>> addr;     // Direccion de lectura (desde PC)

    // ── Salidas ───────────────────────────────────────
    sc_out<sc_uint<WORD_SIZE>> instr;   // Instruccion de 8 bits

    // ── Memoria interna (ROM, precargada con programa) ─
    sc_uint<WORD_SIZE> mem[MEM_DEPTH];

    // ── Metodo para precargar programa ────────────────
    void load_program(sc_uint<WORD_SIZE>*program, int size) {
        for (int i = 0; i < MEM_DEPTH; i++) mem[i] = 0x00; // NOP
        for (int i = 0; i < size && i < MEM_DEPTH; i++) {
            mem[i] = program[i];
        }
    }

    SC_CTOR(InstructionCache) {
        // Inicializar con NOP
        for (int i = 0; i < MEM_DEPTH; i++) mem[i] = 0x00;

        // Lectura combinacional asincrona
        SC_METHOD(read_instr);
        sensitive << addr;
    }

    void read_instr();
};