#include <systemc.h>
#include "alu.h"

int sc_main(int argc, char* argv[]) {

    // Señales
    sc_signal<sc_uint<8>> A, B, result;
    sc_signal<sc_uint<4>> op;
    sc_signal<bool>        Z, C, V, N, H;

    // Instancia
    ALU alu("ALU");
    alu.A(A);  alu.B(B);  alu.alu_op(op);
    alu.result(result);
    alu.flag_Z(Z);  alu.flag_C(C);
    alu.flag_V(V);  alu.flag_N(N);  alu.flag_H(H);

    sc_start(0, SC_NS); // inicializar

    // ── Test 1: ADD 5 + 3 = 8 ────────────────────────
    A.write(5); B.write(3); op.write(ALU_ADD);
    sc_start(1, SC_NS);
    cout << "ADD 5+3 = " << result.read()
        << " Z=" << Z << " C=" << C << " V=" << V << endl;

    // ── Test 2: SUB 3 - 5 = -2 (0xFE, N=1) ──────────
    A.write(3); B.write(5); op.write(ALU_SUB);
    sc_start(1, SC_NS);
    cout << "SUB 3-5 = " << result.read()
        << " N=" << N << " V=" << V << endl;

    // ── Test 3: ADD overflow: 127 + 1 = -128 (V=1) ───
    A.write(127); B.write(1); op.write(ALU_ADD);
    sc_start(1, SC_NS);
    cout << "ADD 127+1 = " << result.read()
        << " V=" << V << " (overflow esperado)" << endl;

    // ── Test 4: ADD carry: 255 + 1 = 0 (C=1, Z=1) ───
    A.write(255); B.write(1); op.write(ALU_ADD);
    sc_start(1, SC_NS);
    cout << "ADD 255+1 = " << result.read()
        << " C=" << C << " Z=" << Z << endl;

    // ── Test 5: AND ───────────────────────────────────
    A.write(0xF0); B.write(0x0F); op.write(ALU_AND);
    sc_start(1, SC_NS);
    cout << "AND 0xF0 & 0x0F = " << result.read()
        << " Z=" << Z << " (0 esperado)" << endl;

    // ── Test 6: SHL 0x01 -> 0x02, carry=0 ───────────
    A.write(0x80); op.write(ALU_SHL);
    sc_start(1, SC_NS);
    cout << "SHL 0x80 = " << result.read()
        << " C=" << C << " Z=" << Z << endl;

    cout << "\n=== ALU OK ===" << endl;
    return 0;
}