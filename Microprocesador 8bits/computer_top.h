#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"
#include "alu.h"
#include "register_file.h"
#include "flags_register.h"
#include "program_counter.h"
#include "instruction_cache.h"
#include "data_memory.h"
#include "if_stage.h"
#include "id_stage.h"
#include "ex_stage.h"
#include "mem_stage.h"
#include "wb_stage.h"

SC_MODULE(ComputerTop) {

    // ── Puertos externos ──────────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;

    // Salida externa (instruccion OUT)
    sc_out<sc_uint<WORD_SIZE>> out_port;
    sc_out<bool>               out_valid;
    sc_out<bool>               halted;

    // ── Submodulos ────────────────────────────────────
    ProgramCounter* pc;
    InstructionCache* icache;
    DataMemory* dmem;
    RegisterFile* rf;
    FlagsRegister* flags;
    IF_Stage* if_stage;
    ID_Stage* id_stage;
    EX_Stage* ex_stage;
    MEM_Stage* mem_stage;
    WB_Stage* wb_stage;

    // ════════════════════════════════════════════════
    // SENALES INTERNAS
    // ════════════════════════════════════════════════

    // ── PC ────────────────────────────────────────────
    sc_signal<sc_uint<ADDR_SIZE>> sig_pc_out;
    sc_signal<sc_uint<ADDR_SIZE>> sig_pc_next;
    sc_signal<bool>               sig_pc_en;
    sc_signal<bool>               sig_pc_load;
    sc_signal<sc_uint<ADDR_SIZE>> sig_pc_in;

    // ── IF Stage ──────────────────────────────────────
    sc_signal<sc_uint<ADDR_SIZE>> sig_fetch_addr;
    sc_signal<sc_uint<WORD_SIZE>> sig_instr_from_cache;
    sc_signal<sc_uint<WORD_SIZE>> sig_if_id_instr;
    sc_signal<sc_uint<ADDR_SIZE>> sig_if_id_pc_plus1;
    sc_signal<bool>               sig_if_id_valid;
    sc_signal<bool>               sig_stall_if;
    sc_signal<bool>               sig_flush_if;

    // ── ID Stage ──────────────────────────────────────
    sc_signal<sc_uint<3>>         sig_rf_rs1;
    sc_signal<sc_uint<3>>         sig_rf_rs2;
    sc_signal<sc_uint<WORD_SIZE>> sig_rf_data1;
    sc_signal<sc_uint<WORD_SIZE>> sig_rf_data2;
    sc_signal<sc_uint<2>>         sig_id_ex_branch_type; // NUEVO

    // Control ID->EX
    sc_signal<bool>               sig_id_ex_reg_wr;
    sc_signal<bool>               sig_id_ex_mem_wr;
    sc_signal<bool>               sig_id_ex_mem_rd;
    sc_signal<bool>               sig_id_ex_mem_to_reg;
    sc_signal<bool>               sig_id_ex_alu_src;
    sc_signal<bool>               sig_id_ex_branch;
    sc_signal<bool>               sig_id_ex_jump;
    sc_signal<bool>               sig_id_ex_halt;
    sc_signal<bool>               sig_id_ex_out_en;
    sc_signal<bool>               sig_id_ex_flags_wr;
    sc_signal<sc_uint<4>>         sig_id_ex_alu_op;
    sc_signal<bool>               sig_jump_flush;

    // Datos ID->EX
    sc_signal<sc_uint<WORD_SIZE>> sig_id_ex_data1;
    sc_signal<sc_uint<WORD_SIZE>> sig_id_ex_data2;
    sc_signal<sc_uint<WORD_SIZE>> sig_id_ex_imm;
    sc_signal<sc_uint<3>>         sig_id_ex_rd;
    sc_signal<sc_uint<3>>         sig_id_ex_rs1;
    sc_signal<sc_uint<3>>         sig_id_ex_rs2;
    sc_signal<sc_uint<ADDR_SIZE>> sig_id_ex_pc_plus1;
    sc_signal<sc_uint<ADDR_SIZE>> sig_id_ex_jump_addr;
    sc_signal<bool>               sig_id_ex_valid;

    // Hazard
    sc_signal<bool>               sig_stall_id;
    sc_signal<bool>               sig_flush_id;

    // ── EX Stage ──────────────────────────────────────
    // Control EX->MEM
    sc_signal<bool>               sig_ex_mem_reg_wr;
    sc_signal<bool>               sig_ex_mem_mem_wr;
    sc_signal<bool>               sig_ex_mem_mem_rd;
    sc_signal<bool>               sig_ex_mem_mem_to_reg;
    sc_signal<bool>               sig_ex_mem_halt;
    sc_signal<bool>               sig_ex_mem_out_en;
    sc_signal<bool>               sig_ex_mem_flags_wr;

    // Datos EX->MEM
    sc_signal<sc_uint<WORD_SIZE>> sig_ex_mem_alu_result;
    sc_signal<sc_uint<WORD_SIZE>> sig_ex_mem_data2;
    sc_signal<sc_uint<3>>         sig_ex_mem_rd;
    sc_signal<bool>               sig_ex_mem_valid;
    sc_signal<bool>               sig_ex_mem_flag_Z;
    sc_signal<bool>               sig_ex_mem_flag_C;
    sc_signal<bool>               sig_ex_mem_flag_V;
    sc_signal<bool>               sig_ex_mem_flag_N;
    sc_signal<bool>               sig_ex_mem_flag_H;
    sc_signal<sc_uint<ADDR_SIZE>> sig_ex_mem_pc;

    // Control de flujo desde ID (Early Branch Resolution)
    sc_signal<bool>               sig_pc_load_id;
    sc_signal<sc_uint<ADDR_SIZE>> sig_pc_jump_addr;
    sc_signal<bool>               sig_pipeline_flush;

    // Prediccion de saltos desde IF
    sc_signal<bool>               sig_pred_taken;
    sc_signal<sc_uint<ADDR_SIZE>> sig_pred_target;
    sc_signal<bool>               sig_if_id_pred_taken;
    sc_signal<sc_uint<ADDR_SIZE>> sig_if_id_pred_target;

    // Banderas combinacionales desde EX (para ID stage forwarding)
    sc_signal<bool>               sig_ex_flag_Z_comb;
    sc_signal<bool>               sig_ex_flag_C_comb;
    sc_signal<bool>               sig_ex_flag_V_comb;
    sc_signal<bool>               sig_ex_flags_wr_comb;

    // ── MEM Stage ─────────────────────────────────────
    sc_signal<sc_uint<ADDR_SIZE>> sig_dm_addr;
    sc_signal<sc_uint<WORD_SIZE>> sig_dm_wr_data;
    sc_signal<bool>               sig_dm_mem_wr;
    sc_signal<bool>               sig_dm_mem_rd;
    sc_signal<sc_uint<WORD_SIZE>> sig_dm_rd_data;

    // Control MEM->WB
    sc_signal<bool>               sig_mem_wb_reg_wr;
    sc_signal<bool>               sig_mem_wb_mem_to_reg;
    sc_signal<bool>               sig_mem_wb_halt;
    sc_signal<bool>               sig_mem_wb_flags_wr;

    // Datos MEM->WB
    sc_signal<sc_uint<WORD_SIZE>> sig_mem_wb_alu_result;
    sc_signal<sc_uint<WORD_SIZE>> sig_mem_wb_mem_data;
    sc_uint<3>                    dummy_mem_wb_rd;
    sc_signal<sc_uint<3>>         sig_mem_wb_rd;
    sc_signal<bool>               sig_mem_wb_valid;
    sc_signal<bool>               sig_mem_wb_flag_Z;
    sc_signal<bool>               sig_mem_wb_flag_C;
    sc_signal<bool>               sig_mem_wb_flag_V;
    sc_signal<bool>               sig_mem_wb_flag_N;
    sc_signal<bool>               sig_mem_wb_flag_H;
    sc_signal<sc_uint<ADDR_SIZE>> sig_mem_wb_pc;

    // Forwarding MEM->EX
    sc_signal<sc_uint<WORD_SIZE>> sig_mem_fwd_data;
    sc_signal<sc_uint<3>>         sig_mem_fwd_rd;
    sc_signal<bool>               sig_mem_fwd_reg_wr;

    // ── WB Stage ──────────────────────────────────────
    sc_signal<sc_uint<WORD_SIZE>> sig_rf_wr_data;
    sc_signal<sc_uint<3>>         sig_rf_wr_rd;
    sc_signal<bool>               sig_rf_reg_wr;

    // Flags WB->FlagsRegister
    sc_signal<bool>               sig_flags_wr;
    sc_signal<bool>               sig_wb_flag_Z;
    sc_signal<bool>               sig_wb_flag_C;
    sc_signal<bool>               sig_wb_flag_V;
    sc_signal<bool>               sig_wb_flag_N;
    sc_signal<bool>               sig_wb_flag_H;

    // Forwarding WB->EX
    sc_signal<sc_uint<WORD_SIZE>> sig_wb_fwd_data;
    sc_signal<sc_uint<3>>         sig_wb_fwd_rd;
    sc_signal<bool>               sig_wb_fwd_reg_wr;

    // ── Flags Register salidas ────────────────────────
    sc_signal<bool>               sig_flag_Z;
    sc_signal<bool>               sig_flag_C;
    sc_signal<bool>               sig_flag_V;
    sc_signal<bool>               sig_flag_N;
    sc_signal<bool>               sig_flag_H;

    // ── Halt interno ──────────────────────────────────
    sc_signal<bool>               sig_halt;

    // ── Metodo de control global ──────────────────────
    SC_CTOR(ComputerTop);
    ~ComputerTop();

    void load_program(sc_uint<WORD_SIZE>*instrs, int isize,
        sc_uint<WORD_SIZE>*data, int dsize);

    void connect_pipeline();
    void control_logic();
};
