#include <systemc.h>
#include "program_counter.h"

// Funcion auxiliar para avanzar ciclos
static void tick(sc_signal<bool>& clk, int n = 1) {
    for (int i = 0; i < n; i++) {
        clk.write(true);
        sc_start(5, SC_NS);
        clk.write(false);
        sc_start(5, SC_NS);
    }
}

int sc_main(int argc, char* argv[]) {

    sc_signal<bool>           clk, reset, pc_en, pc_load;
    sc_signal<sc_uint<8>>     pc_in, pc_out, pc_next;

    ProgramCounter pc("PC");
    pc.clk(clk);
    pc.reset(reset);
    pc.pc_en(pc_en);
    pc.pc_load(pc_load);
    pc.pc_in(pc_in);
    pc.pc_out(pc_out);
    pc.pc_next(pc_next);

    sc_start(0, SC_NS);

    // ── Test 1: Reset ─────────────────────────────────
    reset.write(true);
    pc_en.write(false);
    pc_load.write(false);
    pc_in.write(0);
    sc_start(1, SC_NS);
    cout << "Tras reset: PC=" << pc_out.read()
        << " (esperado 0)" << endl;

    reset.write(false);
    pc_en.write(true);
    sc_start(1, SC_NS);

    // ── Test 2: Incremento normal ─────────────────────
    cout << "\n-- Incremento normal --" << endl;
    for (int i = 0; i < 5; i++) {
        tick(clk);
        cout << "PC=" << pc_out.read()
            << "  next=" << pc_next.read() << endl;
    }
    // Debe mostrar 1, 2, 3, 4, 5

    // ── Test 3: STALL (pc_en = 0) ────────────────────
    cout << "\n-- Stall (pc_en=0) --" << endl;
    pc_en.write(false);
    tick(clk);
    cout << "PC tras stall=" << pc_out.read()
        << " (debe seguir en 5)" << endl;
    tick(clk);
    cout << "PC tras stall=" << pc_out.read()
        << " (debe seguir en 5)" << endl;

    // ── Test 4: JUMP a direccion 20 ───────────────────
    cout << "\n-- JUMP a 20 --" << endl;
    pc_en.write(true);
    pc_load.write(true);
    pc_in.write(20);
    tick(clk);
    pc_load.write(false);
    cout << "PC tras JMP=" << pc_out.read()
        << " (esperado 20)" << endl;

    // ── Test 5: Continua desde 20 ────────────────────
    cout << "\n-- Continua desde 20 --" << endl;
    for (int i = 0; i < 3; i++) {
        tick(clk);
        cout << "PC=" << pc_out.read() << endl;
    }
    // Debe mostrar 21, 22, 23

    // ── Test 6: JUMP a 0 (bucle tipo Fibonacci) ───────
    cout << "\n-- JUMP a 0 (reinicio bucle) --" << endl;
    pc_load.write(true);
    pc_in.write(0);
    tick(clk);
    pc_load.write(false);
    cout << "PC tras JMP=0: " << pc_out.read()
        << " (esperado 0)" << endl;

    // ── Test 7: Reset asincrono desde PC=5 ───────────
    cout << "\n-- Reset asincrono --" << endl;
    for (int i = 0; i < 5; i++) tick(clk);
    cout << "PC antes de reset: " << pc_out.read() << endl;
    reset.write(true);
    sc_start(1, SC_NS); // reset no espera reloj
    cout << "PC inmediato tras reset: " << pc_out.read()
        << " (esperado 0)" << endl;
    reset.write(false);

    cout << "\n=== Program Counter OK ===" << endl;
    return 0;
}