#pragma once
#include "programs.h"

// Programa de Multitarea Cooperativa: Semaforo + Compresor (16 bits)
// Ejecuta ambos procesos simultáneamente en un único loop cooperativo.
//
// Registros:
//   R2 = Estado del Semáforo (0=Rojo, 1=Verde, 2=Verde+Amarillo)
//   R3 = Contador de ticks del Semáforo
//   R4 = Estado del Compresor (0=OFF, 1=ON)
//   R5 = Temporal: backup de tank_fill
//
// Memoria de Datos:
//   DM[0] = Presión PSI (gestionado por servidor)
//   DM[1] = Nivel del tanque 0-100% (gestionado por servidor)
//   DM[2] = Constante 100 (límite superior)
//   DM[3] = Constante 10 (límite inferior 10%)
//   DM[4] = Estado lógico del compresor (escrito por CPU para servidor)
//   DM[5] = Estado lógico del semáforo (escrito por CPU para web)

inline Program make_semaforo_compresor() {
    Program p;
    p.name = "AMBOS";
    p.instr_size = 39;
    p.data_size = 6;

    for (int i = 0; i < MEM_DEPTH; i++)
        p.instructions[i] = INSTR_R(OP_NOP, 0, 0);
    for (int i = 0; i < MEM_DEPTH; i++)
        p.data[i] = 0;

    // === INICIALIZACION ===
    // 0x00: R2 = 0 (Semáforo = ROJO)
    p.instructions[0x00] = INSTR_I(OP_LDI, R2, 0);
    // 0x01: R3 = 4 (Countdown del semáforo)
    p.instructions[0x01] = INSTR_I(OP_LDI, R3, 4);
    // 0x02: R4 = 1 (Compresor = ON, iniciar llenando)
    p.instructions[0x02] = INSTR_I(OP_LDI, R4, 1);

    // === BLOQUE SEMAFORO: 1 tick de countdown ===
    // 0x03: R1 = 1
    p.instructions[0x03] = INSTR_I(OP_LDI, R1, 1);
    // 0x04: R3 = R3 - 1 (decrementar contador)
    p.instructions[0x04] = INSTR_R(OP_SUB, R3, R1);
    // 0x05: gap (independent instruction to commit flags before JZ)
    p.instructions[0x05] = INSTR_R(OP_MOV, R6, R3);
    // 0x06: si Z (countdown == 0) -> transición en 0x09
    p.instructions[0x06] = INSTR_J(OP_JZ, 0x09);
    // 0x07: sino -> saltar a guardar semáforo en 0x12
    p.instructions[0x07] = INSTR_J(OP_JMP, 0x12);

    // === TRANSICION DEL SEMAFORO ===
    // 0x09: R3 = 4 (reiniciar countdown)
    p.instructions[0x09] = INSTR_I(OP_LDI, R3, 4);
    // 0x0A: R1 = 1
    p.instructions[0x0A] = INSTR_I(OP_LDI, R1, 1);
    // 0x0B: R2 = R2 + 1 (avanzar estado)
    p.instructions[0x0B] = INSTR_R(OP_ADD, R2, R1);
    // 0x0C: R1 = 3
    p.instructions[0x0C] = INSTR_I(OP_LDI, R1, 3);
    // 0x0D: R1 = 3 - R2 (Z=1 si R2==3)
    p.instructions[0x0D] = INSTR_R(OP_SUB, R1, R2);
    // 0x0E: gap (independent instruction to commit flags before JZ)
    p.instructions[0x0E] = INSTR_R(OP_MOV, R6, R1);
    // 0x0F: si Z (R2==3) -> resetear a 0 en 0x11
    p.instructions[0x0F] = INSTR_J(OP_JZ, 0x11);
    // 0x10: sino -> guardar estado en 0x12
    p.instructions[0x10] = INSTR_J(OP_JMP, 0x12);
    // 0x11: R2 = 0 (resetear a ROJO)
    p.instructions[0x11] = INSTR_I(OP_LDI, R2, 0);

    // === GUARDAR ESTADO SEMAFORO ===
    // 0x12: R1 = R2 (copiar estado semáforo a R1 para STA)
    p.instructions[0x12] = INSTR_R(OP_MOV, R1, R2);
    // 0x13: STA [0x5] (DM[5] = estado semáforo)
    p.instructions[0x13] = INSTR_J(OP_STA, 0x5);

    // === BLOQUE COMPRESOR: histéresis 10%-100% ===
    // 0x14: R1 = tank_fill (LDA [0x1])
    p.instructions[0x14] = INSTR_J(OP_LDA, 0x1);
    // 0x15: R5 = R1 (backup tank_fill)
    p.instructions[0x15] = INSTR_R(OP_MOV, R5, R1);
    // 0x16: R1 = 100 (LDA [0x2])
    p.instructions[0x16] = INSTR_J(OP_LDA, 0x2);
    // 0x17: R1 = 100 - tank_fill
    p.instructions[0x17] = INSTR_R(OP_SUB, R1, R5);
    // 0x18: gap (independent instruction to commit flags before JZ)
    p.instructions[0x18] = INSTR_R(OP_MOV, R6, R1);
    // 0x19: si Z (tanque lleno 100%) -> apagar en 0x20
    p.instructions[0x19] = INSTR_J(OP_JZ, 0x20);
    // 0x1A: R1 = 10
    p.instructions[0x1A] = INSTR_I(OP_LDI, R1, 10);
    // 0x1B: R1 = 10 - tank_fill
    p.instructions[0x1B] = INSTR_R(OP_SUB, R1, R5);
    // 0x1C: gap (independent instruction to commit flags before JC)
    p.instructions[0x1C] = INSTR_R(OP_MOV, R6, R1);
    // 0x1D: si C (tank <= 10%) -> encender en 0x22
    p.instructions[0x1D] = INSTR_J(OP_JC, 0x22);
    // 0x1E: R1 = R4 (mantener estado actual)
    p.instructions[0x1E] = INSTR_R(OP_MOV, R1, R4);
    // 0x1F: JMP a guardar+OUT en 0x24
    p.instructions[0x1F] = INSTR_J(OP_JMP, 0x24);
    // 0x20: R4 = 0 (OFF)
    p.instructions[0x20] = INSTR_I(OP_LDI, R4, 0);
    // 0x21: JMP a copiar en 0x1E
    p.instructions[0x21] = INSTR_J(OP_JMP, 0x1E);
    // 0x22: R4 = 1 (ON)
    p.instructions[0x22] = INSTR_I(OP_LDI, R4, 1);
    // 0x23: JMP a copiar en 0x1E
    p.instructions[0x23] = INSTR_J(OP_JMP, 0x1E);

    // === GUARDAR COMPRESOR & OUTPUT ===
    // 0x24: STA [0x4] (DM[4] = R1 = estado compresor)
    p.instructions[0x24] = INSTR_J(OP_STA, 0x4);
    // 0x25: OUT R4 (enviar estado compresor al bus)
    p.instructions[0x25] = INSTR_R(OP_OUT, R4, R4);
    // 0x26: JMP a 0x03 (loop cooperativo)
    p.instructions[0x26] = INSTR_J(OP_JMP, 0x03);

    // Data iniciales
    p.data[0x0] = 0;    // presion inicial
    p.data[0x1] = 0;    // tank_fill inicial
    p.data[0x2] = 100;  // limite superior (100%)
    p.data[0x3] = 10;   // limite inferior (10%)
    p.data[0x4] = 1;    // estado compresor inicial (ON)
    p.data[0x5] = 0;    // estado semáforo inicial (ROJO)

    return p;
}
