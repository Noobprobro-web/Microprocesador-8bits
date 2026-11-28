#include <systemc.h>
#include "flags_register.h"

static void tick(sc_signal<bool>& clk, int n = 1) {
    for (int i = 0; i < n; i++) {
        clk.write(true);
        sc_start(5, SC_NS);
        clk.write(false);
        sc_start(5, SC_NS);
    }
}

int sc_main(int argc, char* argv[]) {

    sc_signal<bool> clk, reset, flags_wr;
    sc_signal<bool> in_Z, in_C, in_V, in_N, in_H;
    sc_signal<bool> out_Z, out_C, out_V, out_N, out_H;

    FlagsRegister fr("FR");
    fr.clk(clk);
    fr.reset(reset);
    fr.flags_wr(flags_wr);
    fr.in_Z(in_Z); fr.in_C(in_C);
    fr.in_V(in_V); fr.in_N(in_N); fr.in_H(in_H);
    fr.out_Z(out_Z); fr.out_C(out_C);
    fr.out_V(out_V); fr.out_N(out_N); fr.out_H(out_H);

    sc_start(0, SC_NS);

    // ── Test 1: Reset — todos los flags en 0 ─────────
    reset.write(true);
    flags_wr.write(false);
    in_Z.write(true); in_C.write(true);
    in_V.write(true); in_N.write(true); in_H.write(true);
    sc_start(1, SC_NS);
    cout << "Tras reset: Z=" << out_Z.read()
        << " C=" << out_C.read()
        << " V=" << out_V.read()
        << " N=" << out_N.read()
        << " H=" << out_H.read()
        << " (todos esperado 0)" << endl;
    reset.write(false);

    // ── Test 2: flags_wr=0, flags NO se capturan ─────
    flags_wr.write(false);
    in_Z.write(true); in_C.write(true);
    tick(clk);
    cout << "\nSin flags_wr: Z=" << out_Z.read()
        << " C=" << out_C.read()
        << " (esperado 0 0, no captura)" << endl;

    // ── Test 3: flags_wr=1, captura Z y C ────────────
    flags_wr.write(true);
    in_Z.write(true); in_C.write(true);
    in_V.write(false); in_N.write(false); in_H.write(false);
    tick(clk);
    flags_wr.write(false);
    cout << "\nCaptura Z y C: Z=" << out_Z.read()
        << " C=" << out_C.read()
        << " V=" << out_V.read()
        << " (esperado 1 1 0)" << endl;

    // ── Test 4: Nueva operacion — solo V y N ─────────
    flags_wr.write(true);
    in_Z.write(false); in_C.write(false);
    in_V.write(true);  in_N.write(true); in_H.write(false);
    tick(clk);
    flags_wr.write(false);
    cout << "\nCaptura V y N: Z=" << out_Z.read()
        << " C=" << out_C.read()
        << " V=" << out_V.read()
        << " N=" << out_N.read()
        << " (esperado 0 0 1 1)" << endl;

    // ── Test 5: Half-carry para compresor ─────────────
    flags_wr.write(true);
    in_Z.write(false); in_C.write(false);
    in_V.write(false); in_N.write(false); in_H.write(true);
    tick(clk);
    flags_wr.write(false);
    cout << "\nCaptura H: H=" << out_H.read()
        << " (esperado 1)" << endl;

    // ── Test 6: Flags se mantienen entre ciclos ───────
    tick(clk, 3);
    cout << "\nFlags tras 3 ciclos inactivos: H=" << out_H.read()
        << " (esperado 1, debe mantenerse)" << endl;

    // ── Test 7: Reset asincrono borra todo ────────────
    reset.write(true);
    sc_start(1, SC_NS);
    cout << "\nReset asincrono: Z=" << out_Z.read()
        << " H=" << out_H.read()
        << " (esperado 0 0)" << endl;
    reset.write(false);

    cout << "\n=== Flags Register OK ===" << endl;
    return 0;
}