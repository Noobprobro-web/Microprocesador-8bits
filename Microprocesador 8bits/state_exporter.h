#define _CRT_SECURE_NO_WARNINGS
#pragma once
#include <systemc.h>
#include "computer_top.h"
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cstdio>

extern uint64_t sim_version;

struct OutLogEntry {
    int cycle;
    unsigned int value;
};

class StateExporter {
private:
    ComputerTop* cpu;
    int cycles;
    int instructions;
    int stalls;
    int flushes;
    std::vector<OutLogEntry> out_log;
    bool is_running;
    bool is_halted;
    std::string program_name; // Nombre del programa cargado

public:
    StateExporter(ComputerTop* _cpu) : cpu(_cpu), cycles(0), instructions(0), stalls(0), flushes(0), is_running(false), is_halted(false), program_name("fibonacci") {}

    void set_program_name(const std::string& name) {
        program_name = name;
    }

    void reset() {
        cycles = 0;
        instructions = 0;
        stalls = 0;
        flushes = 0;
        out_log.clear();
        is_halted = false;
    }

    void set_running(bool running) {
        is_running = running;
    }

    void set_halted(bool halted) {
        is_halted = halted;
    }

    void record_cycle(bool stalled, bool flushed, bool instr_completed) {
        cycles++;
        if (stalled) stalls++;
        if (flushed) flushes++;
        if (instr_completed) instructions++;
    }

    void record_out(unsigned int value) {
        out_log.push_back({cycles, value});
    }

    std::string disassemble(sc_uint<WORD_SIZE> instr) {
        sc_uint<4> op = DECODE_OP(instr);
        sc_uint<3> rd = DECODE_RD(instr);
        sc_uint<3> rs = DECODE_RS(instr);
        sc_uint<ADDR_SIZE> addr = DECODE_ADDR(instr);
        
        char buf[64];
        switch(op) {
            case OP_NOP: return "NOP";
            case OP_LDA:
                {
                    bool is_indirect = ((addr.to_uint() >> (ADDR_FIELD - 1)) & 1) != 0;
                    if (is_indirect) {
                        snprintf(buf, sizeof(buf), "LDA [R%u]", (unsigned int)(addr.to_uint() & RD_MASK));
                    } else {
                        snprintf(buf, sizeof(buf), "LDA [0x%X]", (unsigned int)addr.to_uint());
                    }
                    return buf;
                }
            case OP_STA:
                {
                    bool is_indirect = ((addr.to_uint() >> (ADDR_FIELD - 1)) & 1) != 0;
                    if (is_indirect) {
                        snprintf(buf, sizeof(buf), "STA [R%u]", (unsigned int)(addr.to_uint() & RD_MASK));
                    } else {
                        snprintf(buf, sizeof(buf), "STA [0x%X]", (unsigned int)addr.to_uint());
                    }
                    return buf;
                }
            case OP_MOV: snprintf(buf, sizeof(buf), "MOV R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_ADD: snprintf(buf, sizeof(buf), "ADD R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_SUB: snprintf(buf, sizeof(buf), "SUB R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_AND: snprintf(buf, sizeof(buf), "AND R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_OR:  snprintf(buf, sizeof(buf), "OR R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_XOR: snprintf(buf, sizeof(buf), "XOR R%d, R%d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_LDI: snprintf(buf, sizeof(buf), "LDI R%d, %d", (int)rd.to_uint(), (int)rs.to_uint()); return buf;
            case OP_JMP: snprintf(buf, sizeof(buf), "JMP 0x%X", (unsigned int)addr.to_uint()); return buf;
            case OP_JZ:  snprintf(buf, sizeof(buf), "JZ 0x%X", (unsigned int)addr.to_uint()); return buf;
            case OP_JC:  snprintf(buf, sizeof(buf), "JC 0x%X", (unsigned int)addr.to_uint()); return buf;
            case OP_JV:  snprintf(buf, sizeof(buf), "JV 0x%X", (unsigned int)addr.to_uint()); return buf;
            case OP_OUT: snprintf(buf, sizeof(buf), "OUT R%d", (int)rd.to_uint()); return buf;
            case OP_HLT: return "HLT";
            default: return "UNKNOWN";
        }
    }

    std::string to_json() {
        std::stringstream ss;
        ss << "{";
        
        // Version
        ss << "\"version\":" << sim_version << ",";

        // Memory Accesses (Heatmap)
        ss << "\"mem_reads\":[";
        if (cpu->sig_ex_mem_valid.read() && cpu->sig_ex_mem_mem_rd.read()) {
            ss << cpu->sig_dm_addr.read().to_uint();
        }
        ss << "],";

        ss << "\"mem_writes\":[";
        if (cpu->sig_ex_mem_valid.read() && cpu->sig_ex_mem_mem_wr.read()) {
            ss << cpu->sig_dm_addr.read().to_uint();
        }
        ss << "],";

        // Program Name
        ss << "\"program_name\":\"" << program_name << "\",";
        
        // Stats
        ss << "\"cycles\":" << cycles << ",";
        ss << "\"instructions\":" << instructions << ",";
        ss << "\"stalls\":" << stalls << ",";
        ss << "\"flushes\":" << flushes << ",";
        
        double cpi = (instructions > 0) ? (double)cycles / instructions : 0.0;
        ss << "\"cpi\":" << cpi << ",";
        
        std::string status_str = "IDLE";
        if (is_halted || cpu->halted.read()) {
            status_str = "HALTED";
        } else if (is_running) {
            status_str = "RUNNING";
        }
        ss << "\"status\":\"" << status_str << "\",";
        ss << "\"word_size\":" << WORD_SIZE << ",";
        
        // PC and Registers
        ss << "\"pc\":" << cpu->sig_pc_out.read().to_uint() << ",";
        
        ss << "\"registers\":[";
        for (int i = 0; i < REG_COUNT; i++) {
            ss << cpu->rf->regs[i].to_uint();
            if (i < REG_COUNT - 1) ss << ",";
        }
        ss << "],";
        
        // Flags
        ss << "\"flags\":{";
        ss << "\"Z\":" << (cpu->flags->reg_Z ? "true" : "false") << ",";
        ss << "\"C\":" << (cpu->flags->reg_C ? "true" : "false") << ",";
        ss << "\"V\":" << (cpu->flags->reg_V ? "true" : "false") << ",";
        ss << "\"N\":" << (cpu->flags->reg_N ? "true" : "false") << ",";
        ss << "\"H\":" << (cpu->flags->reg_H ? "true" : "false");
        ss << "},";
        
        // ALU
        // Operands A and B are active EX stage inputs
        unsigned int pc_ex_temp = cpu->sig_id_ex_pc_plus1.read().to_uint();
        std::string ex_op_str = (pc_ex_temp > 0) ? disassemble(cpu->icache->mem[pc_ex_temp - 1]) : "NOP";
        ss << "\"alu\":{";
        ss << "\"a\":" << cpu->sig_id_ex_data1.read().to_uint() << ",";
        ss << "\"b\":" << (cpu->sig_id_ex_alu_src.read() ? cpu->sig_id_ex_imm.read().to_uint() : cpu->sig_id_ex_data2.read().to_uint()) << ",";
        ss << "\"op\":\"" << ex_op_str << "\",";
        ss << "\"result\":" << cpu->sig_ex_mem_alu_result.read().to_uint();
        ss << "},";
        
        // Pipeline stages
        ss << "\"pipeline\":{";
        
        // IF
        unsigned int pc_if = cpu->sig_pc_out.read().to_uint();
        unsigned int instr_if = cpu->sig_instr_from_cache.read().to_uint();
        ss << "\"IF\":{\"pc\":" << pc_if 
           << ",\"instr\":\"" << disassemble(instr_if) 
           << "\",\"valid\":" << (!cpu->sig_stall_if.read() ? "true" : "false")
           << ",\"status\":\"" << (cpu->sig_stall_if.read() ? "STALL" : (cpu->sig_pipeline_flush.read() ? "FLUSH" : "ACTIVE")) << "\"},";
           
        // ID
        unsigned int pc_id_p1 = cpu->sig_if_id_pc_plus1.read().to_uint();
        unsigned int pc_id = (pc_id_p1 > 0) ? pc_id_p1 - 1 : 0;
        unsigned int instr_id = cpu->sig_if_id_instr.read().to_uint();
        ss << "\"ID\":{\"pc\":" << pc_id 
           << ",\"instr\":\"" << disassemble(instr_id) 
           << "\",\"valid\":" << (cpu->sig_if_id_valid.read() ? "true" : "false")
           << ",\"status\":\"" << (cpu->sig_stall_id.read() ? "STALL" : (cpu->sig_flush_id.read() ? "FLUSH" : "ACTIVE")) << "\"},";
           
        // EX
        unsigned int pc_ex_p1 = cpu->sig_id_ex_pc_plus1.read().to_uint();
        unsigned int pc_ex = (pc_ex_p1 > 0) ? pc_ex_p1 - 1 : 0;
        unsigned int instr_ex = cpu->icache->mem[pc_ex].to_uint();
        ss << "\"EX\":{\"pc\":" << pc_ex 
           << ",\"instr\":\"" << disassemble(instr_ex) 
           << "\",\"valid\":" << (cpu->sig_id_ex_valid.read() ? "true" : "false")
           << ",\"status\":\"" << (cpu->sig_pipeline_flush.read() ? "FLUSH" : "ACTIVE") << "\"},";
           
        // MEM
        unsigned int pc_mem = cpu->sig_ex_mem_pc.read().to_uint();
        unsigned int instr_mem = cpu->icache->mem[pc_mem].to_uint();
        ss << "\"MEM\":{\"pc\":" << pc_mem 
           << ",\"instr\":\"" << disassemble(instr_mem) 
           << "\",\"valid\":" << (cpu->sig_ex_mem_valid.read() ? "true" : "false")
           << ",\"status\":\"ACTIVE\"},";
           
        // WB
        unsigned int pc_wb = cpu->sig_mem_wb_pc.read().to_uint();
        unsigned int instr_wb = cpu->icache->mem[pc_wb].to_uint();
        ss << "\"WB\":{\"pc\":" << pc_wb 
           << ",\"instr\":\"" << disassemble(instr_wb) 
           << "\",\"valid\":" << (cpu->sig_mem_wb_valid.read() ? "true" : "false")
           << ",\"status\":\"ACTIVE\"}";
           
        ss << "},";
        
        // Data Memory (Limit to first 256 bytes displayed by UI to prevent huge serializations in 16-bit)
        ss << "\"memory\":[";
        int mem_limit = (MEM_DEPTH < 256) ? MEM_DEPTH : 256;
        for (int i = 0; i < mem_limit; i++) {
            ss << cpu->dmem->mem[i].to_uint();
            if (i < mem_limit - 1) ss << ",";
        }
        ss << "],";
        
        // Output log
        ss << "\"output\":[";
        for (size_t i = 0; i < out_log.size(); i++) {
            ss << "{\"cycle\":" << out_log[i].cycle << ",\"value\":" << out_log[i].value << "}";
            if (i < out_log.size() - 1) ss << ",";
        }
        ss << "],";
        
        // Active Program instructions (Filtered to prevent huge serializations in 16-bit)
        ss << "\"program\":[";
        bool first = true;
        unsigned int current_pc = cpu->sig_pc_out.read().to_uint();
        for (int i = 0; i < MEM_DEPTH; i++) {
            unsigned int instr = cpu->icache->mem[i].to_uint();
            if (i < 64 || instr != 0 || (i >= (int)current_pc - 5 && i <= (int)current_pc + 5)) {
                if (!first) ss << ",";
                ss << "{\"addr\":" << i << ",\"instr\":\"" << disassemble(instr) << "\",\"raw\":" << instr << "}";
                first = false;
            }
        }
        ss << "]";
        
        extern bool compressor_auto;
        extern bool compressor_manual_pressed;
        extern bool compressor_on;
        ss << ",\"compressor_auto\":" << (compressor_auto ? "true" : "false");
        ss << ",\"compressor_manual_pressed\":" << (compressor_manual_pressed ? "true" : "false");
        ss << ",\"compressor_on\":" << (compressor_on ? "true" : "false");
        ss << "}";
        return ss.str();
    }
};
