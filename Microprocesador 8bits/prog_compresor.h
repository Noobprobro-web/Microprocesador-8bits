#pragma once
#include "programs.h"

// Control histéresis del Compresor (8-bit):
// R2 = estado (0 = vaciando, 1 = llenando)
// DM[0] = presion sensor (0 a 180 PSI) - gestionado por servidor
// DM[1] = nivel del tanque (0 a 100%) - gestionado por servidor
// DM[2] = constante 100 (límite superior)
// DM[3] = constante 10 (límite inferior 10%)

inline Program make_compresor() {
    Program p;
    p.name = "COMPRESOR PSI";
    p.instr_size = 18;
    p.data_size = 4;

    for (int i = 0; i < MEM_DEPTH; i++)
        p.instructions[i] = INSTR_R(OP_NOP, 0, 0);
    for (int i = 0; i < MEM_DEPTH; i++)
        p.data[i] = 0;

    // 0x0: R1 = tank_fill (LDA [0x1])
    p.instructions[0x0] = INSTR_J(OP_LDA, 0x1);
    // 0x1: R3 = R1 (copiar tank_fill a R3)
    p.instructions[0x1] = INSTR_R(OP_MOV, R3, R1);
    // 0x2: R1 = 100 (LDA [0x2])
    p.instructions[0x2] = INSTR_J(OP_LDA, 0x2);
    // 0x3: R1 = 100 - tank_fill (SUB R1, R3)
    p.instructions[0x3] = INSTR_R(OP_SUB, R1, R3);
    // 0x4: gap (independent instruction to commit flags before JZ)
    p.instructions[0x4] = INSTR_R(OP_MOV, R5, R1);
    // 0x5: si Z (tank_fill == 100) -> apagar compresor en 0xC
    p.instructions[0x5] = INSTR_J(OP_JZ, 0xC);
    // 0x6: R1 = 10 (LDA [0x3])
    p.instructions[0x6] = INSTR_J(OP_LDA, 0x3);
    // 0x7: R1 = 10 - tank_fill (SUB R1, R3)
    p.instructions[0x7] = INSTR_R(OP_SUB, R1, R3);
    // 0x8: gap (independent instruction to commit flags before JC)
    p.instructions[0x8] = INSTR_R(OP_MOV, R5, R1);
    // 0x9: si C (tank_fill <= 10) -> encender compresor en 0xE
    p.instructions[0x9] = INSTR_J(OP_JC, 0xE);
    // 0xA: R1 = R2 (mantener estado anterior)
    p.instructions[0xA] = INSTR_R(OP_MOV, R1, R2);
    // 0xB: JMP a OUT en 0x10
    p.instructions[0xB] = INSTR_J(OP_JMP, 0x10);
    // 0xC: R2 = 0 (vaciando / OFF)
    p.instructions[0xC] = INSTR_I(OP_LDI, R2, 0);
    // 0xD: JMP a copiar estado en 0xA
    p.instructions[0xD] = INSTR_J(OP_JMP, 0xA);
    // 0xE: R2 = 1 (llenando / ON)
    p.instructions[0xE] = INSTR_I(OP_LDI, R2, 1);
    // 0xF: JMP a copiar estado en 0xA
    p.instructions[0xF] = INSTR_J(OP_JMP, 0xA);
    // 0x10: OUT R1 (0=OFF, 1=ON)
    p.instructions[0x10] = INSTR_R(OP_OUT, R1, R1);
    // 0x11: JMP a 0x0 (bucle principal)
    p.instructions[0x11] = INSTR_J(OP_JMP, 0x0);

    p.data[0x0] = 0;    // presion inicial
    p.data[0x1] = 0;    // tank_fill inicial
    p.data[0x2] = 100;  // limite tanque lleno
    p.data[0x3] = 10;   // limite tanque bajo (10%)

    return p;
}

inline void print_compresor() {
    cout << "\n+------------------------------------------+" << endl;
    cout << "|    PROGRAMA: CONTROL PSI COMPRESOR      |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| Addr | Instruccion      | Comentario    |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| 0x0  | LDA [0x1]        | R1 = tanque   |" << endl;
    cout << "| 0x1  | MOV R3,R1        | R3 = tanque   |" << endl;
    cout << "| 0x2  | LDA [0x2]        | R1 = 100      |" << endl;
    cout << "| 0x3  | SUB R1,R3        | 100 - tanque  |" << endl;
    cout << "| 0x4  | JZ  0xA          | lleno->OFF    |" << endl;
    cout << "| 0x5  | LDA [0x3]        | R1 = 10       |" << endl;
    cout << "| 0x6  | SUB R1,R3        | 10 - tanque   |" << endl;
    cout << "| 0x7  | JC  0xC          | <=10%->ON     |" << endl;
    cout << "| 0x8  | MOV R1,R2        | R1 = estado   |" << endl;
    cout << "| 0x9  | JMP 0xE          | -> OUT        |" << endl;
    cout << "| 0xA  | LDI R2,0         | R2 = 0        |" << endl;
    cout << "| 0xB  | JMP 0x8          | -> MOV+OUT    |" << endl;
    cout << "| 0xC  | LDI R2,1         | R2 = 1        |" << endl;
    cout << "| 0xD  | JMP 0x8          | -> MOV+OUT    |" << endl;
    cout << "| 0xE  | OUT R1           | 0=OFF 1=ON    |" << endl;
    cout << "| 0xF  | JMP 0x0          | Bucle         |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| DM[0]=presion DM[1]=tanque DM[2]=100 DM[3]=10|" << endl;
    cout << "+------------------------------------------+" << endl;
}