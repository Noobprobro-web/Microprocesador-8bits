#pragma once
#include "programs.h"

// Fibonacci acumulador: LDA/STA siempre usan R1
// DM[0xC]=n1, DM[0xD]=n2
// Secuencia: 1,2,3,5,8,13,21,34,55,89,144,233 → halt overflow

inline Program make_fibonacci() {
    Program p;
    p.name = "FIBONACCI";
    p.instr_size = 11;
    p.data_size = 2;

    for (int i = 0; i < MEM_DEPTH; i++)
        p.instructions[i] = INSTR_R(OP_NOP, 0, 0);
    for (int i = 0; i < MEM_DEPTH; i++)
        p.data[i] = 0;

    // 0x0: R1 = n1
    p.instructions[0x0] = INSTR_J(OP_LDA, 0xC);
    // 0x1: R2 = n1 (copia)
    p.instructions[0x1] = INSTR_R(OP_MOV, R2, R1);
    // 0x2: R1 = n2
    p.instructions[0x2] = INSTR_J(OP_LDA, 0xD);
    // 0x3: n1 = viejo n2
    p.instructions[0x3] = INSTR_J(OP_STA, 0xC);
    // 0x4: R1 = n2 + viejo_n1 [setea flags V]
    p.instructions[0x4] = INSTR_R(OP_ADD, R1, R2);
    // 0x5: GAP — MOV R7,R1 (preserva resultado, 1 ciclo de distancia)
    p.instructions[0x5] = INSTR_R(OP_MOV, R7, R1);
    // 0x6: si overflow → HLT (1 gap → usa WB forwarding de flags de ADD)
    p.instructions[0x6] = INSTR_J(OP_JV, 0xA);
    // 0x7: n2 = nuevo fibonacci
    p.instructions[0x7] = INSTR_J(OP_STA, 0xD);
    // 0x8: OUT R1
    p.instructions[0x8] = INSTR_R(OP_OUT, R1, R1);
    // 0x9: bucle
    p.instructions[0x9] = INSTR_J(OP_JMP, 0x0);
    // 0xA: HLT
    p.instructions[0xA] = INSTR_R(OP_HLT, 0, 0);

    p.data[0xC] = 0;  // n1 = 0
    p.data[0xD] = 1;  // n2 = 1

    return p;
}

inline void print_fibonacci() {
    cout << "\n+------------------------------------------+" << endl;
    cout << "|          PROGRAMA: FIBONACCI             |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| Addr | Instruccion      | Comentario    |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| 0x0  | LDA [0xC]        | R1 = n1       |" << endl;
    cout << "| 0x1  | MOV R2, R1       | R2 = n1       |" << endl;
    cout << "| 0x2  | LDA [0xD]        | R1 = n2       |" << endl;
    cout << "| 0x3  | STA [0xC]        | n1 = viejo n2 |" << endl;
    cout << "| 0x4  | ADD R1, R2       | R1 = n2+n1    |" << endl;
    cout << "| 0x5  | MOV R7, R1       | gap + backup  |" << endl;
    cout << "| 0x6  | JV  0xA          | overflow->HLT |" << endl;
    cout << "| 0x7  | STA [0xD]        | n2 = nuevo    |" << endl;
    cout << "| 0x8  | OUT R1           | Mostrar       |" << endl;
    cout << "| 0x9  | JMP 0x0          | Bucle         |" << endl;
    cout << "| 0xA  | HLT              | Fin           |" << endl;
    cout << "+------+------------------+---------------+" << endl;
    cout << "| DM[0xC]=0 (n1)  DM[0xD]=1 (n2)         |" << endl;
    cout << "+------------------------------------------+" << endl;
}