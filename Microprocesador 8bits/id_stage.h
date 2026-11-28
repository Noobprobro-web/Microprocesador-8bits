#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

// ═══════════════════════════════════════════════════
// ETAPA ID — Instruction Decode
// Responsabilidades:
//   1. Decodificar OpCode -> senales de control
//   2. Leer Register File (2 puertos)
//   3. Extender signo del inmediato
//   4. Detectar Data Hazards -> generar stall
//   5. Pasar todo al registro ID/EX
// ═══════════════════════════════════════════════════

SC_MODULE(ID_Stage) {

    // ── Entradas desde IF/ID ──────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;
    sc_in<sc_uint<WORD_SIZE>> if_id_instr;
    sc_in<sc_uint<ADDR_SIZE>> if_id_pc_plus1;
    sc_in<bool>               if_id_valid;
    sc_in<bool>               if_id_pred_taken;
    sc_in<sc_uint<ADDR_SIZE>> if_id_pred_target;

    // ── Entradas desde Register File ──────────────────
    sc_in<sc_uint<WORD_SIZE>> rf_data1;   // Dato registro Rs1
    sc_in<sc_uint<WORD_SIZE>> rf_data2;   // Dato registro Rs2

    // ── Entradas para deteccion de hazards ────────────
    // Indice Rd de la etapa EX (instruccion en vuelo)
    sc_in<sc_uint<3>>         ex_rd;
    sc_in<bool>               ex_reg_wr;
    sc_in<bool>               ex_mem_rd;  // EX hace LDA?
    sc_in<bool>               jump_flush;

    // ── Entradas de Flags (para evaluar saltos en ID) ─
    sc_in<bool>               flag_Z;
    sc_in<bool>               flag_C;
    sc_in<bool>               flag_V;

    // Flags forwarding desde EX (combinacional)
    sc_in<bool>               ex_flags_wr;
    sc_in<bool>               ex_flag_Z_fwd;
    sc_in<bool>               ex_flag_C_fwd;
    sc_in<bool>               ex_flag_V_fwd;

    // Flags forwarding desde MEM (EX/MEM latch)
    sc_in<bool>               mem_flags_wr;
    sc_in<bool>               mem_flag_Z_fwd;
    sc_in<bool>               mem_flag_C_fwd;
    sc_in<bool>               mem_flag_V_fwd;

    // Flags forwarding desde WB (MEM/WB latch)
    sc_in<bool>               wb_flags_wr;
    sc_in<bool>               wb_flag_Z_fwd;
    sc_in<bool>               wb_flag_C_fwd;
    sc_in<bool>               wb_flag_V_fwd;

    // ── Salidas hacia Register File ───────────────────
    sc_out<sc_uint<3>>        rf_rs1;     // Indice fuente 1
    sc_out<sc_uint<3>>        rf_rs2;     // Indice fuente 2

    // ── Salidas al registro ID/EX ──────────────────────
    // Senales de control
    sc_out<bool>              id_ex_reg_wr;
    sc_out<bool>              id_ex_mem_wr;
    sc_out<bool>              id_ex_mem_rd;
    sc_out<bool>              id_ex_mem_to_reg;
    sc_out<bool>              id_ex_alu_src;
    sc_out<bool>              id_ex_branch;
    sc_out<sc_uint<2>>        id_ex_branch_type;
    sc_out<bool>              id_ex_jump;
    sc_out<bool>              id_ex_halt;
    sc_out<bool>              id_ex_out_en;
    sc_out<bool>              id_ex_flags_wr;
    sc_out<sc_uint<4>>        id_ex_alu_op;

    // Datos
    sc_out<sc_uint<WORD_SIZE>> id_ex_data1;      // Valor Rs1
    sc_out<sc_uint<WORD_SIZE>> id_ex_data2;      // Valor Rs2
    sc_out<sc_uint<WORD_SIZE>> id_ex_imm;        // Inmediato extendido
    sc_out<sc_uint<3>>         id_ex_rd;         // Indice destino
    sc_out<sc_uint<3>>         id_ex_rs1;        // Indice fuente 1
    sc_out<sc_uint<3>>         id_ex_rs2;        // Indice fuente 2
    sc_out<sc_uint<ADDR_SIZE>> id_ex_pc_plus1;   // PC+1
    sc_out<sc_uint<ADDR_SIZE>> id_ex_jump_addr;  // Destino salto
    sc_out<bool>               id_ex_valid;

    // ── Salidas de control del PC (Early Branch Resolution) ─
    sc_out<bool>               pc_load;         // Correccion/salto forzado
    sc_out<sc_uint<ADDR_SIZE>> pc_jump_addr;    // Direccion destino
    sc_out<bool>               pipeline_flush;  // Limpiar IF/ID

    // ── Salidas de control del pipeline ───────────────
    sc_out<bool>              stall_out;   // Pedir stall a IF
    sc_out<bool>              flush_out;   // Pedir flush a IF

    SC_CTOR(ID_Stage) {
        SC_METHOD(decode);
        sensitive << if_id_instr << if_id_pc_plus1
            << if_id_valid << if_id_pred_taken << if_id_pred_target
            << rf_data1 << rf_data2
            << ex_rd << ex_reg_wr << ex_mem_rd
            << flag_Z << flag_C << flag_V
            << ex_flags_wr << ex_flag_Z_fwd << ex_flag_C_fwd << ex_flag_V_fwd
            << mem_flags_wr << mem_flag_Z_fwd << mem_flag_C_fwd << mem_flag_V_fwd
            << wb_flags_wr << wb_flag_Z_fwd << wb_flag_C_fwd << wb_flag_V_fwd;

        SC_METHOD(latch);
        sensitive << clk.pos() << reset;
    }

    void decode();
    void latch();

private:
    // Registros internos ID/EX
    bool              reg_reg_wr, reg_mem_wr, reg_mem_rd;
    bool              reg_mem_to_reg, reg_alu_src;
    bool              reg_branch, reg_jump, reg_halt;
    bool              reg_out_en, reg_flags_wr;
    sc_uint<2>        comb_branch_type;
    sc_uint<4>        reg_alu_op;
    sc_uint<WORD_SIZE> reg_data1, reg_data2, reg_imm;
    sc_uint<3>        reg_rd, reg_rs1, reg_rs2;
    sc_uint<ADDR_SIZE> reg_pc_plus1, reg_jump_addr;
    bool              reg_valid;

    // Valores combinacionales (calculados en decode)
    bool              comb_stall;
    bool              comb_flush;
    bool              comb_reg_wr, comb_mem_wr, comb_mem_rd;
    bool              comb_mem_to_reg, comb_alu_src;
    bool              comb_branch, comb_jump, comb_halt;
    bool              comb_out_en, comb_flags_wr;
    sc_uint<2>        reg_branch_type;
    sc_uint<4>        comb_alu_op;
    sc_uint<WORD_SIZE> comb_data1, comb_data2, comb_imm;
    sc_uint<3>        comb_rd, comb_rs1, comb_rs2;
    sc_uint<ADDR_SIZE> comb_pc_plus1, comb_jump_addr;
};