#include "alu.h"

void ALU::compute() {

    sc_uint<WORD_SIZE> a = A.read();
    sc_uint<WORD_SIZE> b = B.read();
    sc_uint<4>         op = alu_op.read();

    // Usamos ALU_WIDTH bits para capturar el carry del bit SIGN_BIT
    sc_uint<ALU_WIDTH> full_result = 0;
    sc_uint<WORD_SIZE> res = 0;

    switch (op) {

    case ALU_ADD:
        full_result = (sc_uint<ALU_WIDTH>)a + (sc_uint<ALU_WIDTH>)b;
        res = full_result.range(SIGN_BIT, 0);
        break;

    case ALU_SUB:
        // Complemento a 2: A + (~B + 1)
        full_result = (sc_uint<ALU_WIDTH>)a + (sc_uint<ALU_WIDTH>)(~b + 1);
        res = full_result.range(SIGN_BIT, 0);
        break;

    case ALU_AND:
        res = a & b;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;

    case ALU_OR:
        res = a | b;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;

    case ALU_XOR:
        res = a ^ b;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;

    case ALU_NOT:
        res = ~a;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;

    case ALU_SHL:
        // Shift left: el bit SIGN_BIT sale como carry
        full_result = (sc_uint<ALU_WIDTH>)a << 1;
        res = full_result.range(SIGN_BIT, 0);
        break;

    case ALU_SHR:
        // Shift right logico
        res = a >> 1;
        full_result = (sc_uint<ALU_WIDTH>)res;
        break;

    default: // ALU_NOP y cualquier otro
        res = a;
        full_result = (sc_uint<ALU_WIDTH>)a;
        break;
    }

    // ── Calculo de Flags ──────────────────────────────

    // Z: resultado es cero
    bool z = (res == 0);

    // C: acarreo del bit SIGN_BIT (bit CARRY_BIT del resultado extendido)
    bool c = (bool)full_result[CARRY_BIT];

    // V: overflow con signo
    //    Ocurre si los dos operandos tienen el mismo signo
    //    pero el resultado tiene signo diferente
    bool v = false;
    if (op == ALU_ADD) {
        v = ((bool)a[SIGN_BIT] == (bool)b[SIGN_BIT]) && ((bool)res[SIGN_BIT] != (bool)a[SIGN_BIT]);
    }
    else if (op == ALU_SUB) {
        // En resta: overflow si A y B tienen signos distintos
        // y el resultado tiene el signo de B
        v = ((bool)a[SIGN_BIT] != (bool)b[SIGN_BIT]) && ((bool)res[SIGN_BIT] == (bool)b[SIGN_BIT]);
    }

    // N: negativo (bit mas significativo)
    bool n = (bool)res[SIGN_BIT];

    // H: half-carry (del nibble bajo al alto, bit HALF_BIT-1 -> HALF_BIT)
    // Util para el control del compresor (limites de nibble)
    bool h = false;
    if (op == ALU_ADD) {
        sc_uint<HALF_BIT + 1> half = a.range(HALF_BIT - 1, 0) + b.range(HALF_BIT - 1, 0);
        h = (bool)half[HALF_BIT];
    }
    else if (op == ALU_SUB) {
        sc_uint<HALF_BIT + 1> half = a.range(HALF_BIT - 1, 0) + (~b.range(HALF_BIT - 1, 0) + 1);
        h = (bool)half[HALF_BIT];
    }

    // ── Escritura de salidas ──────────────────────────
    result.write(res);
    flag_Z.write(z);
    flag_C.write(c);
    flag_V.write(v);
    flag_N.write(n);
    flag_H.write(h);
}