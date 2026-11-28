#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(WB_Stage) {

    // ── Entradas desde MEM/WB ─────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;

    sc_in<bool>               mem_wb_reg_wr;
    sc_in<bool>               mem_wb_mem_to_reg;
    sc_in<bool>               mem_wb_halt;
    sc_in<bool>               mem_wb_flags_wr;

    sc_in<sc_uint<WORD_SIZE>> mem_wb_alu_result;
    sc_in<sc_uint<WORD_SIZE>> mem_wb_mem_data;
    sc_in<sc_uint<3>>         mem_wb_rd;
    sc_in<bool>               mem_wb_valid;

    // Flags
    sc_in<bool>               mem_wb_flag_Z;
    sc_in<bool>               mem_wb_flag_C;
    sc_in<bool>               mem_wb_flag_V;
    sc_in<bool>               mem_wb_flag_N;
    sc_in<bool>               mem_wb_flag_H;

    // ── Salidas hacia Register File ───────────────────
    sc_out<sc_uint<WORD_SIZE>> rf_wr_data;  // Dato a escribir
    sc_out<sc_uint<3>>         rf_rd;       // Indice destino
    sc_out<bool>               rf_reg_wr;   // Habilitar escritura

    // ── Salidas hacia Flags Register ──────────────────
    sc_out<bool>               flags_wr;
    sc_out<bool>               out_flag_Z;
    sc_out<bool>               out_flag_C;
    sc_out<bool>               out_flag_V;
    sc_out<bool>               out_flag_N;
    sc_out<bool>               out_flag_H;

    // ── Forwarding hacia EX ───────────────────────────
    sc_out<sc_uint<WORD_SIZE>> fwd_data;
    sc_out<sc_uint<3>>         fwd_rd;
    sc_out<bool>               fwd_reg_wr;

    // ── Senal de HALT ─────────────────────────────────
    sc_out<bool>               halt;

    SC_CTOR(WB_Stage) {
        SC_METHOD(writeback);
        sensitive << mem_wb_reg_wr << mem_wb_mem_to_reg
            << mem_wb_alu_result << mem_wb_mem_data
            << mem_wb_rd << mem_wb_valid
            << mem_wb_halt << mem_wb_flags_wr
            << mem_wb_flag_Z << mem_wb_flag_C
            << mem_wb_flag_V << mem_wb_flag_N
            << mem_wb_flag_H
            << reset;
    }

    void writeback();
};