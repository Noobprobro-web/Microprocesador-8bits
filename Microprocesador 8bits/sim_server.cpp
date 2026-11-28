#include <systemc.h>
#include "computer_top.h"
#include "state_exporter.h"
#include "prog_fibonacci.h"
#include "prog_semaforo.h"
#include "prog_compresor.h"
#include "prog_semaforo_compresor.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <mutex>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>

#pragma comment(lib, "ws2_32.lib")

// Global simulation objects
ComputerTop* cpu = nullptr;
sc_signal<bool> clk_sig;
sc_signal<bool> reset_sig;
sc_signal<sc_uint<WORD_SIZE>> out_port_sig;
sc_signal<bool> out_valid_sig;
sc_signal<bool> halted_sig;

StateExporter* exporter = nullptr;
std::mutex sim_mutex;

bool sim_running = false;
int speed_hz = 10; // Default 10 Hz
std::string current_program_name = "fibonacci";
bool compressor_on = false; // Persistent compressor state (ON / OFF)
uint64_t sim_version = 0;

std::vector<sc_uint<WORD_SIZE>> custom_instructions;
int custom_instruction_count = 0;

bool compressor_auto = true;           // Automatic mode on/off
bool compressor_manual_pressed = false; // Manual press-and-hold

void simulate_single_tick() {
    std::lock_guard<std::mutex> lock(sim_mutex);
    
    // Simulate one clock cycle (tick)
    bool stalled = cpu->sig_stall_id.read();
    bool flushed = cpu->sig_pipeline_flush.read();
    
    // An instruction completes writeback if the WB stage has a valid instruction that is not a NOP or HLT
    bool wb_valid = cpu->sig_mem_wb_valid.read();
    bool wb_halt = cpu->sig_mem_wb_halt.read();
    unsigned int wb_pc = cpu->sig_mem_wb_pc.read().to_uint();
    unsigned int wb_instr = cpu->icache->mem[wb_pc].to_uint();
    bool is_nop = (wb_instr == 0x0);
    
    // Capture OUT values before the clock rising edge captures next instruction!
    bool out_valid_before = out_valid_sig.read();
    unsigned int out_val_before = out_port_sig.read().to_uint();

    clk_sig.write(true);
    sc_start(5, SC_NS);
    
    clk_sig.write(false);
    sc_start(5, SC_NS);
    
    exporter->record_cycle(stalled, flushed, wb_valid && !wb_halt && !is_nop);
    
    if (out_valid_before) {
        if (compressor_auto) {
            compressor_on = (out_val_before == 1);
        }
        exporter->record_out(out_val_before);
    }
    
    if (!compressor_auto) {
        compressor_on = compressor_manual_pressed;
    }
    
    // Simulación del proceso físico para el Compresor PSI
    if (current_program_name == "compresor" || current_program_name == "compresor_psi" || current_program_name == "ambos") {
        unsigned int pres = cpu->dmem->mem[0].to_uint();
        unsigned int tank_fill = cpu->dmem->mem[1].to_uint();
        
        if (compressor_on) {
            // El compresor está bombeando (llenando):
            if (pres < 180) {
                // Sube la presión rápidamente hasta 180 PSI
                pres += 5;
                if (pres > 180) pres = 180;
            } else {
                // Se mantiene en 180 PSI mientras se llena el tanque
                pres = 180;
                if (tank_fill < 100) {
                    tank_fill += 2; // Incrementar llenado del tanque
                    if (tank_fill > 100) tank_fill = 100;
                }
            }
        } else {
            // El compresor está apagado (vaciando):
            if (pres > 0) {
                // Baja la presión rápidamente hasta 0 PSI
                if (pres >= 5) pres -= 5;
                else pres = 0;
            } else {
                // Se mantiene en 0 PSI mientras se vacía el tanque
                pres = 0;
                if (tank_fill > 0) {
                    if (tank_fill >= 2) tank_fill -= 2;
                    else tank_fill = 0;
                }
            }
        }
        
        cpu->dmem->mem[0] = pres;
        cpu->dmem->mem[1] = tank_fill;
    }
    sim_version++;
}

void simulation_loop() {
    while (true) {
        bool should_step = false;
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            if (sim_running && !cpu->halted.read()) {
                should_step = true;
            } else if (cpu->halted.read() && sim_running) {
                sim_running = false;
                exporter->set_running(false);
                exporter->set_halted(true);
            }
        }
        
        if (should_step) {
            simulate_single_tick();
            
            int sleep_ms = 1000 / speed_hz;
            if (sleep_ms < 1) sleep_ms = 1;
            std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
}

bool assemble_and_load(const std::string& code, std::string& error_msg) {
    std::lock_guard<std::mutex> lock(sim_mutex);
    
    std::vector<sc_uint<WORD_SIZE>> instrs(MEM_DEPTH, 0);
    int instr_count = 0;
    
    std::stringstream ss(code);
    std::string line;
    int line_num = 0;
    
    auto parse_reg = [](const std::string& s) -> int {
        if (s.empty()) return 0;
        std::string reg = s;
        if (reg.back() == ',') reg.pop_back();
        if (reg[0] == 'R' || reg[0] == 'r') {
            return std::stoi(reg.substr(1));
        }
        return std::stoi(reg);
    };
    
    auto parse_val = [](const std::string& s) -> int {
        if (s.empty()) return 0;
        std::string val = s;
        if (val.back() == ',') val.pop_back();
        if (val[0] == '[') val = val.substr(1);
        if (val.back() == ']') val.pop_back();
        
        if (val.size() > 2 && val[0] == '0' && (val[1] == 'x' || val[1] == 'X')) {
            return std::stoul(val.substr(2), nullptr, 16);
        }
        return std::stoi(val);
    };

    while (std::getline(ss, line)) {
        line_num++;
        // Remove comments
        size_t comment_pos = line.find(';');
        if (comment_pos != std::string::npos) line = line.substr(0, comment_pos);
        comment_pos = line.find("//");
        if (comment_pos != std::string::npos) line = line.substr(0, comment_pos);
        
        // Trim whitespace
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue; // Empty line
        size_t end = line.find_last_not_of(" \t\r\n");
        line = line.substr(start, end - start + 1);
        
        // Tokenize
        std::vector<std::string> tokens;
        std::stringstream line_ss(line);
        std::string tok;
        while (line_ss >> tok) {
            tokens.push_back(tok);
        }
        
        if (tokens.empty()) continue;
        
        std::string op_name = tokens[0];
        // Convert to uppercase
        for (auto& c : op_name) c = std::toupper(c);
        
        sc_uint<WORD_SIZE> assembled_instr = 0;
        
        try {
            if (op_name == "NOP") {
                assembled_instr = INSTR_R(OP_NOP, 0, 0);
            } else if (op_name == "LDA") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = 0;
                std::string arg = tokens[1];
                if (arg.back() == ',') arg.pop_back();
                if (arg.front() == '[' && arg.back() == ']') {
                    std::string reg_str = arg.substr(1, arg.length() - 2);
                    int reg_index = parse_reg(reg_str);
                    addr = (1 << (ADDR_FIELD - 1)) | reg_index;
                } else {
                    addr = parse_val(tokens[1]);
                }
                assembled_instr = INSTR_J(OP_LDA, addr);
            } else if (op_name == "STA") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = 0;
                std::string arg = tokens[1];
                if (arg.back() == ',') arg.pop_back();
                if (arg.front() == '[' && arg.back() == ']') {
                    std::string reg_str = arg.substr(1, arg.length() - 2);
                    int reg_index = parse_reg(reg_str);
                    addr = (1 << (ADDR_FIELD - 1)) | reg_index;
                } else {
                    addr = parse_val(tokens[1]);
                }
                assembled_instr = INSTR_J(OP_STA, addr);
            } else if (op_name == "MOV") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (MOV Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_MOV, rd, rs);
            } else if (op_name == "ADD") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (ADD Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_ADD, rd, rs);
            } else if (op_name == "SUB") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (SUB Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_SUB, rd, rs);
            } else if (op_name == "AND") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (AND Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_AND, rd, rs);
            } else if (op_name == "OR") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (OR Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_OR, rd, rs);
            } else if (op_name == "XOR") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (XOR Rd, Rs)");
                int rd = parse_reg(tokens[1]);
                int rs = parse_reg(tokens[2]);
                assembled_instr = INSTR_R(OP_XOR, rd, rs);
            } else if (op_name == "LDI") {
                if (tokens.size() < 3) throw std::runtime_error("Faltan operandos (LDI Rd, Imm)");
                int rd = parse_reg(tokens[1]);
                int imm = parse_val(tokens[2]);
                assembled_instr = INSTR_I(OP_LDI, rd, imm);
            } else if (op_name == "JMP") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = parse_val(tokens[1]);
                assembled_instr = INSTR_J(OP_JMP, addr);
            } else if (op_name == "JZ") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = parse_val(tokens[1]);
                assembled_instr = INSTR_J(OP_JZ, addr);
            } else if (op_name == "JC") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = parse_val(tokens[1]);
                assembled_instr = INSTR_J(OP_JC, addr);
            } else if (op_name == "JV") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de direccion");
                int addr = parse_val(tokens[1]);
                assembled_instr = INSTR_J(OP_JV, addr);
            } else if (op_name == "OUT") {
                if (tokens.size() < 2) throw std::runtime_error("Falta operando de registro");
                int rd = parse_reg(tokens[1]);
                assembled_instr = INSTR_R(OP_OUT, rd, rd);
            } else if (op_name == "HLT") {
                assembled_instr = INSTR_R(OP_HLT, 0, 0);
            } else {
                throw std::runtime_error("Instruccion desconocida: " + op_name);
            }
        } catch (const std::exception& e) {
            error_msg = "Error en linea " + std::to_string(line_num) + ": " + e.what() + " (cerca de: \"" + line + "\")";
            return false;
        }
        
        if (instr_count >= MEM_DEPTH) {
            error_msg = "Error: El programa excede el tamano maximo de memoria (" + std::to_string(MEM_DEPTH) + " instrucciones)";
            return false;
        }
        
        instrs[instr_count++] = assembled_instr;
    }
    
    if (instr_count == 0) {
        error_msg = "Error: El programa no contiene instrucciones validas";
        return false;
    }
    
    // Reset CPU
    reset_sig.write(true);
    sc_start(10, SC_NS);
    reset_sig.write(false);
    sc_start(1, SC_NS);
    
    // Clear RAM, set name
    current_program_name = "custom";
    compressor_on = false;
    exporter->set_program_name("custom");
    
    // Save to globals for reloading on reset
    custom_instructions = instrs;
    custom_instruction_count = instr_count;
    
    // Create zeroed data memory
    std::vector<sc_uint<WORD_SIZE>> zero_data(MEM_DEPTH, 0);
    
    // Load into CPU
    cpu->load_program(instrs.data(), instr_count, zero_data.data(), MEM_DEPTH);
    
    exporter->reset();
    sim_running = false;
    exporter->set_running(false);
    
    return true;
}

void load_program_by_name(const std::string& name) {
    std::lock_guard<std::mutex> lock(sim_mutex);
    
    current_program_name = name;
    compressor_on = false; // Reset compressor state
    compressor_auto = true;
    compressor_manual_pressed = false;
    exporter->set_program_name(name); // Set program name in exporter
    
    Program p;
    if (name == "fibonacci") {
        p = make_fibonacci();
    } else if (name == "semaforo") {
        p = make_semaforo();
    } else if (name == "compresor" || name == "compresor_psi") {
        p = make_compresor();
    } else if (name == "ambos") {
        p = make_semaforo_compresor();
    } else if (name == "custom") {
        p.instructions = custom_instructions;
        p.instr_size = custom_instruction_count;
        p.data = std::vector<sc_uint<WORD_SIZE>>(MEM_DEPTH, 0);
    } else {
        p = make_fibonacci(); // Default
    }
    
    // Reset CPU
    reset_sig.write(true);
    sc_start(10, SC_NS);
    reset_sig.write(false);
    sc_start(1, SC_NS);
    
    // Load
    cpu->load_program(p.instructions.data(), p.instr_size, p.data.data(), MEM_DEPTH);
    
    exporter->reset();
    sim_running = false;
    exporter->set_running(false);
}

std::string read_file_content(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return "";
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

void handle_client(SOCKET client_socket) {
    char recvbuf[4096];
    int recvbuflen = 4096;
    
    int iResult = recv(client_socket, recvbuf, recvbuflen - 1, 0);
    if (iResult <= 0) {
        closesocket(client_socket);
        return;
    }
    recvbuf[iResult] = '\0';
    
    std::string req(recvbuf);
    
    // Extract method and path
    size_t first_space = req.find(' ');
    if (first_space == std::string::npos) {
        closesocket(client_socket);
        return;
    }
    std::string method = req.substr(0, first_space);
    size_t second_space = req.find(' ', first_space + 1);
    if (second_space == std::string::npos) {
        closesocket(client_socket);
        return;
    }
    std::string full_path = req.substr(first_space + 1, second_space - first_space - 1);
    
    // Split path and query parameters
    std::string path = full_path;
    std::string query = "";
    size_t q_mark = full_path.find('?');
    if (q_mark != std::string::npos) {
        path = full_path.substr(0, q_mark);
        query = full_path.substr(q_mark + 1);
    }
    
    std::string res_body;
    std::string content_type = "text/plain";
    int status_code = 200;
    
    // Routing
    if (method == "GET" && path == "/api/state") {
        uint64_t client_version = 0;
        bool has_version = false;
        size_t ver_pos = query.find("version=");
        if (ver_pos != std::string::npos) {
            try {
                std::string ver_str = query.substr(ver_pos + 8);
                size_t amp_pos = ver_str.find('&');
                if (amp_pos != std::string::npos) {
                    ver_str = ver_str.substr(0, amp_pos);
                }
                client_version = std::stoull(ver_str);
                has_version = true;
            } catch (...) {
                has_version = false;
            }
        }

        if (has_version) {
            // Long Polling: esperar hasta 250ms o hasta que cambie la version
            int wait_ms = 250;
            int interval = 10;
            while (wait_ms > 0) {
                {
                    std::lock_guard<std::mutex> lock(sim_mutex);
                    if (sim_version != client_version) {
                        break;
                    }
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(interval));
                wait_ms -= interval;
            }
        }

        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/step") {
        if (!cpu->halted.read()) {
            simulate_single_tick();
        } else {
            std::lock_guard<std::mutex> lock(sim_mutex);
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/run") {
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            if (!cpu->halted.read()) {
                sim_running = true;
                exporter->set_running(true);
                sim_version++;
            }
            
            // Check speed query param
            size_t hz_pos = query.find("speed=");
            if (hz_pos != std::string::npos) {
                speed_hz = std::stoi(query.substr(hz_pos + 6));
                if (speed_hz < 1) speed_hz = 1;
                if (speed_hz > 100) speed_hz = 100;
            }
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/pause") {
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            sim_running = false;
            exporter->set_running(false);
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/reset") {
        load_program_by_name(current_program_name);
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/load-program") {
        std::string prog_name = "fibonacci";
        size_t name_pos = query.find("name=");
        if (name_pos != std::string::npos) {
            prog_name = query.substr(name_pos + 5);
            // strip any remaining query params
            size_t amp_pos = prog_name.find('&');
            if (amp_pos != std::string::npos) {
                prog_name = prog_name.substr(0, amp_pos);
            }
        }
        load_program_by_name(prog_name);
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/toggle-auto") {
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            compressor_auto = !compressor_auto;
            if (compressor_auto) {
                compressor_manual_pressed = false;
            }
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/manual-press") {
        {
            std::lock_guard<std::mutex> lock(sim_mutex);
            if (!compressor_auto) {
                size_t press_pos = query.find("press=");
                if (press_pos != std::string::npos) {
                    compressor_manual_pressed = (query.substr(press_pos + 6, 1) == "1");
                }
            }
            sim_version++;
        }
        std::lock_guard<std::mutex> lock(sim_mutex);
        res_body = exporter->to_json();
        content_type = "application/json";
    }
    else if (method == "POST" && path == "/api/compile") {
        std::string body = "";
        size_t body_pos = req.find("\r\n\r\n");
        if (body_pos != std::string::npos) {
            body = req.substr(body_pos + 4);
        }
        
        std::string error_msg;
        bool success = assemble_and_load(body, error_msg);
        
        if (success) {
            std::lock_guard<std::mutex> lock(sim_mutex);
            sim_version++;
            res_body = exporter->to_json();
        } else {
            res_body = "{\"error\":\"" + error_msg + "\"}";
        }
        content_type = "application/json";
    }
    // Static Files serving
    else {
        std::string filename = "web/index.html";
        if (path == "/" || path == "/index.html") {
            filename = "web/index.html";
            content_type = "text/html; charset=utf-8";
        } else if (path == "/style.css") {
            filename = "web/style.css";
            content_type = "text/css; charset=utf-8";
        } else if (path == "/app.js") {
            filename = "web/app.js";
            content_type = "application/javascript; charset=utf-8";
        } else {
            status_code = 404;
            res_body = "Not Found";
        }
        
        if (status_code == 200) {
            res_body = read_file_content(filename);
            if (res_body.empty()) {
                status_code = 404;
                res_body = "File not found: " + filename;
                content_type = "text/plain";
            }
        }
    }
    
    // Build HTTP response
    std::stringstream response;
    response << "HTTP/1.1 " << status_code << " ";
    if (status_code == 200) response << "OK\r\n";
    else if (status_code == 404) response << "Not Found\r\n";
    else response << "Internal Server Error\r\n";
    
    response << "Content-Type: " << content_type << "\r\n";
    response << "Content-Length: " << res_body.length() << "\r\n";
    response << "Connection: close\r\n";
    response << "Access-Control-Allow-Origin: *\r\n"; // Allow CORS for local dev
    response << "\r\n";
    response << res_body;
    
    send(client_socket, response.str().c_str(), (int)response.str().length(), 0);
    closesocket(client_socket);
}

void server_loop() {
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        std::cerr << "WSAStartup failed: " << iResult << std::endl;
        return;
    }
    
    struct addrinfo* result = NULL, hints;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;
    
    iResult = getaddrinfo(NULL, "8080", &hints, &result);
    if (iResult != 0) {
        std::cerr << "getaddrinfo failed: " << iResult << std::endl;
        WSACleanup();
        return;
    }
    
    SOCKET listen_socket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (listen_socket == INVALID_SOCKET) {
        std::cerr << "Error at socket(): " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        WSACleanup();
        return;
    }
    
    // Set socket reuse address
    char optval = 1;
    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
    
    iResult = bind(listen_socket, result->ai_addr, (int)result->ai_addrlen);
    if (iResult == SOCKET_ERROR) {
        std::cerr << "bind failed: " << WSAGetLastError() << std::endl;
        freeaddrinfo(result);
        closesocket(listen_socket);
        WSACleanup();
        return;
    }
    
    freeaddrinfo(result);
    
    if (listen(listen_socket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen failed: " << WSAGetLastError() << std::endl;
        closesocket(listen_socket);
        WSACleanup();
        return;
    }
    
    std::cout << "\n=============================================" << std::endl;
    std::cout << "  muProcessor SystemC GUI Backend Running!    " << std::endl;
    std::cout << "  Open your browser at: http://localhost:8080 " << std::endl;
    std::cout << "=============================================\n" << std::endl;
    
    while (true) {
        SOCKET client_socket = accept(listen_socket, NULL, NULL);
        if (client_socket == INVALID_SOCKET) {
            std::cerr << "accept failed: " << WSAGetLastError() << std::endl;
            closesocket(listen_socket);
            WSACleanup();
            return;
        }
        
        std::thread(handle_client, client_socket).detach();
    }
}

int sc_main(int argc, char* argv[]) {
    // Instantiate CPU
    cpu = new ComputerTop("CPU");
    cpu->clk(clk_sig);
    cpu->reset(reset_sig);
    cpu->out_port(out_port_sig);
    cpu->out_valid(out_valid_sig);
    cpu->halted(halted_sig);
    
    exporter = new StateExporter(cpu);
    
    sc_start(0, SC_NS);
    
    // Load default program (Fibonacci)
    load_program_by_name("fibonacci");
    
    // Start simulation background thread
    std::thread(simulation_loop).detach();
    
    // Start HTTP server (blocks main thread)
    server_loop();
    
    delete cpu;
    delete exporter;
    return 0;
}
