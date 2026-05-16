#include "alu.h"

void ALU::compute() {

    sc_uint<WORD_SIZE> a = A.read();
    sc_uint<WORD_SIZE> b = B.read();
    sc_uint<4>         op = alu_op.read();

    // Usamos 9 bits para capturar el carry del bit 7
    sc_uint<WORD_SIZE + 1> full_result = 0;
    sc_uint<WORD_SIZE>     res = 0;

    switch (op) {

    case ALU_ADD:
        full_result = (sc_uint<9>)a + (sc_uint<9>)b;
        res = full_result.range(7, 0);
        break;

    case ALU_SUB:
        // Complemento a 2: A + (~B + 1)
        full_result = (sc_uint<9>)a + (sc_uint<9>)(~b + 1);
        res = full_result.range(7, 0);
        break;

    case ALU_AND:
        res = a & b;
        full_result = (sc_uint<9>)res;
        break;

    case ALU_OR:
        res = a | b;
        full_result = (sc_uint<9>)res;
        break;

    case ALU_XOR:
        res = a ^ b;
        full_result = (sc_uint<9>)res;
        break;

    case ALU_NOT:
        res = ~a;
        full_result = (sc_uint<9>)res;
        break;

    case ALU_SHL:
        // Shift left: el bit 7 sale como carry
        full_result = (sc_uint<9>)a << 1;
        res = full_result.range(7, 0);
        break;

    case ALU_SHR:
        // Shift right logico
        res = a >> 1;
        full_result = (sc_uint<9>)res;
        break;

    default: // ALU_NOP y cualquier otro
        res = a;
        full_result = (sc_uint<9>)a;
        break;
    }

    // ── Calculo de Flags ──────────────────────────────

    // Z: resultado es cero
    bool z = (res == 0);

    // C: acarreo del bit 7 (bit 8 del resultado extendido)
    bool c = (bool)full_result[8];

    // V: overflow con signo
    //    Ocurre si los dos operandos tienen el mismo signo
    //    pero el resultado tiene signo diferente
    bool v = false;
    if (op == ALU_ADD) {
        v = ((bool)a[7] == (bool)b[7]) && ((bool)res[7] != (bool)a[7]);
    }
    else if (op == ALU_SUB) {
        // En resta: overflow si A y B tienen signos distintos
        // y el resultado tiene el signo de B
        v = ((bool)a[7] != (bool)b[7]) && ((bool)res[7] == (bool)b[7]);
    }

    // N: negativo (bit mas significativo)
    bool n = (bool)res[7];

    // H: half-carry (del nibble bajo al alto, bit 3 -> 4)
    // Util para el control del compresor (limites de nibble)
    bool h = false;
    if (op == ALU_ADD) {
        sc_uint<5> half = a.range(3, 0) + b.range(3, 0);
        h = (bool)half[4];
    }
    else if (op == ALU_SUB) {
        sc_uint<5> half = a.range(3, 0) + (~b.range(3, 0) + 1);
        h = (bool)half[4];
    }

    // ── Escritura de salidas ──────────────────────────
    result.write(res);
    flag_Z.write(z);
    flag_C.write(c);
    flag_V.write(v);
    flag_N.write(n);
    flag_H.write(h);
}