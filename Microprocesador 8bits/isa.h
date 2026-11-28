#pragma once
#include <systemc.h>
#include "config.h"

// ═══════════════════════════════════════════════════════
// FORMATO DE INSTRUCCION — 8 bits
//
// Tipo R (registro-registro):
//  [7:4] OpCode | [3:2] Rd | [1:0] Rs
//
// Tipo I (inmediato):
//  [7:4] OpCode | [3:2] Rd | [1:0] Imm (sign-ext a 8 bits)
//
// Tipo J (salto):
//  [7:4] OpCode | [3:0] Addr (direccion destino)
//
// ═══════════════════════════════════════════════════════

// ── OpCodes (4 bits) ──────────────────────────────────
#define OP_NOP  0x0   // 0000 No operacion
#define OP_LDA  0x1   // 0001 Rd = DM[addr]
#define OP_STA  0x2   // 0010 DM[addr] = Rs
#define OP_MOV  0x3   // 0011 Rd = Rs
#define OP_ADD  0x4   // 0100 Rd = Rd + Rs
#define OP_SUB  0x5   // 0101 Rd = Rd - Rs
#define OP_AND  0x6   // 0110 Rd = Rd & Rs
#define OP_OR   0x7   // 0111 Rd = Rd | Rs
#define OP_XOR  0x8   // 1000 Rd = Rd ^ Rs
#define OP_LDI  0x9   // 1001 Rd = Imm (inmediato 4 bits)
#define OP_JMP  0xA   // 1010 PC = Addr (salto absoluto)
#define OP_JZ   0xB   // 1011 if Z==1: PC = Addr
#define OP_JC   0xC   // 1100 if C==1: PC = Addr
#define OP_JV   0xD   // 1101 if V==1: PC = Addr
#define OP_OUT  0xE   // 1110 BUS_OUT = Rs
#define OP_HLT  0xF   // 1111 Detener simulacion

// ── Indices de registros ──────────────────────────────
#define R0  0   // Hardwired a 0
#define R1  1   // Uso general
#define R2  2   // Uso general
#define R3  3   // Uso general
#define R4  4   // Uso general
#define R5  5   // Uso general / contador semaforo
#define R6  6   // Uso general / umbral compresor
#define R7  7   // Uso general / acumulador temporal

// ── Macros para construir instrucciones ───────────────
// Tipo R:  ensambla opcode + rd + rs en WORD_SIZE bits
#define INSTR_R(op, rd, rs) \
    (sc_uint<WORD_SIZE>)(((op) << (WORD_SIZE - OPCODE_BITS)) | ((rd) << RS_BITS) | (rs))

// Tipo I:  ensambla opcode + rd + imm en WORD_SIZE bits
#define INSTR_I(op, rd, imm) \
    (sc_uint<WORD_SIZE>)(((op) << (WORD_SIZE - OPCODE_BITS)) | ((rd) << RS_BITS) | ((imm) & RS_MASK))

// Tipo J:  ensambla opcode + addr en WORD_SIZE bits
#define INSTR_J(op, addr) \
    (sc_uint<WORD_SIZE>)(((op) << (WORD_SIZE - OPCODE_BITS)) | ((addr) & ADDR_MASK))

// ── Macros de decodificacion ──────────────────────────
#define DECODE_OP(instr)   (((instr) >> (WORD_SIZE - OPCODE_BITS)) & 0xF)
#define DECODE_RD(instr)   (((instr) >> RS_BITS) & RD_MASK)
#define DECODE_RS(instr)   ((instr) & RS_MASK)
#define DECODE_IMM4(instr) ((instr) & ADDR_MASK)
#define DECODE_ADDR(instr) ((instr) & ADDR_MASK)

// ── Extension de signo: 4 bits -> WORD_SIZE bits ─────
inline sc_uint<WORD_SIZE> sign_ext4(sc_uint<4> imm4) {
    if (imm4[3]) {
        sc_uint<WORD_SIZE> result = imm4;
        for (int i = 4; i < WORD_SIZE; i++)
            result[i] = 1;
        return result;
    }
    return (sc_uint<WORD_SIZE>)imm4;
}

// ── Senales de control generadas por Control Unit ─────
// Estas estructuras viajan por los registros del pipeline
struct ControlSignals {
    bool reg_wr;     // Escribir en Register File
    bool mem_wr;     // Escribir en Data Memory
    bool mem_rd;     // Leer de Data Memory
    bool mem_to_reg; // WB: resultado viene de memoria (LDA)
    bool alu_src;    // EX: operando B viene de inmediato
    bool branch;     // Es instruccion de salto condicional
    bool jump;       // Es salto incondicional (JMP)
    bool halt;       // HLT: detener simulacion
    bool out_en;     // OUT: habilitar salida al bus externo
    bool flags_wr;   // Actualizar Flags Register
    sc_uint<4> alu_op; // Operacion de la ALU
};

// ── Tabla ISA completa (para referencia y debug) ──────
inline void print_isa() {
    cout << "\n+------------------------------------------+" << endl;
    cout << "|      ISA -- Microprocesador 8-bit        |" << endl;
    cout << "+--------+--------+--------+--------------+" << endl;
    cout << "| OpCode | Mnemo  | Tipo   | Operacion    |" << endl;
    cout << "+--------+--------+--------+--------------+" << endl;
    cout << "| 0000   | NOP    |  -     | No op        |" << endl;
    cout << "| 0001   | LDA    |  I/J   | Rd=DM[addr]  |" << endl;
    cout << "| 0010   | STA    |  I/J   | DM[addr]=Rs  |" << endl;
    cout << "| 0011   | MOV    |  R     | Rd=Rs        |" << endl;
    cout << "| 0100   | ADD    |  R     | Rd=Rd+Rs     |" << endl;
    cout << "| 0101   | SUB    |  R     | Rd=Rd-Rs     |" << endl;
    cout << "| 0110   | AND    |  R     | Rd=Rd&Rs     |" << endl;
    cout << "| 0111   | OR     |  R     | Rd=Rd|Rs     |" << endl;
    cout << "| 1000   | XOR    |  R     | Rd=Rd^Rs     |" << endl;
    cout << "| 1001   | LDI    |  I     | Rd=Imm4      |" << endl;
    cout << "| 1010   | JMP    |  J     | PC=Addr      |" << endl;
    cout << "| 1011   | JZ     |  J     | if Z: PC=A   |" << endl;
    cout << "| 1100   | JC     |  J     | if C: PC=A   |" << endl;
    cout << "| 1101   | JV     |  J     | if V: PC=A   |" << endl;
    cout << "| 1110   | OUT    |  R     | OUT=Rs       |" << endl;
    cout << "| 1111   | HLT    |  -     | Detener      |" << endl;
    cout << "+--------+--------+--------+--------------+" << endl;
}