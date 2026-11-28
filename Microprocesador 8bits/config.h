#pragma once

// ═══════════════════════════════════════════════════════
// CONFIGURACION DEL MICROPROCESADOR
// Cambia WORD_SIZE a 4, 8 o 16 para reconfigurar
// Todas las constantes derivadas se calculan automaticamente
// ═══════════════════════════════════════════════════════

// ── Parametro principal ──────────────────────────────
#define WORD_SIZE   16          // Ancho de palabra: 4, 8 o 16


// ── Constantes derivadas ─────────────────────────────
#define ADDR_SIZE   WORD_SIZE  // Ancho de direccion = WORD_SIZE
#define MEM_DEPTH   (1 << ADDR_SIZE)   // Profundidad de memoria (2^ADDR_SIZE)
#define REG_COUNT   8          // Cantidad de registros (R0-R7)

// Bits utiles para la ALU y flags
#define ALU_WIDTH   (WORD_SIZE + 1)    // Ancho extendido para carry
#define SIGN_BIT    (WORD_SIZE - 1)    // Indice del bit de signo
#define CARRY_BIT   WORD_SIZE          // Indice del bit de carry en resultado extendido
#define HALF_BIT    (WORD_SIZE / 2)    // Bit para half-carry (nibble boundary)

// Mascaras
#define WORD_MASK   ((1 << WORD_SIZE) - 1)  // Mascara de palabra completa
#define SIGN_MASK   (1 << SIGN_BIT)         // Mascara del bit de signo

// ── Formato de instruccion ───────────────────────────
// Para 8 bits: [7:4] OpCode | [3:2] Rd | [1:0] Rs
// OpCode siempre 4 bits, el resto se divide segun WORD_SIZE
#define OPCODE_BITS  4
#define RD_BITS      ((WORD_SIZE - OPCODE_BITS) / 2)   // Bits para Rd
#define RS_BITS      ((WORD_SIZE - OPCODE_BITS) - RD_BITS) // Bits para Rs
#define ADDR_FIELD   (WORD_SIZE - OPCODE_BITS)          // Bits para direccion J-type
#define IMM_FIELD    RS_BITS                            // Bits para inmediato I-type

// Mascaras de decodificacion derivadas
#define RD_MASK      ((1 << RD_BITS) - 1)
#define RS_MASK      ((1 << RS_BITS) - 1)
#define ADDR_MASK    ((1 << ADDR_FIELD) - 1)
