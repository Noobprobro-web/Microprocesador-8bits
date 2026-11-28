#include <systemc.h>
#include "computer_top.h"
#include "prog_fibonacci.h"
#include "prog_semaforo.h"
#include "prog_compresor.h"

static void tick(sc_signal<bool>& clk, int n = 1) {
    for (int i = 0; i < n; i++) {
        clk.write(true);
        sc_start(5, SC_NS);
        clk.write(false);
        sc_start(5, SC_NS);
    }
}

// Corre hasta HALT o max_cycles
static void run(sc_signal<bool>& clk,
    sc_signal<bool>& halted,
    sc_signal<bool>& out_valid,
    sc_signal<sc_uint<WORD_SIZE>>& out_port,
    int max_cycles,
    const char* label) {

    cout << "\n[" << label << "] Iniciando..." << endl;
    int cycle = 0;

    while (cycle < max_cycles && !halted.read()) {
        tick(clk);
        cycle++;
        if (out_valid.read()) {
            cout << "  Ciclo " << cycle
                << " OUT=" << out_port.read().to_uint()
                << endl;
        }
    }

    if (halted.read())
        cout << "[" << label << "] HALT en ciclo "
        << cycle << endl;
    else
        cout << "[" << label << "] Max ciclos ("
        << max_cycles << ") alcanzado" << endl;
}

#if 0
int sc_main(int argc, char* argv[]) {

    sc_signal<bool>         clk, reset;
    sc_signal<sc_uint<WORD_SIZE>>   out_port;
    sc_signal<bool>         out_valid, halted;

    ComputerTop cpu("CPU");
    cpu.clk(clk);       cpu.reset(reset);
    cpu.out_port(out_port);
    cpu.out_valid(out_valid);
    cpu.halted(halted);

    sc_start(0, SC_NS);

    // ══════════════════════════════════════════════════
    // PROGRAMA 1: FIBONACCI
    // ══════════════════════════════════════════════════
    cout << "\n========================================" << endl;
    cout << "  PROGRAMA 1: FIBONACCI                " << endl;
    cout << "========================================" << endl;

    // Reset
    reset.write(true);
    sc_start(10, SC_NS);
    reset.write(false);
    sc_start(1, SC_NS);

    // Cargar programa
    Program fib = make_fibonacci();
    print_fibonacci();
    cpu.load_program(fib.instructions.data(), fib.instr_size,
        fib.data.data(), MEM_DEPTH);

    // Correr 150 ciclos — Fibonacci hasta overflow
    run(clk, halted, out_valid, out_port, 150, "FIB");

    // ══════════════════════════════════════════════════
    // PROGRAMA 2: SEMAFORO
    // ══════════════════════════════════════════════════
    cout << "\n========================================" << endl;
    cout << "  PROGRAMA 2: SEMAFORO                 " << endl;
    cout << "========================================" << endl;

    // Reset para nuevo programa
    reset.write(true);
    sc_start(10, SC_NS);
    reset.write(false);
    sc_start(1, SC_NS);

    Program sem = make_semaforo();
    print_semaforo();
    cpu.load_program(sem.instructions.data(), sem.instr_size,
        sem.data.data(), MEM_DEPTH);

    // Correr 200 ciclos de semaforo
    run(clk, halted, out_valid, out_port, 200, "SEM");

    // ══════════════════════════════════════════════════
    // PROGRAMA 3: COMPRESOR PSI
    // ══════════════════════════════════════════════════
    cout << "\n========================================" << endl;
    cout << "  PROGRAMA 3: COMPRESOR PSI             " << endl;
    cout << "========================================" << endl;

    reset.write(true);
    sc_start(10, SC_NS);
    reset.write(false);
    sc_start(1, SC_NS);

    Program cmp = make_compresor();
    print_compresor();
    cpu.load_program(cmp.instructions.data(), cmp.instr_size,
        cmp.data.data(), MEM_DEPTH);

    // Correr 100 ciclos — estado inicial: presion en rango
    cout << "\n-- Presion inicial 150 (en rango) --" << endl;
    run(clk, halted, out_valid, out_port, 100, "CMP");

    cout << "\n=== Computer Top OK ===" << endl;
    return 0;
}
#endif