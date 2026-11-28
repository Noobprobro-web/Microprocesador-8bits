#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(MEM_Stage) {

    // ── Entradas desde EX/MEM ─────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;

    // Control
    sc_in<bool>               ex_mem_reg_wr;
    sc_in<bool>               ex_mem_mem_wr;
    sc_in<bool>               ex_mem_mem_rd;
    sc_in<bool>               ex_mem_mem_to_reg;
    sc_in<bool>               ex_mem_halt;
    sc_in<bool>               ex_mem_out_en;
    sc_in<bool>               ex_mem_flags_wr;

    // Datos
    sc_in<sc_uint<WORD_SIZE>> ex_mem_alu_result; // Addr memoria o resultado
    sc_in<sc_uint<WORD_SIZE>> ex_mem_data2;      // Dato para STA
    sc_in<sc_uint<3>>         ex_mem_rd;
    sc_in<bool>               ex_mem_valid;

    // Flags calculados en EX
    sc_in<bool>               ex_mem_flag_Z;
    sc_in<bool>               ex_mem_flag_C;
    sc_in<bool>               ex_mem_flag_V;
    sc_in<bool>               ex_mem_flag_N;
    sc_in<bool>               ex_mem_flag_H;
    sc_in<sc_uint<ADDR_SIZE>> ex_mem_pc;

    // ── Interfaz con Data Memory ──────────────────────
    sc_out<sc_uint<ADDR_SIZE>> dm_addr;
    sc_out<sc_uint<WORD_SIZE>> dm_wr_data;
    sc_out<bool>               dm_mem_wr;
    sc_out<bool>               dm_mem_rd;
    sc_in<sc_uint<WORD_SIZE>>  dm_rd_data;

    // ── Salidas al registro MEM/WB ────────────────────
    sc_out<bool>               mem_wb_reg_wr;
    sc_out<bool>               mem_wb_mem_to_reg;
    sc_out<bool>               mem_wb_halt;
    sc_out<bool>               mem_wb_flags_wr;

    sc_out<sc_uint<WORD_SIZE>> mem_wb_alu_result;
    sc_out<sc_uint<WORD_SIZE>> mem_wb_mem_data;
    sc_out<sc_uint<3>>         mem_wb_rd;
    sc_out<bool>               mem_wb_valid;

    // Flags hacia FlagsRegister
    sc_out<bool>               mem_wb_flag_Z;
    sc_out<bool>               mem_wb_flag_C;
    sc_out<bool>               mem_wb_flag_V;
    sc_out<bool>               mem_wb_flag_N;
    sc_out<bool>               mem_wb_flag_H;
    sc_out<sc_uint<ADDR_SIZE>> mem_wb_pc;

    // ── Forwarding hacia EX ───────────────────────────
    sc_out<sc_uint<WORD_SIZE>> fwd_data;
    sc_out<sc_uint<3>>         fwd_rd;
    sc_out<bool>               fwd_reg_wr;

    SC_CTOR(MEM_Stage) {
        // Combinacional: conecta senales a Data Memory
        SC_METHOD(access);
        sensitive << ex_mem_alu_result << ex_mem_data2
            << ex_mem_mem_wr << ex_mem_mem_rd
            << ex_mem_reg_wr << ex_mem_rd
            << ex_mem_valid << dm_rd_data;

        // Sincrono: captura resultado en registro MEM/WB
        SC_METHOD(latch);
        sensitive << clk.pos() << reset;
    }

    void access();
    void latch();

private:
    // Registros MEM/WB
    bool               reg_reg_wr, reg_mem_to_reg;
    bool               reg_halt, reg_flags_wr;
    sc_uint<WORD_SIZE> reg_alu_result, reg_mem_data;
    sc_uint<3>         reg_rd;
    bool               reg_valid;
    bool               reg_flag_Z, reg_flag_C;
    bool               reg_flag_V, reg_flag_N;
    bool               reg_flag_H;
    sc_uint<ADDR_SIZE> reg_pc;
};