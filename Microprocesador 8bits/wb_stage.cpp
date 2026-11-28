#include "wb_stage.h"

void WB_Stage::writeback() {

    if (reset.read()) {
        rf_wr_data.write(0);
        rf_rd.write(0);
        rf_reg_wr.write(false);
        flags_wr.write(false);
        out_flag_Z.write(false); out_flag_C.write(false);
        out_flag_V.write(false); out_flag_N.write(false);
        out_flag_H.write(false);
        fwd_data.write(0);
        fwd_rd.write(0);
        fwd_reg_wr.write(false);
        halt.write(false);
        return;
    }

    bool   valid = mem_wb_valid.read();
    bool   reg_wr = mem_wb_reg_wr.read() && valid;
    bool   mem_to_reg = mem_wb_mem_to_reg.read();

    // Elegir dato: viene de memoria (LDA) o de ALU
    sc_uint<WORD_SIZE> wr_data = mem_to_reg
        ? mem_wb_mem_data.read()
        : mem_wb_alu_result.read();

    // ── Escribir en Register File ─────────────────────
    rf_wr_data.write(wr_data);
    rf_rd.write(mem_wb_rd.read());
    rf_reg_wr.write(reg_wr);

    // ── Actualizar Flags Register ─────────────────────
    bool fw = mem_wb_flags_wr.read() && valid;
    flags_wr.write(fw);
    out_flag_Z.write(mem_wb_flag_Z.read());
    out_flag_C.write(mem_wb_flag_C.read());
    out_flag_V.write(mem_wb_flag_V.read());
    out_flag_N.write(mem_wb_flag_N.read());
    out_flag_H.write(mem_wb_flag_H.read());

    // ── Forwarding hacia EX ───────────────────────────
    fwd_data.write(wr_data);
    fwd_rd.write(mem_wb_rd.read());
    fwd_reg_wr.write(reg_wr);

    // ── HALT ──────────────────────────────────────────
    halt.write(mem_wb_halt.read() && valid);
}