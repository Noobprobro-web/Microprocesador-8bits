#include "if_stage.h"

void IF_Stage::fetch() {
    // Direccion que se envia a la I-Cache = PC actual
    fetch_addr.write(pc_out.read());

    sc_uint<WORD_SIZE> inst = instr_in.read();
    sc_uint<4> op = inst.range(WORD_SIZE - 1, WORD_SIZE - 4);
    sc_uint<ADDR_SIZE> addr = inst & ADDR_MASK;

    bool is_branch = (op == OP_JZ || op == OP_JC || op == OP_JV);
    bool is_jmp = (op == OP_JMP);

    bool taken = false;
    sc_uint<ADDR_SIZE> target = 0;

    if (is_jmp) {
        taken = true;
        target = addr;
    } else if (is_branch) {
        target = addr;
        sc_uint<ADDR_SIZE> current_pc = pc_out.read();
        if (target < current_pc) {
            taken = true;
        }
    }

    pred_taken.write(taken);
    pred_target.write(target);
}

void IF_Stage::latch() {

    if (reset.read()) {
        // Reset: limpiar registro IF/ID
        reg_instr = INSTR_R(OP_NOP, 0, 0);
        reg_pc_plus1 = 0;
        reg_valid = false;
        reg_pred_taken = false;
        reg_pred_target = 0;

        if_id_instr.write(reg_instr);
        if_id_pc_plus1.write(reg_pc_plus1);
        if_id_valid.write(reg_valid);
        if_id_pred_taken.write(reg_pred_taken);
        if_id_pred_target.write(reg_pred_target);
        return;
    }

    if (clk.read()) {

        if (flush.read()) {
            // Salto detectado: insertar burbuja (NOP invalido)
            reg_instr = INSTR_R(OP_NOP, 0, 0);
            reg_pc_plus1 = 0;
            reg_valid = false;
            reg_pred_taken = false;
            reg_pred_target = 0;
        }
        else if (!stall.read()) {
            // Operacion normal: capturar instruccion y su prediccion
            reg_instr = instr_in.read();
            reg_pc_plus1 = pc_next.read();
            reg_valid = true;
            reg_pred_taken = pred_taken.read();
            reg_pred_target = pred_target.read();
        }
        // Si stall=1 y flush=0: no hacer nada (congelar)

        if_id_instr.write(reg_instr);
        if_id_pc_plus1.write(reg_pc_plus1);
        if_id_valid.write(reg_valid);
        if_id_pred_taken.write(reg_pred_taken);
        if_id_pred_target.write(reg_pred_target);
    }
}