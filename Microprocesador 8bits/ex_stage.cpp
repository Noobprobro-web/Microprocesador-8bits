#include "ex_stage.h"
#include "alu.h"

void EX_Stage::execute() {

    if (reset.read()) {
        comb_alu_result = 0; comb_data2_fwd = 0;
        comb_flag_Z = false; comb_flag_C = false;
        comb_flag_V = false; comb_flag_N = false;
        comb_out_data = 0; comb_out_valid = false;
        ex_flag_Z_comb.write(false);
        ex_flag_C_comb.write(false);
        ex_flag_V_comb.write(false);
        ex_flags_wr_comb.write(false);
        out_data.write(0); out_valid.write(false);
        return;
    }

    bool valid = id_ex_valid.read();

    // ── Forwarding Unit ───────────────────────────────
    sc_uint<3> rs1 = id_ex_rs1.read();
    sc_uint<3> rs2 = id_ex_rs2.read();

    sc_uint<WORD_SIZE> operand_A = id_ex_data1.read();
    sc_uint<WORD_SIZE> operand_B = id_ex_data2.read();

    if (mem_fwd_reg_wr.read() && mem_fwd_rd.read() != 0
        && mem_fwd_rd.read() == rs1)
        operand_A = mem_fwd_data.read();
    else if (wb_fwd_reg_wr.read() && wb_fwd_rd.read() != 0
        && wb_fwd_rd.read() == rs1)
        operand_A = wb_fwd_data.read();

    if (mem_fwd_reg_wr.read() && mem_fwd_rd.read() != 0
        && mem_fwd_rd.read() == rs2)
        operand_B = mem_fwd_data.read();
    else if (wb_fwd_reg_wr.read() && wb_fwd_rd.read() != 0
        && wb_fwd_rd.read() == rs2)
        operand_B = wb_fwd_data.read();

    // ── Guardar dato ANTES del override (para STA) ────
    sc_uint<WORD_SIZE> store_data = operand_B;

    if (id_ex_alu_src.read())
        operand_B = id_ex_imm.read();

    // store_data = valor del registro rs2 (R1 para STA)
    comb_data2_fwd = store_data;

    // ── ALU ───────────────────────────────────────────
    sc_uint<4> op = id_ex_alu_op.read();
    sc_uint<ALU_WIDTH> full_result = 0;
    sc_uint<WORD_SIZE>     res = 0;

    switch (op) {
    case ALU_ADD:
        full_result = (sc_uint<ALU_WIDTH>)operand_A + (sc_uint<ALU_WIDTH>)operand_B;
        res = full_result.range(SIGN_BIT, 0);
        break;
    case ALU_SUB:
        full_result = (sc_uint<ALU_WIDTH>)operand_A + (sc_uint<ALU_WIDTH>)(~operand_B + 1);
        res = full_result.range(SIGN_BIT, 0);
        break;
    case ALU_AND:
        res = operand_A & operand_B;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;
    case ALU_OR:
        res = operand_A | operand_B;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;
    case ALU_XOR:
        res = operand_A ^ operand_B;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;
    case ALU_NOT:
        res = ~operand_A;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;
    case ALU_SHL:
        full_result = (sc_uint<ALU_WIDTH>)operand_A << 1;
        res = full_result.range(SIGN_BIT, 0);
        break;
    case ALU_SHR:
        res = operand_A >> 1;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;
    default:
        res = operand_A;
        full_result = (sc_uint<ALU_WIDTH>)operand_A;
        break;
    }

    comb_alu_result = res;

    // ── Flags ─────────────────────────────────────────
    comb_flag_Z = (res == 0);
    comb_flag_C = (bool)full_result[CARRY_BIT];
    comb_flag_N = (bool)res[SIGN_BIT];
    comb_flag_V = false;
    if (op == ALU_ADD)
        comb_flag_V = ((bool)operand_A[SIGN_BIT] == (bool)operand_B[SIGN_BIT])
        && ((bool)res[SIGN_BIT] != (bool)operand_A[SIGN_BIT]);
    else if (op == ALU_SUB)
        comb_flag_V = ((bool)operand_A[SIGN_BIT] != (bool)operand_B[SIGN_BIT])
        && ((bool)res[SIGN_BIT] == (bool)operand_B[SIGN_BIT]);

    // H: half-carry
    comb_flag_H = false;
    if (op == ALU_ADD) {
        sc_uint<HALF_BIT+1> half = operand_A.range(HALF_BIT-1, 0) + operand_B.range(HALF_BIT-1, 0);
        comb_flag_H = (bool)half[HALF_BIT];
    } else if (op == ALU_SUB) {
        sc_uint<HALF_BIT+1> half = operand_A.range(HALF_BIT-1, 0) + (~operand_B.range(HALF_BIT-1, 0) + 1);
        comb_flag_H = (bool)half[HALF_BIT];
    }

    // ── Banderas Combinacionales para ID stage forwarding ─────────────
    ex_flag_Z_comb.write(comb_flag_Z);
    ex_flag_C_comb.write(comb_flag_C);
    ex_flag_V_comb.write(comb_flag_V);
    ex_flags_wr_comb.write(id_ex_flags_wr.read() && valid);

    // ── OUT ───────────────────────────────────────────
    comb_out_valid = valid && id_ex_out_en.read();
    comb_out_data = operand_A;
    out_data.write(comb_out_data);
    out_valid.write(comb_out_valid);
}

void EX_Stage::latch() {

    if (reset.read()) {
        reg_reg_wr = false; reg_mem_wr = false;
        reg_mem_rd = false; reg_mem_to_reg = false;
        reg_halt = false; reg_out_en = false;
        reg_flags_wr = false;
        reg_alu_result = 0;     reg_data2 = 0;
        reg_rd = 0;     reg_valid = false;
        reg_flag_Z = false; reg_flag_C = false;
        reg_flag_V = false; reg_flag_N = false;
        reg_flag_H = false;
        reg_pc = 0;
    }
    else if (clk.read()) {
        reg_reg_wr = id_ex_reg_wr.read();
        reg_mem_wr = id_ex_mem_wr.read();
        reg_mem_rd = id_ex_mem_rd.read();
        reg_mem_to_reg = id_ex_mem_to_reg.read();
        reg_halt = id_ex_halt.read();
        reg_out_en = id_ex_out_en.read();
        reg_flags_wr = id_ex_flags_wr.read();
        reg_alu_result = comb_alu_result;
        reg_data2 = comb_data2_fwd;
        reg_rd = id_ex_rd.read();
        reg_valid = id_ex_valid.read();
        reg_flag_Z = comb_flag_Z;
        reg_flag_C = comb_flag_C;
        reg_flag_V = comb_flag_V;
        reg_flag_N = comb_flag_N;
        reg_flag_H = comb_flag_H;
        reg_pc = id_ex_valid.read() ? (sc_uint<ADDR_SIZE>)(id_ex_pc_plus1.read() - 1) : (sc_uint<ADDR_SIZE>)0;
    }

    ex_mem_reg_wr.write(reg_reg_wr);
    ex_mem_mem_wr.write(reg_mem_wr);
    ex_mem_mem_rd.write(reg_mem_rd);
    ex_mem_mem_to_reg.write(reg_mem_to_reg);
    ex_mem_halt.write(reg_halt);
    ex_mem_out_en.write(reg_out_en);
    ex_mem_flags_wr.write(reg_flags_wr);
    ex_mem_alu_result.write(reg_alu_result);
    ex_mem_data2.write(reg_data2);
    ex_mem_rd.write(reg_rd);
    ex_mem_valid.write(reg_valid);
    ex_mem_flag_Z.write(reg_flag_Z);
    ex_mem_flag_C.write(reg_flag_C);
    ex_mem_flag_V.write(reg_flag_V);
    ex_mem_flag_N.write(reg_flag_N);
    ex_mem_flag_H.write(reg_flag_H);
    ex_mem_pc.write(reg_pc);
}