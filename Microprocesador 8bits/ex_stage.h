#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(EX_Stage) {

    // ── Entradas desde ID/EX ──────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;
    // ── NUEVO: Branch type ────────────────────────────
    sc_in<sc_uint<2>>         id_ex_branch_type; // 0=JZ 1=JC 2=JV

    // ── NUEVO: Flags forwarding desde MEM stage ───────
    sc_in<bool>               mem_flags_wr;      // MEM inst. seteo flags?
    sc_in<bool>               mem_flag_Z_fwd;    // Z del stage MEM
    sc_in<bool>               mem_flag_C_fwd;    // C del stage MEM
    sc_in<bool>               mem_flag_V_fwd;    // V del stage MEM

    // ── NUEVO: Flags forwarding desde WB stage ───────
    sc_in<bool>               wb_flags_wr;       // WB inst. seteo flags?
    sc_in<bool>               wb_flag_Z_fwd;     // Z del stage WB
    sc_in<bool>               wb_flag_C_fwd;     // C del stage WB
    sc_in<bool>               wb_flag_V_fwd;     // V del stage WB

    // Senales de control
    sc_in<bool>               id_ex_reg_wr;
    sc_in<bool>               id_ex_mem_wr;
    sc_in<bool>               id_ex_mem_rd;
    sc_in<bool>               id_ex_mem_to_reg;
    sc_in<bool>               id_ex_alu_src;
    sc_in<bool>               id_ex_branch;
    sc_in<bool>               id_ex_jump;
    sc_in<bool>               id_ex_halt;
    sc_in<bool>               id_ex_out_en;
    sc_in<bool>               id_ex_flags_wr;
    sc_in<sc_uint<4>>         id_ex_alu_op;

    // Datos
    sc_in<sc_uint<WORD_SIZE>> id_ex_data1;
    sc_in<sc_uint<WORD_SIZE>> id_ex_data2;
    sc_in<sc_uint<WORD_SIZE>> id_ex_imm;
    sc_in<sc_uint<3>>         id_ex_rd;
    sc_in<sc_uint<3>>         id_ex_rs1;
    sc_in<sc_uint<3>>         id_ex_rs2;
    sc_in<sc_uint<ADDR_SIZE>> id_ex_jump_addr;
    sc_in<sc_uint<ADDR_SIZE>> id_ex_pc_plus1;
    sc_in<bool>               id_ex_valid;

    // ── Entradas de Forwarding ────────────────────────
    // Resultado de MEM (EX->MEM forwarding)
    sc_in<sc_uint<WORD_SIZE>> mem_fwd_data;
    sc_in<sc_uint<3>>         mem_fwd_rd;
    sc_in<bool>               mem_fwd_reg_wr;

    // Resultado de WB (MEM->EX forwarding)
    sc_in<sc_uint<WORD_SIZE>> wb_fwd_data;
    sc_in<sc_uint<3>>         wb_fwd_rd;
    sc_in<bool>               wb_fwd_reg_wr;

    // ── Entradas de Flags (para saltos condicionales) ──
    sc_in<bool>               flag_Z;
    sc_in<bool>               flag_C;
    sc_in<bool>               flag_V;
    sc_in<bool>               flag_N;

    // ── Salidas al registro EX/MEM ────────────────────
    // Control
    sc_out<bool>               ex_mem_reg_wr;
    sc_out<bool>               ex_mem_mem_wr;
    sc_out<bool>               ex_mem_mem_rd;
    sc_out<bool>               ex_mem_mem_to_reg;
    sc_out<bool>               ex_mem_halt;
    sc_out<bool>               ex_mem_out_en;
    sc_out<bool>               ex_mem_flags_wr;

    // Datos
    sc_out<sc_uint<WORD_SIZE>> ex_mem_alu_result;
    sc_out<sc_uint<WORD_SIZE>> ex_mem_data2;     // Para STA
    sc_out<sc_uint<3>>         ex_mem_rd;
    sc_out<bool>               ex_mem_valid;

    // Flags nuevos calculados
    sc_out<bool>               ex_mem_flag_Z;
    sc_out<bool>               ex_mem_flag_C;
    sc_out<bool>               ex_mem_flag_V;
    sc_out<bool>               ex_mem_flag_N;
    sc_out<bool>               ex_mem_flag_H;
    sc_out<sc_uint<ADDR_SIZE>> ex_mem_pc;

    // ── Salidas de Banderas Combinacionales (para ID Forwarding) ──
    sc_out<bool>               ex_flag_Z_comb;
    sc_out<bool>               ex_flag_C_comb;
    sc_out<bool>               ex_flag_V_comb;
    sc_out<bool>               ex_flags_wr_comb;

    // ── Salida externa ────────────────────────────────
    sc_out<sc_uint<WORD_SIZE>> out_data;      // Para OUT
    sc_out<bool>               out_valid;     // OUT activo

    SC_CTOR(EX_Stage) {
        SC_METHOD(execute);
        sensitive << id_ex_valid << id_ex_data1 << id_ex_data2
            << id_ex_imm << id_ex_alu_op
            << id_ex_alu_src << id_ex_branch
            << id_ex_branch_type
            << id_ex_jump << id_ex_valid
            << id_ex_rs1 << id_ex_rs2
            << id_ex_rd << id_ex_jump_addr
            << id_ex_pc_plus1
            << id_ex_out_en
            << mem_fwd_data << mem_fwd_rd << mem_fwd_reg_wr
            << wb_fwd_data << wb_fwd_rd << wb_fwd_reg_wr
            << flag_Z << flag_C << flag_V << flag_N
            << mem_flags_wr
            << mem_flag_Z_fwd << mem_flag_C_fwd << mem_flag_V_fwd
            << wb_flags_wr                        // NUEVO
            << wb_flag_Z_fwd                      // NUEVO
            << wb_flag_C_fwd                      // NUEVO
            << wb_flag_V_fwd;                     // NUEVO

        SC_METHOD(latch);
        sensitive << clk.pos() << reset;
    }

    void execute();
    void latch();

private:
    // Resultados combinacionales
    sc_uint<WORD_SIZE> comb_alu_result;
    sc_uint<WORD_SIZE> comb_data2_fwd;
    bool               comb_flag_Z, comb_flag_C;
    bool               comb_flag_V, comb_flag_N;
    bool               comb_flag_H;
    bool               comb_pc_load;
    sc_uint<ADDR_SIZE> comb_jump_addr;
    bool               comb_flush;
    sc_uint<WORD_SIZE> comb_out_data;
    bool               comb_out_valid;

    // Registros EX/MEM
    bool               reg_reg_wr, reg_mem_wr, reg_mem_rd;
    bool               reg_mem_to_reg, reg_halt, reg_out_en;
    bool               reg_flags_wr;
    sc_uint<WORD_SIZE> reg_alu_result, reg_data2;
    sc_uint<3>         reg_rd;
    bool               reg_valid;
    bool               reg_flag_Z, reg_flag_C;
    bool               reg_flag_V, reg_flag_N;
    bool               reg_flag_H;
    sc_uint<ADDR_SIZE> reg_pc;
};