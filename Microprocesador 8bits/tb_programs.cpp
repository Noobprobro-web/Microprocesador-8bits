#include <systemc.h>
#include "prog_fibonacci.h"
#include "prog_semaforo.h"
#include "prog_compresor.h"

int sc_main(int argc, char* argv[]) {

    // ── Fibonacci ─────────────────────────────────────
    Program fib = make_fibonacci();
    print_fibonacci();
    cout << "\nPrograma: " << fib.name << endl;
    cout << "Instrucciones cargadas: " << fib.instr_size << endl;
    cout << "Datos iniciales: n1=" << fib.data[0xC].to_uint()
        << " n2=" << fib.data[0xD].to_uint() << endl;

    // ── Semaforo ──────────────────────────────────────
    Program sem = make_semaforo();
    print_semaforo();
    cout << "\nPrograma: " << sem.name << endl;
    cout << "Estado inicial: " << sem.data[0x0].to_uint()
        << " (0=ROJO)" << endl;
    cout << "Duracion: 3 ciclos por estado" << endl;

    // ── Compresor ─────────────────────────────────────
    Program cmp = make_compresor();
    print_compresor();
    cout << "\nPrograma: " << cmp.name << endl;
    cout << "Presion inicial=" << cmp.data[0x0].to_uint()
        << " Umbral=" << cmp.data[0x1].to_uint() << endl;

    cout << "\n=== Programs OK ===" << endl;
    return 0;
}