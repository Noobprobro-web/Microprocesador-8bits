#include <systemc.h>
#include "isa.h"

int sc_main(int argc, char* argv[]) {

    // Imprimir tabla ISA
    print_isa();

    cout << "\n=== TEST ENSAMBLADO ===" << endl;

    // ── Test 1: Tipo R — ADD R1, R2 ───────────────────
    sc_uint<8> instr = INSTR_R(OP_ADD, R1, R2);
    cout << "\nADD R1,R2 = 0x" << hex << instr.to_uint() << endl;
    cout << "  OP=" << dec << DECODE_OP(instr)
        << " RD=" << DECODE_RD(instr)
        << " RS=" << DECODE_RS(instr)
        << " (esperado OP=4 RD=1 RS=2)" << endl;

    // ── Test 2: Tipo R — SUB R3, R1 ───────────────────
    instr = INSTR_R(OP_SUB, R3, R1);
    cout << "\nSUB R3,R1 = 0x" << hex << instr.to_uint() << endl;
    cout << "  OP=" << dec << DECODE_OP(instr)
        << " RD=" << DECODE_RD(instr)
        << " RS=" << DECODE_RS(instr)
        << " (esperado OP=5 RD=3 RS=1)" << endl;

    // ── Test 3: Tipo I — LDI R1, 5 ────────────────────
    instr = INSTR_I(OP_LDI, R1, 1); // imm4 = 01 (2 bits)
    cout << "\nLDI R1,1 = 0x" << hex << instr.to_uint() << endl;
    cout << "  OP=" << dec << DECODE_OP(instr)
        << " RD=" << DECODE_RD(instr)
        << " IMM=" << DECODE_IMM4(instr)
        << " (esperado OP=9 RD=1 IMM=1)" << endl;

    // ── Test 4: Tipo J — JMP addr 5 ───────────────────
    instr = INSTR_J(OP_JMP, 5);
    cout << "\nJMP 5 = 0x" << hex << instr.to_uint() << endl;
    cout << "  OP=" << dec << DECODE_OP(instr)
        << " ADDR=" << DECODE_ADDR(instr)
        << " (esperado OP=10 ADDR=5)" << endl;

    // ── Test 5: Tipo J — JZ addr 0 ────────────────────
    instr = INSTR_J(OP_JZ, 0);
    cout << "\nJZ 0 = 0x" << hex << instr.to_uint() << endl;
    cout << "  OP=" << dec << DECODE_OP(instr)
        << " ADDR=" << DECODE_ADDR(instr)
        << " (esperado OP=11 ADDR=0)" << endl;

    // ── Test 6: HLT ───────────────────────────────────
    instr = INSTR_R(OP_HLT, 0, 0);
    cout << "\nHLT = 0x" << hex << instr.to_uint()
        << " (esperado 0xF0)" << endl;

    // ── Test 7: Sign extension ─────────────────────────
    cout << "\n=== TEST SIGN EXTENSION ===" << endl;
    sc_uint<4> pos = 0x3; // 0011 = +3
    sc_uint<4> neg = 0xD; // 1101 = -3 en complemento a 2
    cout << "sign_ext4(0x3) = " << dec << sign_ext4(pos).to_uint()
        << " (esperado 3)" << endl;
    cout << "sign_ext4(0xD) = " << dec << (int8_t)sign_ext4(neg).to_uint()
        << " (esperado -3)" << endl;

    // ── Test 8: Programa Fibonacci ensamblado ──────────
    cout << "\n=== PROGRAMA FIBONACCI (ensamblado) ===" << endl;
    // Mapa de memoria:
    //   Addr 0x0: LDA R1, [0xC]  -> carga n1
    //   Addr 0x1: LDA R2, [0xD]  -> carga n2
    //   Addr 0x2: ADD R1, R2     -> R1 = n1 + n2
    //   Addr 0x3: OUT R1         -> mostrar resultado
    //   Addr 0x4: MOV R3, R2     -> R3 = n2
    //   Addr 0x5: STA [0xC], R3  -> n1 = viejo n2
    //   Addr 0x6: STA [0xD], R1  -> n2 = nuevo resultado
    //   Addr 0x7: JV  0x8        -> si overflow, ir a HLT
    //   Addr 0x8: JMP 0x0        -> bucle
    //   Addr 0x9: HLT

    sc_uint<8> fib[] = {
        INSTR_J(OP_LDA, 0xC),   // 0x0
        INSTR_J(OP_LDA, 0xD),   // 0x1 — nota: LDA usa addr directa
        INSTR_R(OP_ADD, R1, R2),// 0x2
        INSTR_R(OP_OUT, R1, R1),// 0x3
        INSTR_R(OP_MOV, R3, R2),// 0x4
        INSTR_J(OP_STA, 0xC),   // 0x5
        INSTR_J(OP_STA, 0xD),   // 0x6
        INSTR_J(OP_JV,  0x9),   // 0x7
        INSTR_J(OP_JMP, 0x0),   // 0x8
        INSTR_R(OP_HLT, 0, 0)   // 0x9
    };

    const char* mnemos[] = {
        "LDA R1,[0xC]","LDA R2,[0xD]","ADD R1,R2",
        "OUT R1","MOV R3,R2","STA [0xC],R3",
        "STA [0xD],R1","JV 0x9","JMP 0x0","HLT"
    };

    for (int i = 0; i < 10; i++) {
        cout << "  [0x" << hex << i << "] = 0x"
            << hex << fib[i].to_uint()
            << "  ; " << mnemos[i] << endl;
    }

    // ── Test 9: Programa Semaforo ensamblado ───────────
    cout << "\n=== PROGRAMA SEMAFORO (ensamblado) ===" << endl;
    // R5 = contador de tiempo
    // R6 = estado (0=ROJO, 1=VERDE, 2=AMARILLO)
    // OUT muestra el estado actual
    sc_uint<8> semaforo[] = {
        INSTR_I(OP_LDI, R6, 0),    // estado = ROJO
        INSTR_R(OP_OUT, R6, R6),   // mostrar estado
        INSTR_I(OP_LDI, R5, 3),    // contador = 3 ciclos
        INSTR_R(OP_SUB, R5, R0),   // R5-- (R0=0, usa ALU)
        INSTR_J(OP_JZ,  0x6),      // si cero -> cambiar estado
        INSTR_J(OP_JMP, 0x3),      // bucle contador
        INSTR_R(OP_ADD, R6, R0),   // incrementar estado
        INSTR_J(OP_JMP, 0x1),      // volver a mostrar
        INSTR_R(OP_HLT, 0, 0)
    };

    const char* sem_mnemos[] = {
        "LDI R6,0 (ROJO)","OUT R6","LDI R5,3",
        "SUB R5,R0","JZ 0x6","JMP 0x3",
        "ADD R6,R0","JMP 0x1","HLT"
    };

    for (int i = 0; i < 9; i++) {
        cout << "  [0x" << hex << i << "] = 0x"
            << hex << semaforo[i].to_uint()
            << "  ; " << sem_mnemos[i] << endl;
    }

    cout << dec << "\n=== ISA OK ===" << endl;
    return 0;
}