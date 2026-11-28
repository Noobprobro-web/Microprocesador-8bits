#pragma once
#include "programs.h"

// Semaforo 3 estados: ROJO(0) -> VERDE(1) -> VERDE+AMARILLO(2) -> ROJO(0)
// Cada estado dura 4 ciclos de conteo (20 ticks del loop), luego pasa al siguiente
// R2 = estado actual (preservado en loop)
// R3 = contador

inline Program make_semaforo() {
    Program p;
    p.name = "SEMAFORO";
    p.instr_size = 20;
    p.data_size = 2;

    for (int i = 0; i < MEM_DEPTH; i++)
        p.instructions[i] = INSTR_R(OP_NOP, 0, 0);
    for (int i = 0; i < MEM_DEPTH; i++)
        p.data[i] = 0;

    // 0x0: R2 = 0 (punto de entrada para reiniciar a ROJO)
    p.instructions[0x0] = INSTR_I(OP_LDI, R2, 0);
    // 0x1: R1 = R2
    p.instructions[0x1] = INSTR_R(OP_MOV, R1, R2);
    // 0x2: STA [0x0] (guardar estado actual)
    p.instructions[0x2] = INSTR_J(OP_STA, 0x0);
    // 0x3: OUT R2 (mostrar estado)
    p.instructions[0x3] = INSTR_R(OP_OUT, R2, R2);
    // 0x4: LDA [0x1] (cargar duracion = 4 desde DM[1])
    p.instructions[0x4] = INSTR_J(OP_LDA, 0x1);
    // 0x5: R3 = R1 (contador = 4)
    p.instructions[0x5] = INSTR_R(OP_MOV, R3, R1);

    // Countdown loop:
    // 0x6: R1 = 1
    p.instructions[0x6] = INSTR_I(OP_LDI, R1, 1);
    // 0x7: R3 = R3 - R1 (R3--)
    p.instructions[0x7] = INSTR_R(OP_SUB, R3, R1);
    // 0x8: gap
    p.instructions[0x8] = INSTR_R(OP_MOV, R1, R3);
    // 0x9: si Z (R3 == 0) -> saltar a transicion (0xB)
    p.instructions[0x9] = INSTR_J(OP_JZ, 0xB);
    // 0xA: volver al countdown
    p.instructions[0xA] = INSTR_J(OP_JMP, 0x6);

    // Transition logic:
    // 0xB: R1 = estado (cargar de DM[0])
    p.instructions[0xB] = INSTR_J(OP_LDA, 0x0);
    // 0xC: R2 = R1
    p.instructions[0xC] = INSTR_R(OP_MOV, R2, R1);
    // 0xD: R1 = 1
    p.instructions[0xD] = INSTR_I(OP_LDI, R1, 1);
    // 0xE: R2 = R2 + R1 (incrementar estado)
    p.instructions[0xE] = INSTR_R(OP_ADD, R2, R1);
    // 0xF: R3 = 3
    p.instructions[0xF] = INSTR_I(OP_LDI, R3, 3);
    // 0x10: R3 = R3 - R2 (setea Z si R2 == 3)
    p.instructions[0x10] = INSTR_R(OP_SUB, R3, R2);
    // 0x11: gap
    p.instructions[0x11] = INSTR_R(OP_MOV, R1, R3);
    // 0x12: si Z -> saltar a poner R2 = 0
    p.instructions[0x12] = INSTR_J(OP_JZ, 0x0);
    // 0x13: si no Z -> saltar a guardar y reiniciar countdown
    p.instructions[0x13] = INSTR_J(OP_JMP, 0x1);

    p.data[0x0] = 0;  // estado inicial = ROJO
    p.data[0x1] = 4;  // duracion constante = 4

    return p;
}

inline void print_semaforo() {
    cout << "\n+------------------------------------------+" << endl;
    cout << "|          PROGRAMA: SEMAFORO              |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| Addr | Instruccion      | Comentario    |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| 0x0  | LDI R2,0         | R2 = 0 (ROJO) |" << endl;
    cout << "| 0x1  | MOV R1,R2        | R1 = R2       |" << endl;
    cout << "| 0x2  | STA [0x0]        | Guardar estado|" << endl;
    cout << "| 0x3  | OUT R2           | Mostrar       |" << endl;
    cout << "| 0x4  | LDA [0x1]        | R1 = 4 (DM[1])|" << endl;
    cout << "| 0x5  | MOV R3,R1        | R3 = contador |" << endl;
    cout << "| 0x6  | LDI R1,1         | R1 = 1        |" << endl;
    cout << "| 0x7  | SUB R3,R1        | R3--          |" << endl;
    cout << "| 0x8  | MOV R1,R3        | gap           |" << endl;
    cout << "| 0x9  | JZ  0xB          | cambiar est.  |" << endl;
    cout << "| 0xA  | JMP 0x6          | Loop countdown|" << endl;
    cout << "| 0xB  | LDA [0x0]        | R1 = estado   |" << endl;
    cout << "| 0xC  | MOV R2,R1        | R2 = estado   |" << endl;
    cout << "| 0xD  | LDI R1,1         | R1 = 1        |" << endl;
    cout << "| 0xE  | ADD R2,R1        | R2 = R2 + 1   |" << endl;
    cout << "| 0xF  | LDI R3,3         | R3 = 3        |" << endl;
    cout << "| 0x10 | SUB R3,R2        | 3 - R2        |" << endl;
    cout << "| 0x11 | MOV R1,R3        | gap           |" << endl;
    cout << "| 0x12 | JZ  0x0          | si 3 -> ROJO  |" << endl;
    cout << "| 0x13 | JMP 0x1          | -> STA        |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| OUT: 0=ROJO, 1=VERDE, 2=VERDE+AMARILLO   |" << endl;
    cout << "+------------------------------------------+" << endl;
}