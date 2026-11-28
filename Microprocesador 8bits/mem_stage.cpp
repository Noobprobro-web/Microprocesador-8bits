#include "mem_stage.h"

void MEM_Stage::access() {

    sc_uint<WORD_SIZE> addr = ex_mem_alu_result.read();
    sc_uint<WORD_SIZE> data = ex_mem_data2.read();
    bool               mem_wr = ex_mem_mem_wr.read();
    bool               mem_rd = ex_mem_mem_rd.read();

    // Conectar a Data Memory
    dm_addr.write(addr);
    dm_wr_data.write(data);
    dm_mem_wr.write(mem_wr);
    dm_mem_rd.write(mem_rd);

    // Forwarding: resultado disponible para EX en siguiente ciclo
    fwd_data.write(ex_mem_alu_result.read());
    fwd_rd.write(ex_mem_rd.read());
    fwd_reg_wr.write(ex_mem_reg_wr.read() && ex_mem_valid.read());
}

void MEM_Stage::latch() {

    if (reset.read()) {
        reg_reg_wr = false; reg_mem_to_reg = false;
        reg_halt = false; reg_flags_wr = false;
        reg_alu_result = 0;     reg_mem_data = 0;
        reg_rd = 0;     reg_valid = false;
        reg_flag_Z = false; reg_flag_C = false;
        reg_flag_V = false; reg_flag_N = false;
        reg_flag_H = false;
        reg_pc = 0;
    }
    else if (clk.read()) {
        reg_reg_wr = ex_mem_reg_wr.read();
        reg_mem_to_reg = ex_mem_mem_to_reg.read();
        reg_halt = ex_mem_halt.read();
        reg_flags_wr = ex_mem_flags_wr.read();
        reg_alu_result = ex_mem_alu_result.read();
        reg_mem_data = dm_rd_data.read(); // dato leido de memoria
        reg_rd = ex_mem_rd.read();
        reg_valid = ex_mem_valid.read();
        reg_flag_Z = ex_mem_flag_Z.read();
        reg_flag_C = ex_mem_flag_C.read();
        reg_flag_V = ex_mem_flag_V.read();
        reg_flag_N = ex_mem_flag_N.read();
        reg_flag_H = ex_mem_flag_H.read();
        reg_pc = ex_mem_pc.read();
    }

    mem_wb_reg_wr.write(reg_reg_wr);
    mem_wb_mem_to_reg.write(reg_mem_to_reg);
    mem_wb_halt.write(reg_halt);
    mem_wb_flags_wr.write(reg_flags_wr);
    mem_wb_alu_result.write(reg_alu_result);
    mem_wb_mem_data.write(reg_mem_data);
    mem_wb_rd.write(reg_rd);
    mem_wb_valid.write(reg_valid);
    mem_wb_flag_Z.write(reg_flag_Z);
    mem_wb_flag_C.write(reg_flag_C);
    mem_wb_flag_V.write(reg_flag_V);
    mem_wb_flag_N.write(reg_flag_N);
    mem_wb_flag_H.write(reg_flag_H);
    mem_wb_pc.write(reg_pc);
}