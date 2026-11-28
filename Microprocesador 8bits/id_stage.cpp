#include "id_stage.h"
#include "alu.h"

void ID_Stage::decode() {

    sc_uint<WORD_SIZE> instr = if_id_instr.read();
    sc_uint<ADDR_SIZE> pc_p1 = if_id_pc_plus1.read();
    bool               valid = if_id_valid.read();

    sc_uint<4> op = DECODE_OP(instr);
    sc_uint<3> rd = DECODE_RD(instr);   // bits[3:2]
    sc_uint<3> rs = DECODE_RS(instr);   // bits[1:0]
    sc_uint<ADDR_SIZE> addr = DECODE_ADDR(instr); // bits[3:0] (ADDR_FIELD bits dynamically)

    comb_rd = rd;
    comb_rs1 = rd;   // default: rs1 = rd
    comb_rs2 = rs;   // default: rs2 = rs
    comb_imm = sign_ext4((sc_uint<4>)addr);
    comb_jump_addr = addr;
    comb_pc_plus1 = pc_p1;

    // Defaults
    comb_reg_wr = false; comb_mem_wr = false;
    comb_mem_rd = false; comb_mem_to_reg = false;
    comb_alu_src = false; comb_branch = false;
    comb_jump = false; comb_halt = false;
    comb_out_en = false; comb_flags_wr = false;
    comb_alu_op = ALU_NOP;
    comb_branch_type = 0;

    if (valid) {
        switch (op) {

        case OP_NOP:
            break;

        case OP_LDA:
            // ── ACUMULADOR: siempre carga en R1 ──────────
            comb_reg_wr = true;
            comb_mem_rd = true;
            comb_mem_to_reg = true;
            comb_alu_src = true;
            comb_alu_op = ALU_ADD;
            comb_rd = 1;      // destino = R1 siempre
            {
                bool is_indirect = ((addr >> (ADDR_FIELD - 1)) & 1) != 0;
                if (is_indirect) {
                    // Registro-Indirecto: R1 = DM[Rs]
                    comb_rs1 = addr & RD_MASK;      // puntero en Rs
                    comb_imm = 0;
                } else {
                    // Directo: R1 = DM[addr]
                    comb_rs1 = 0;      // R0=0
                    comb_imm = addr;   // direccion
                }
            }
            break;

        case OP_STA:
            // ── ACUMULADOR: siempre guarda desde R1 ──────
            comb_mem_wr = true;
            comb_alu_src = true;
            comb_alu_op = ALU_ADD;
            comb_rs2 = 1;         // R1 = dato a guardar
            {
                bool is_indirect = ((addr >> (ADDR_FIELD - 1)) & 1) != 0;
                if (is_indirect) {
                    // Registro-Indirecto: DM[Rs] = R1
                    comb_rs1 = addr & RD_MASK;      // puntero en Rs
                    comb_imm = 0;
                } else {
                    // Directo: DM[addr] = R1
                    comb_rs1 = 0;         // R0 para calculo de addr
                    comb_imm = addr;      // direccion
                }
            }
            break;

        case OP_MOV:
            comb_reg_wr = true;
            comb_alu_op = ALU_ADD;
            comb_rs1 = rs;         // fuente = rs
            comb_rs2 = 0;          // R0=0
            break;

        case OP_ADD:
            comb_reg_wr = true;
            comb_flags_wr = true;
            comb_alu_op = ALU_ADD;
            break;

        case OP_SUB:
            comb_reg_wr = true;
            comb_flags_wr = true;
            comb_alu_op = ALU_SUB;
            break;

        case OP_AND:
            comb_reg_wr = true;
            comb_flags_wr = true;
            comb_alu_op = ALU_AND;
            break;

        case OP_OR:
            comb_reg_wr = true;
            comb_flags_wr = true;
            comb_alu_op = ALU_OR;
            break;

        case OP_XOR:
            comb_reg_wr = true;
            comb_flags_wr = true;
            comb_alu_op = ALU_XOR;
            break;

        case OP_LDI:
            // ── LDI Rd, imm2 ─────────────────────────────
            // rd  = bits[3:2] (registro destino)
            // imm = bits[1:0] (inmediato 2-bit, valor 0-3)
            comb_reg_wr = true;
            comb_alu_src = true;
            comb_alu_op = ALU_ADD;
            comb_rd = rd;   // registro desde bits[3:2]
            comb_rs1 = 0;    // R0=0
            comb_imm = DECODE_RS(instr);   // inmediato desde bits[1:0] (o campo extendido RS_BITS)
            break;

        case OP_JMP:
            comb_jump = true;
            break;

        case OP_JZ:
            comb_branch = true;
            comb_branch_type = 0;    // JZ
            break;

        case OP_JC:
            comb_branch = true;
            comb_branch_type = 1;    // JC
            break;

        case OP_JV:
            comb_branch = true;
            comb_branch_type = 2;    // JV
            break;

        case OP_OUT:
            comb_out_en = true;
            comb_rs1 = rd;    // registro fuente = campo rd
            break;

        case OP_HLT:
            comb_halt = true;
            break;

        default:
            break;
        }
    }

    rf_rs1.write(comb_rs1);
    rf_rs2.write(comb_rs2);
    comb_data1 = rf_data1.read();
    comb_data2 = rf_data2.read();

    // ── Deteccion de Data Hazard (RAW) ────────────────
    comb_stall = false;
    comb_flush = false;

    if (valid && ex_reg_wr.read() && ex_rd.read() != 0) {
        bool need_rs1 = (comb_rs1 == ex_rd.read());
        bool need_rs2 = (comb_rs2 == ex_rd.read());
        if (ex_mem_rd.read() && (need_rs1 || need_rs2)) {
            comb_stall = true;
            comb_reg_wr = false; comb_mem_wr = false;
            comb_mem_rd = false; comb_flags_wr = false;
            comb_jump = false; comb_branch = false;
            comb_halt = false; comb_out_en = false;
        }
    }

    // ── Early Branch Resolution & Prediction Verification ──
    bool actual_taken = false;
    bool is_jump_or_branch = false;

    if (valid && !comb_stall) {
        if (comb_jump) {
            actual_taken = true;
            is_jump_or_branch = true;
        } else if (comb_branch) {
            is_jump_or_branch = true;

            // Forwarding de flags con prioridad a la etapa ID:
            // 1. EX comb fwd (ALU calculando flags en EX en este ciclo)
            // 2. MEM fwd (instruccion que escribe flags esta en MEM latch)
            // 3. WB fwd (instruccion que escribe flags esta en WB latch)
            // 4. FlagsRegister (ya persistidos)
            bool eff_Z, eff_C, eff_V;
            if (ex_flags_wr.read()) {
                eff_Z = ex_flag_Z_fwd.read();
                eff_C = ex_flag_C_fwd.read();
                eff_V = ex_flag_V_fwd.read();
            } else if (mem_flags_wr.read()) {
                eff_Z = mem_flag_Z_fwd.read();
                eff_C = mem_flag_C_fwd.read();
                eff_V = mem_flag_V_fwd.read();
            } else if (wb_flags_wr.read()) {
                eff_Z = wb_flag_Z_fwd.read();
                eff_C = wb_flag_C_fwd.read();
                eff_V = wb_flag_V_fwd.read();
            } else {
                eff_Z = flag_Z.read();
                eff_C = flag_C.read();
                eff_V = flag_V.read();
            }

            switch (comb_branch_type.to_uint()) {
                case 0: actual_taken = eff_Z; break; // JZ
                case 1: actual_taken = eff_C; break; // JC
                case 2: actual_taken = eff_V; break; // JV
                default: break;
            }
        }
    }

    // Verificar prediccion
    bool pred_taken_val = if_id_pred_taken.read();
    sc_uint<ADDR_SIZE> pred_target_val = if_id_pred_target.read();

    bool pc_load_val = false;
    sc_uint<ADDR_SIZE> pc_jump_addr_val = 0;
    bool pipeline_flush_val = false;

    if (is_jump_or_branch) {
        if (actual_taken != pred_taken_val) {
            // Error de prediccion!
            pc_load_val = true;
            pipeline_flush_val = true; // Limpiar IF/ID que contiene la instruccion incorrecta
            if (actual_taken) {
                // Debio saltar pero predijimos que no: ir al destino
                pc_jump_addr_val = comb_jump_addr;
            } else {
                // No debio saltar pero predijimos que si: volver a la secuencia normal (PC del branch + 1)
                pc_jump_addr_val = if_id_pc_plus1.read();
            }
        } else {
            // Prediccion correcta!
            pc_load_val = false;
            pipeline_flush_val = false;
        }
    }

    pc_load.write(pc_load_val);
    pc_jump_addr.write(pc_jump_addr_val);
    pipeline_flush.write(pipeline_flush_val);

    stall_out.write(comb_stall);
    flush_out.write(comb_flush);
}

void ID_Stage::latch() {

    if (reset.read()) {
        reg_reg_wr = false; reg_mem_wr = false;
        reg_mem_rd = false; reg_mem_to_reg = false;
        reg_alu_src = false; reg_branch = false;
        reg_jump = false; reg_halt = false;
        reg_out_en = false; reg_flags_wr = false;
        reg_branch_type = 0;
        reg_alu_op = ALU_NOP;
        reg_data1 = 0;     reg_data2 = 0;
        reg_imm = 0;     reg_rd = 0;
        reg_rs1 = 0;     reg_rs2 = 0;
        reg_pc_plus1 = 0;     reg_jump_addr = 0;
        reg_valid = false;
    }
    else if (clk.read()) {

        // JMP/Branch tomado en EX: insertar burbuja en ID/EX
        if (jump_flush.read()) {
            reg_reg_wr = false; reg_mem_wr = false;
            reg_mem_rd = false; reg_mem_to_reg = false;
            reg_alu_src = false; reg_branch = false;
            reg_jump = false; reg_halt = false;
            reg_out_en = false; reg_flags_wr = false;
            reg_branch_type = 0;   reg_alu_op = ALU_NOP;
            reg_data1 = 0;     reg_data2 = 0;
            reg_imm = 0;     reg_rd = 0;
            reg_rs1 = 0;     reg_rs2 = 0;
            reg_pc_plus1 = 0;     reg_jump_addr = 0;
            reg_valid = false;
        }
        else {
            reg_reg_wr = comb_reg_wr;
            reg_mem_wr = comb_mem_wr;
            reg_mem_rd = comb_mem_rd;
            reg_mem_to_reg = comb_mem_to_reg;
            reg_alu_src = comb_alu_src;
            reg_branch = comb_branch;
            reg_jump = comb_jump;
            reg_halt = comb_halt;
            reg_out_en = comb_out_en;
            reg_flags_wr = comb_flags_wr;
            reg_branch_type = comb_branch_type;
            reg_alu_op = comb_alu_op;
            reg_data1 = comb_data1;
            reg_data2 = comb_data2;
            reg_imm = comb_imm;
            reg_rd = comb_rd;
            reg_rs1 = comb_rs1;
            reg_rs2 = comb_rs2;
            reg_pc_plus1 = comb_pc_plus1;
            reg_jump_addr = comb_jump_addr;
            reg_valid = if_id_valid.read() && !comb_stall;
        }
    }

    id_ex_reg_wr.write(reg_reg_wr);
    id_ex_mem_wr.write(reg_mem_wr);
    id_ex_mem_rd.write(reg_mem_rd);
    id_ex_mem_to_reg.write(reg_mem_to_reg);
    id_ex_alu_src.write(reg_alu_src);
    id_ex_branch.write(reg_branch);
    id_ex_branch_type.write(reg_branch_type);
    id_ex_jump.write(reg_jump);
    id_ex_halt.write(reg_halt);
    id_ex_out_en.write(reg_out_en);
    id_ex_flags_wr.write(reg_flags_wr);
    id_ex_alu_op.write(reg_alu_op);
    id_ex_data1.write(reg_data1);
    id_ex_data2.write(reg_data2);
    id_ex_imm.write(reg_imm);
    id_ex_rd.write(reg_rd);
    id_ex_rs1.write(reg_rs1);
    id_ex_rs2.write(reg_rs2);
    id_ex_pc_plus1.write(reg_pc_plus1);
    id_ex_jump_addr.write(reg_jump_addr);
    id_ex_valid.write(reg_valid);
}