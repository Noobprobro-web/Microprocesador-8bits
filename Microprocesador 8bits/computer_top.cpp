#include "computer_top.h"

ComputerTop::ComputerTop(sc_module_name name) : sc_module(name) {

    // ── Instanciar submodulos ─────────────────────────
    pc = new ProgramCounter("PC");
    icache = new InstructionCache("ICACHE");
    dmem = new DataMemory("DMEM");
    rf = new RegisterFile("RF");
    flags = new FlagsRegister("FLAGS");
    if_stage = new IF_Stage("IF");
    id_stage = new ID_Stage("ID");
    ex_stage = new EX_Stage("EX");
    mem_stage = new MEM_Stage("MEM");
    wb_stage = new WB_Stage("WB");

    connect_pipeline();

    // Proceso de control: stall y halt
    SC_METHOD(control_logic);
    sensitive << sig_stall_id << sig_pipeline_flush
        << sig_pc_load_id << sig_pc_jump_addr
        << sig_pred_taken << sig_halt << reset;
}

ComputerTop::~ComputerTop() {
    delete pc;    delete icache; delete dmem;
    delete rf;    delete flags;
    delete if_stage; delete id_stage; delete ex_stage;
    delete mem_stage;delete wb_stage;
}

void ComputerTop::load_program(sc_uint<WORD_SIZE>* instrs, int isize,
    sc_uint<WORD_SIZE>* data, int dsize) {
    icache->load_program(instrs, isize);
    dmem->load_data(data, dsize);
}

void ComputerTop::control_logic() {

    if (reset.read()) {
        sig_pc_en.write(false);
        sig_pc_load.write(false);
        sig_pc_in.write(0);
        sig_stall_if.write(false);
        sig_flush_if.write(false);
        sig_jump_flush.write(false);
        halted.write(false);
        return;
    }

    // HALT: congelar todo el pipeline
    if (sig_halt.read()) {
        sig_pc_en.write(false);
        sig_stall_if.write(true);
        halted.write(true);
        return;
    }

    halted.write(false);

    // STALL por hazard: congelar IF e ID, dejar correr EX/MEM/WB
    bool stall = sig_stall_id.read();
    sig_stall_if.write(stall);
    sig_pc_en.write(!stall);

    // JUMP/BRANCH: resolver mediante prediccion (IF) y correccion (ID)
    bool corrected = sig_pc_load_id.read();
    bool pred_taken = sig_pred_taken.read() && !stall;

    if (corrected) {
        sig_pc_load.write(true);
        sig_pc_in.write(sig_pc_jump_addr.read());
        sig_flush_if.write(true);       // Limpiar IF/ID que contiene instruccion incorrecta
        sig_jump_flush.write(true);     // Limpiar ID/EX en caso de correccion
    } else if (pred_taken) {
        sig_pc_load.write(true);
        sig_pc_in.write(sig_pred_target.read());
        sig_flush_if.write(false);      // No flush, solo redirigir la busqueda
        sig_jump_flush.write(false);
    } else {
        sig_pc_load.write(false);
        sig_flush_if.write(false);
        sig_jump_flush.write(false);
    }
}

void ComputerTop::connect_pipeline() {

    // ── Program Counter ───────────────────────────────
    pc->clk(clk);          pc->reset(reset);
    pc->pc_en(sig_pc_en);  pc->pc_load(sig_pc_load);
    pc->pc_in(sig_pc_in);
    pc->pc_out(sig_pc_out);pc->pc_next(sig_pc_next);

    // ── Instruction Cache ─────────────────────────────
    icache->addr(sig_fetch_addr);
    icache->instr(sig_instr_from_cache);

    // ── IF Stage ──────────────────────────────────────
    if_stage->clk(clk);          if_stage->reset(reset);
    if_stage->pc_out(sig_pc_out);
    if_stage->pc_next(sig_pc_next);
    if_stage->instr_in(sig_instr_from_cache);
    if_stage->stall(sig_stall_if);
    if_stage->flush(sig_flush_if);
    if_stage->if_id_instr(sig_if_id_instr);
    if_stage->if_id_pc_plus1(sig_if_id_pc_plus1);
    if_stage->if_id_valid(sig_if_id_valid);
    if_stage->if_id_pred_taken(sig_if_id_pred_taken);
    if_stage->if_id_pred_target(sig_if_id_pred_target);
    if_stage->fetch_addr(sig_fetch_addr);
    if_stage->pred_taken(sig_pred_taken);
    if_stage->pred_target(sig_pred_target);

    // ── Register File ─────────────────────────────────
    rf->clk(clk);          rf->reset(reset);
    rf->rs1(sig_rf_rs1);   rf->rs2(sig_rf_rs2);
    rf->rd(sig_rf_wr_rd);  rf->wr_data(sig_rf_wr_data);
    rf->reg_wr(sig_rf_reg_wr);
    rf->rd_data1(sig_rf_data1);
    rf->rd_data2(sig_rf_data2);

    // ── ID Stage ──────────────────────────────────────
    id_stage->clk(clk);    id_stage->reset(reset);
    id_stage->if_id_instr(sig_if_id_instr);
    id_stage->if_id_pc_plus1(sig_if_id_pc_plus1);
    id_stage->if_id_valid(sig_if_id_valid);
    id_stage->if_id_pred_taken(sig_if_id_pred_taken);
    id_stage->if_id_pred_target(sig_if_id_pred_target);
    id_stage->rf_data1(sig_rf_data1);
    id_stage->rf_data2(sig_rf_data2);
    id_stage->rf_rs1(sig_rf_rs1);
    id_stage->rf_rs2(sig_rf_rs2);
    id_stage->ex_rd(sig_id_ex_rd);
    id_stage->ex_reg_wr(sig_id_ex_reg_wr);
    id_stage->ex_mem_rd(sig_id_ex_mem_rd);
    id_stage->id_ex_reg_wr(sig_id_ex_reg_wr);
    id_stage->id_ex_mem_wr(sig_id_ex_mem_wr);
    id_stage->id_ex_mem_rd(sig_id_ex_mem_rd);
    id_stage->id_ex_mem_to_reg(sig_id_ex_mem_to_reg);
    id_stage->id_ex_alu_src(sig_id_ex_alu_src);
    id_stage->id_ex_branch(sig_id_ex_branch);
    id_stage->id_ex_jump(sig_id_ex_jump);
    id_stage->id_ex_halt(sig_id_ex_halt);
    id_stage->id_ex_out_en(sig_id_ex_out_en);
    id_stage->id_ex_flags_wr(sig_id_ex_flags_wr);
    id_stage->id_ex_alu_op(sig_id_ex_alu_op);
    id_stage->id_ex_data1(sig_id_ex_data1);
    id_stage->id_ex_data2(sig_id_ex_data2);
    id_stage->id_ex_imm(sig_id_ex_imm);
    id_stage->id_ex_rd(sig_id_ex_rd);
    id_stage->id_ex_rs1(sig_id_ex_rs1);
    id_stage->id_ex_rs2(sig_id_ex_rs2);
    id_stage->id_ex_pc_plus1(sig_id_ex_pc_plus1);
    id_stage->id_ex_jump_addr(sig_id_ex_jump_addr);
    id_stage->id_ex_valid(sig_id_ex_valid);
    id_stage->stall_out(sig_stall_id);
    id_stage->flush_out(sig_flush_id);
    id_stage->id_ex_branch_type(sig_id_ex_branch_type);
    id_stage->jump_flush(sig_jump_flush);

    // Flags forwarding y PC outputs de ID Stage
    id_stage->flag_Z(sig_flag_Z);
    id_stage->flag_C(sig_flag_C);
    id_stage->flag_V(sig_flag_V);
    id_stage->ex_flags_wr(sig_ex_flags_wr_comb);
    id_stage->ex_flag_Z_fwd(sig_ex_flag_Z_comb);
    id_stage->ex_flag_C_fwd(sig_ex_flag_C_comb);
    id_stage->ex_flag_V_fwd(sig_ex_flag_V_comb);
    id_stage->mem_flags_wr(sig_ex_mem_flags_wr);
    id_stage->mem_flag_Z_fwd(sig_ex_mem_flag_Z);
    id_stage->mem_flag_C_fwd(sig_ex_mem_flag_C);
    id_stage->mem_flag_V_fwd(sig_ex_mem_flag_V);
    id_stage->wb_flags_wr(sig_mem_wb_flags_wr);
    id_stage->wb_flag_Z_fwd(sig_mem_wb_flag_Z);
    id_stage->wb_flag_C_fwd(sig_mem_wb_flag_C);
    id_stage->wb_flag_V_fwd(sig_mem_wb_flag_V);
    id_stage->pc_load(sig_pc_load_id);
    id_stage->pc_jump_addr(sig_pc_jump_addr);
    id_stage->pipeline_flush(sig_pipeline_flush);

    // ── Flags Register ────────────────────────────────
    flags->clk(clk);       flags->reset(reset);
    flags->flags_wr(sig_flags_wr);
    flags->in_Z(sig_wb_flag_Z);
    flags->in_C(sig_wb_flag_C);
    flags->in_V(sig_wb_flag_V);
    flags->in_N(sig_wb_flag_N);
    flags->in_H(sig_wb_flag_H);
    flags->out_Z(sig_flag_Z);
    flags->out_C(sig_flag_C);
    flags->out_V(sig_flag_V);
    flags->out_N(sig_flag_N);
    flags->out_H(sig_flag_H);

    // ── EX Stage ──────────────────────────────────────
    ex_stage->clk(clk);    ex_stage->reset(reset);
    ex_stage->id_ex_reg_wr(sig_id_ex_reg_wr);
    ex_stage->id_ex_mem_wr(sig_id_ex_mem_wr);
    ex_stage->id_ex_mem_rd(sig_id_ex_mem_rd);
    ex_stage->id_ex_mem_to_reg(sig_id_ex_mem_to_reg);
    ex_stage->id_ex_alu_src(sig_id_ex_alu_src);
    ex_stage->id_ex_branch(sig_id_ex_branch);
    ex_stage->id_ex_jump(sig_id_ex_jump);
    ex_stage->id_ex_halt(sig_id_ex_halt);
    ex_stage->id_ex_out_en(sig_id_ex_out_en);
    ex_stage->id_ex_flags_wr(sig_id_ex_flags_wr);
    ex_stage->id_ex_alu_op(sig_id_ex_alu_op);
    ex_stage->id_ex_data1(sig_id_ex_data1);
    ex_stage->id_ex_data2(sig_id_ex_data2);
    ex_stage->id_ex_imm(sig_id_ex_imm);
    ex_stage->id_ex_rd(sig_id_ex_rd);
    ex_stage->id_ex_rs1(sig_id_ex_rs1);
    ex_stage->id_ex_rs2(sig_id_ex_rs2);
    ex_stage->id_ex_jump_addr(sig_id_ex_jump_addr);
    ex_stage->id_ex_valid(sig_id_ex_valid);
    ex_stage->id_ex_pc_plus1(sig_id_ex_pc_plus1);
    ex_stage->mem_fwd_data(sig_mem_fwd_data);
    ex_stage->mem_fwd_rd(sig_mem_fwd_rd);
    ex_stage->mem_fwd_reg_wr(sig_mem_fwd_reg_wr);
    ex_stage->wb_fwd_data(sig_wb_fwd_data);
    ex_stage->wb_fwd_rd(sig_wb_fwd_rd);
    ex_stage->wb_fwd_reg_wr(sig_wb_fwd_reg_wr);
    ex_stage->flag_Z(sig_flag_Z);
    ex_stage->flag_C(sig_flag_C);
    ex_stage->flag_V(sig_flag_V);
    ex_stage->flag_N(sig_flag_N);
    ex_stage->ex_mem_reg_wr(sig_ex_mem_reg_wr);
    ex_stage->ex_mem_mem_wr(sig_ex_mem_mem_wr);
    ex_stage->ex_mem_mem_rd(sig_ex_mem_mem_rd);
    ex_stage->ex_mem_mem_to_reg(sig_ex_mem_mem_to_reg);
    ex_stage->ex_mem_halt(sig_ex_mem_halt);
    ex_stage->ex_mem_out_en(sig_ex_mem_out_en);
    ex_stage->ex_mem_flags_wr(sig_ex_mem_flags_wr);
    ex_stage->ex_mem_alu_result(sig_ex_mem_alu_result);
    ex_stage->ex_mem_data2(sig_ex_mem_data2);
    ex_stage->ex_mem_rd(sig_ex_mem_rd);
    ex_stage->ex_mem_valid(sig_ex_mem_valid);
    ex_stage->ex_mem_flag_Z(sig_ex_mem_flag_Z);
    ex_stage->ex_mem_flag_C(sig_ex_mem_flag_C);
    ex_stage->ex_mem_flag_V(sig_ex_mem_flag_V);
    ex_stage->ex_mem_flag_N(sig_ex_mem_flag_N);
    ex_stage->ex_mem_flag_H(sig_ex_mem_flag_H);
    ex_stage->ex_mem_pc(sig_ex_mem_pc);
    ex_stage->ex_flag_Z_comb(sig_ex_flag_Z_comb);
    ex_stage->ex_flag_C_comb(sig_ex_flag_C_comb);
    ex_stage->ex_flag_V_comb(sig_ex_flag_V_comb);
    ex_stage->ex_flags_wr_comb(sig_ex_flags_wr_comb);
    ex_stage->out_data(out_port);
    ex_stage->out_valid(out_valid);
    ex_stage->id_ex_branch_type(sig_id_ex_branch_type);
    ex_stage->mem_flags_wr(sig_ex_mem_flags_wr);
    ex_stage->mem_flag_Z_fwd(sig_ex_mem_flag_Z);
    ex_stage->mem_flag_C_fwd(sig_ex_mem_flag_C);
    ex_stage->mem_flag_V_fwd(sig_ex_mem_flag_V);
    ex_stage->wb_flags_wr(sig_mem_wb_flags_wr);
    ex_stage->wb_flag_Z_fwd(sig_mem_wb_flag_Z);
    ex_stage->wb_flag_C_fwd(sig_mem_wb_flag_C);
    ex_stage->wb_flag_V_fwd(sig_mem_wb_flag_V);

    // ── MEM Stage ─────────────────────────────────────
    mem_stage->clk(clk);   mem_stage->reset(reset);
    mem_stage->ex_mem_reg_wr(sig_ex_mem_reg_wr);
    mem_stage->ex_mem_mem_wr(sig_ex_mem_mem_wr);
    mem_stage->ex_mem_mem_rd(sig_ex_mem_mem_rd);
    mem_stage->ex_mem_mem_to_reg(sig_ex_mem_mem_to_reg);
    mem_stage->ex_mem_halt(sig_ex_mem_halt);
    mem_stage->ex_mem_out_en(sig_ex_mem_out_en);
    mem_stage->ex_mem_flags_wr(sig_ex_mem_flags_wr);
    mem_stage->ex_mem_alu_result(sig_ex_mem_alu_result);
    mem_stage->ex_mem_data2(sig_ex_mem_data2);
    mem_stage->ex_mem_rd(sig_ex_mem_rd);
    mem_stage->ex_mem_valid(sig_ex_mem_valid);
    mem_stage->ex_mem_flag_Z(sig_ex_mem_flag_Z);
    mem_stage->ex_mem_flag_C(sig_ex_mem_flag_C);
    mem_stage->ex_mem_flag_V(sig_ex_mem_flag_V);
    mem_stage->ex_mem_flag_N(sig_ex_mem_flag_N);
    mem_stage->ex_mem_flag_H(sig_ex_mem_flag_H);
    mem_stage->ex_mem_pc(sig_ex_mem_pc);
    mem_stage->dm_addr(sig_dm_addr);
    mem_stage->dm_wr_data(sig_dm_wr_data);
    mem_stage->dm_mem_wr(sig_dm_mem_wr);
    mem_stage->dm_mem_rd(sig_dm_mem_rd);
    mem_stage->dm_rd_data(sig_dm_rd_data);
    mem_stage->mem_wb_reg_wr(sig_mem_wb_reg_wr);
    mem_stage->mem_wb_mem_to_reg(sig_mem_wb_mem_to_reg);
    mem_stage->mem_wb_halt(sig_mem_wb_halt);
    mem_stage->mem_wb_flags_wr(sig_mem_wb_flags_wr);
    mem_stage->mem_wb_alu_result(sig_mem_wb_alu_result);
    mem_stage->mem_wb_mem_data(sig_mem_wb_mem_data);
    mem_stage->mem_wb_rd(sig_mem_wb_rd);
    mem_stage->mem_wb_valid(sig_mem_wb_valid);
    mem_stage->mem_wb_flag_Z(sig_mem_wb_flag_Z);
    mem_stage->mem_wb_flag_C(sig_mem_wb_flag_C);
    mem_stage->mem_wb_flag_V(sig_mem_wb_flag_V);
    mem_stage->mem_wb_flag_N(sig_mem_wb_flag_N);
    mem_stage->mem_wb_flag_H(sig_mem_wb_flag_H);
    mem_stage->mem_wb_pc(sig_mem_wb_pc);
    mem_stage->fwd_data(sig_mem_fwd_data);
    mem_stage->fwd_rd(sig_mem_fwd_rd);
    mem_stage->fwd_reg_wr(sig_mem_fwd_reg_wr);

    // ── Data Memory ───────────────────────────────────
    dmem->clk(clk);        dmem->reset(reset);
    dmem->addr(sig_dm_addr);
    dmem->wr_data(sig_dm_wr_data);
    dmem->mem_wr(sig_dm_mem_wr);
    dmem->mem_rd(sig_dm_mem_rd);
    dmem->rd_data(sig_dm_rd_data);

    // ── WB Stage ──────────────────────────────────────
    wb_stage->clk(clk);    wb_stage->reset(reset);
    wb_stage->mem_wb_reg_wr(sig_mem_wb_reg_wr);
    wb_stage->mem_wb_mem_to_reg(sig_mem_wb_mem_to_reg);
    wb_stage->mem_wb_halt(sig_mem_wb_halt);
    wb_stage->mem_wb_flags_wr(sig_mem_wb_flags_wr);
    wb_stage->mem_wb_alu_result(sig_mem_wb_alu_result);
    wb_stage->mem_wb_mem_data(sig_mem_wb_mem_data);
    wb_stage->mem_wb_rd(sig_mem_wb_rd);
    wb_stage->mem_wb_valid(sig_mem_wb_valid);
    wb_stage->mem_wb_flag_Z(sig_mem_wb_flag_Z);
    wb_stage->mem_wb_flag_C(sig_mem_wb_flag_C);
    wb_stage->mem_wb_flag_V(sig_mem_wb_flag_V);
    wb_stage->mem_wb_flag_N(sig_mem_wb_flag_N);
    wb_stage->mem_wb_flag_H(sig_mem_wb_flag_H);
    wb_stage->rf_wr_data(sig_rf_wr_data);
    wb_stage->rf_rd(sig_rf_wr_rd);
    wb_stage->rf_reg_wr(sig_rf_reg_wr);
    wb_stage->flags_wr(sig_flags_wr);
    wb_stage->out_flag_Z(sig_wb_flag_Z);
    wb_stage->out_flag_C(sig_wb_flag_C);
    wb_stage->out_flag_V(sig_wb_flag_V);
    wb_stage->out_flag_N(sig_wb_flag_N);
    wb_stage->out_flag_H(sig_wb_flag_H);
    wb_stage->fwd_data(sig_wb_fwd_data);
    wb_stage->fwd_rd(sig_wb_fwd_rd);
    wb_stage->fwd_reg_wr(sig_wb_fwd_reg_wr);
    wb_stage->halt(sig_halt);
}