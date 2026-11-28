#include <systemc.h>
#include "if_stage.h"
#include "instruction_cache.h"
#include "program_counter.h"
#include "prog_fibonacci.h"

static void tick(sc_signal<bool>& clk, int n = 1) {
    for (int i = 0; i < n; i++) {
        clk.write(true);
        sc_start(5, SC_NS);
        clk.write(false);
        sc_start(5, SC_NS);
    }
}

int sc_main(int argc, char* argv[]) {

    // ── Senales ───────────────────────────────────────
    sc_signal<bool>         clk, reset;
    sc_signal<bool>         stall, flush;
    sc_signal<bool>         pc_en, pc_load;
    sc_signal<sc_uint<8>>   pc_in;
    sc_signal<sc_uint<8>>   pc_out, pc_next;
    sc_signal<sc_uint<8>>   instr_from_cache;
    sc_signal<sc_uint<8>>   fetch_addr;
    sc_signal<sc_uint<8>>   if_id_instr, if_id_pc_plus1;
    sc_signal<bool>         if_id_valid;

    // ── Program Counter ───────────────────────────────
    ProgramCounter pc("PC");
    pc.clk(clk);       pc.reset(reset);
    pc.pc_en(pc_en);   pc.pc_load(pc_load);
    pc.pc_in(pc_in);   pc.pc_out(pc_out);
    pc.pc_next(pc_next);

    // ── Instruction Cache ─────────────────────────────
    InstructionCache ic("IC");
    ic.addr(fetch_addr);
    ic.instr(instr_from_cache);

    // ── IF Stage ──────────────────────────────────────
    IF_Stage ifs("IFS");
    ifs.clk(clk);          ifs.reset(reset);
    ifs.pc_out(pc_out);    ifs.pc_next(pc_next);
    ifs.instr_in(instr_from_cache);
    ifs.stall(stall);      ifs.flush(flush);
    ifs.if_id_instr(if_id_instr);
    ifs.if_id_pc_plus1(if_id_pc_plus1);
    ifs.if_id_valid(if_id_valid);
    ifs.fetch_addr(fetch_addr);

    // ── Cargar programa Fibonacci ─────────────────────
    Program fib = make_fibonacci();
    ic.load_program(fib.instructions.data(), fib.instr_size);

    sc_start(0, SC_NS);

    // ── Test 1: Reset ─────────────────────────────────
    reset.write(true);
    stall.write(false);
    flush.write(false);
    pc_en.write(false);
    pc_load.write(false);
    pc_in.write(0);
    sc_start(1, SC_NS);
    cout << "Tras reset:" << endl;
    cout << "  IF/ID instr = 0x" << hex
        << if_id_instr.read().to_uint()
        << " valid=" << if_id_valid.read()
        << " (esperado NOP, valid=0)" << endl;
    reset.write(false);
    pc_en.write(true);

    // ── Test 2: Fetch secuencial instrucciones ─────────
    cout << "\n-- Fetch secuencial --" << endl;
    for (int i = 0; i < 5; i++) {
        tick(clk);
        cout << "Ciclo " << dec << i + 1
            << ": PC=" << pc_out.read().to_uint()
            << " IF/ID=0x" << hex
            << if_id_instr.read().to_uint()
            << " PC+1=" << dec
            << if_id_pc_plus1.read().to_uint()
            << " valid=" << if_id_valid.read()
            << endl;
    }

    // ── Test 3: STALL — congela el pipeline ───────────
    cout << "\n-- Stall (2 ciclos) --" << endl;
    stall.write(true);
    tick(clk);
    cout << "Stall ciclo 1: IF/ID=0x" << hex
        << if_id_instr.read().to_uint()
        << " (debe mantenerse)" << endl;
    tick(clk);
    cout << "Stall ciclo 2: IF/ID=0x" << hex
        << if_id_instr.read().to_uint()
        << " (debe mantenerse)" << endl;
    stall.write(false);

    // ── Test 4: FLUSH — burbuja por salto ─────────────
    cout << "\n-- Flush (burbuja) --" << endl;
    flush.write(true);
    tick(clk);
    flush.write(false);
    cout << "Tras flush: IF/ID=0x" << hex
        << if_id_instr.read().to_uint()
        << " valid=" << if_id_valid.read()
        << " (esperado NOP, valid=0)" << endl;

    // ── Test 5: JUMP — PC salta a direccion 0 ─────────
    cout << "\n-- JUMP a 0x0 + fetch desde inicio --" << endl;
    pc_load.write(true);
    pc_in.write(0);
    tick(clk);
    pc_load.write(false);
    cout << "PC tras JMP=" << dec
        << pc_out.read().to_uint() << endl;
    tick(clk);
    cout << "Primera instruccion tras JMP: 0x" << hex
        << if_id_instr.read().to_uint()
        << " (esperado 0x" << hex
        << fib.instructions[0].to_uint() << ")" << endl;

    // ── Test 6: Verificar secuencia completa Fibonacci ─
    cout << "\n-- Secuencia completa Fibonacci --" << endl;
    pc_load.write(true);
    pc_in.write(0);
    tick(clk);
    pc_load.write(false);

    for (int i = 0; i < fib.instr_size; i++) {
        tick(clk);
        sc_uint<8> got = if_id_instr.read();
        sc_uint<8> expected = fib.instructions[i];
        cout << "[" << dec << i << "] got=0x" << hex
            << got.to_uint()
            << " exp=0x" << expected.to_uint()
            << (got == expected ? " OK" : " FALLO")
            << endl;
    }

    cout << dec << "\n=== IF Stage OK ===" << endl;
    return 0;
}