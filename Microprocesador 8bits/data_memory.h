#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(DataMemory) {

    // ── Entradas ──────────────────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;
    sc_in<sc_uint<ADDR_SIZE>> addr;      // Direccion
    sc_in<sc_uint<WORD_SIZE>> wr_data;   // Dato a escribir
    sc_in<bool>               mem_wr;    // Write Enable
    sc_in<bool>               mem_rd;    // Read Enable

    // ── Salidas ───────────────────────────────────────
    sc_out<sc_uint<WORD_SIZE>> rd_data;  // Dato leido

    // ── Memoria interna (RAM dentro del chip) ─────────
    sc_uint<WORD_SIZE> mem[MEM_DEPTH];

    // ── Metodo para precargar datos iniciales ─────────
    void load_data(sc_uint<WORD_SIZE>*data, int size) {
        for (int i = 0; i < size && i < MEM_DEPTH; i++) {
            mem[i] = data[i];
        }
    }

    SC_CTOR(DataMemory) {
        // Inicializar RAM en 0
        for (int i = 0; i < MEM_DEPTH; i++) mem[i] = 0x00;

        // Escritura sincrona
        SC_METHOD(write_mem);
        sensitive << clk.pos() << reset;

        // Lectura asincrona combinacional
        SC_METHOD(read_mem);
        sensitive << addr << mem_rd;
    }

    void write_mem();
    void read_mem();
};