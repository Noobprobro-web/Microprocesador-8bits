#include <systemc.h>
#include "register_file.h"

int sc_main(int argc, char* argv[]) {

    sc_clock clk("clk", 10, SC_NS);

    sc_signal<sc_uint<3>>  rs1, rs2, rd;
    sc_signal<sc_uint<8>>  wr_data, rd_data1, rd_data2;
    sc_signal<bool>        reg_wr;

    RegisterFile rf("RF");
    rf.clk(clk);
    rf.rs1(rs1);      rf.rs2(rs2);
    rf.rd(rd);        rf.wr_data(wr_data);
    rf.reg_wr(reg_wr);
    rf.rd_data1(rd_data1);
    rf.rd_data2(rd_data2);

    sc_start(0, SC_NS);

    // ── Test 1: R0 siempre vale 0 ────────────────────
    reg_wr.write(true);
    rd.write(0); wr_data.write(99); // intento escribir en R0
    sc_start(10, SC_NS);
    rs1.write(0);
    sc_start(1, SC_NS);
    cout << "R0 (hardwired) = " << rd_data1.read()
        << " (esperado 0)" << endl;

    // ── Test 2: Escribir 42 en R1, leer R1 ───────────
    reg_wr.write(true);
    rd.write(1); wr_data.write(42);
    sc_start(10, SC_NS);
    reg_wr.write(false);
    rs1.write(1);
    sc_start(1, SC_NS);
    cout << "R1 = " << rd_data1.read()
        << " (esperado 42)" << endl;

    // ── Test 3: Escribir 200 en R2, leer R2 ──────────
    reg_wr.write(true);
    rd.write(2); wr_data.write(200);
    sc_start(10, SC_NS);
    reg_wr.write(false);
    rs1.write(2);
    sc_start(1, SC_NS);
    cout << "R2 = " << rd_data1.read()
        << " (esperado 200)" << endl;

    // ── Test 4: Leer dos registros al mismo tiempo ────
    rs1.write(1); rs2.write(2);
    sc_start(1, SC_NS);
    cout << "R1 = " << rd_data1.read()
        << " R2 = " << rd_data2.read()
        << " (esperado 42 y 200)" << endl;

    // ── Test 5: Forwarding interno ────────────────────
    // Escribimos en R3 y leemos R3 en el mismo ciclo
    reg_wr.write(true);
    rd.write(3); wr_data.write(77);
    rs1.write(3);
    sc_start(1, SC_NS);
    cout << "Forwarding R3 = " << rd_data1.read()
        << " (esperado 77)" << endl;

    // ── Test 6: Escribir en R7 (limite) ──────────────
    reg_wr.write(true);
    rd.write(7); wr_data.write(255);
    sc_start(10, SC_NS);
    reg_wr.write(false);
    rs1.write(7);
    sc_start(1, SC_NS);
    cout << "R7 = " << rd_data1.read()
        << " (esperado 255)" << endl;

    cout << "\n=== Register File OK ===" << endl;
    return 0;
}