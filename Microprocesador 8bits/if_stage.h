#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

// ═══════════════════════════════════════════════════
// ETAPA IF — Instruction Fetch
// Responsabilidades:
//   1. Usar PC para leer instruccion de I-Cache
//   2. Pasar instruccion + PC+1 al registro IF/ID
//   3. Detectar stall y flush (burbujas del pipeline)
// ═══════════════════════════════════════════════════

// Registro pipeline entre IF e ID
struct IF_ID_Reg {
    sc_uint<WORD_SIZE> instruction; // Instruccion leida
    sc_uint<ADDR_SIZE> pc_plus1;    // PC + 1 (para ID)
    bool               valid;       // false = burbuja/NOP
};

SC_MODULE(IF_Stage) {

    // ── Entradas ──────────────────────────────────────
    sc_in<bool>               clk;
    sc_in<bool>               reset;

    // Desde PC
    sc_in<sc_uint<ADDR_SIZE>> pc_out;    // Direccion actual
    sc_in<sc_uint<ADDR_SIZE>> pc_next;   // PC + 1

    // Desde I-Cache (lectura combinacional)
    sc_in<sc_uint<WORD_SIZE>> instr_in;  // Instruccion leida

    // Control del pipeline
    sc_in<bool>               stall;     // Congelar IF
    sc_in<bool>               flush;     // Insertar burbuja (salto)

    // ── Salidas al registro IF/ID ──────────────────────
    sc_out<sc_uint<WORD_SIZE>> if_id_instr;    // Instruccion
    sc_out<sc_uint<ADDR_SIZE>> if_id_pc_plus1; // PC+1
    sc_out<bool>               if_id_valid;    // Valida o burbuja
    sc_out<bool>               if_id_pred_taken;
    sc_out<sc_uint<ADDR_SIZE>> if_id_pred_target;

    // ── Salida hacia PC (direccion a buscar) ───────────
    sc_out<sc_uint<ADDR_SIZE>> fetch_addr;     // = pc_out

    // ── Salidas de prediccion combinacionales ──────────
    sc_out<bool>               pred_taken;
    sc_out<sc_uint<ADDR_SIZE>> pred_target;

    SC_CTOR(IF_Stage) {
        // Lectura combinacional: conecta PC a I-Cache
        SC_METHOD(fetch);
        sensitive << pc_out << instr_in;

        // Registro sincrono: captura en flanco de subida
        SC_METHOD(latch);
        sensitive << clk.pos() << reset;
    }

    void fetch();
    void latch();

private:
    // Registro interno IF/ID
    sc_uint<WORD_SIZE> reg_instr;
    sc_uint<ADDR_SIZE> reg_pc_plus1;
    bool               reg_valid;
    bool               reg_pred_taken;
    sc_uint<ADDR_SIZE> reg_pred_target;
};