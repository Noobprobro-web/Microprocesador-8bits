#pragma once
#include <systemc.h>
#include "isa.h"

#include <vector>

// Estructura que representa un programa cargable
struct Program {
    const char* name;
    std::vector<sc_uint<WORD_SIZE>> instructions; // I-Cache (dinámico)
    std::vector<sc_uint<WORD_SIZE>> data;         // D-Memory (dinámico)
    int           instr_size;
    int           data_size;

    // Constructor para inicializar los vectores con tamaño MEM_DEPTH en el Heap
    Program() : name(""), instructions(MEM_DEPTH, 0), data(MEM_DEPTH, 0), instr_size(0), data_size(0) {}
};