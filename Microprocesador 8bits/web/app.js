// ═══════════════════════════════════════════════════════
// µProcessor — Interactive Pipeline Simulator Frontend
// ═══════════════════════════════════════════════════════

class ProcessorGUI {
    constructor() {
        this.apiBase = ""; // Localhost same origin
        this.state = null;
        this.previousState = null;
        this.displayFormat = "hex"; // hex, dec, bin
        this.isPolling = false;
        this.pollTimeout = null;
        this.currentVersion = 0;
        this.haltDismissed = false;

        // Cache DOM elements
        this.dom = {
            btnReset: document.getElementById("btn-reset"),
            btnStep: document.getElementById("btn-step"),
            btnRun: document.getElementById("btn-run"),
            btnPause: document.getElementById("btn-pause"),
            speedSlider: document.getElementById("speed-slider"),
            speedValue: document.getElementById("speed-value"),
            programSelect: document.getElementById("program-select"),
            programName: document.getElementById("program-name"),
            
            // Mini stats
            statCycle: document.getElementById("stat-cycle"),
            statInstr: document.getElementById("stat-instr"),
            statCpi: document.getElementById("stat-cpi"),
            
            // Pipeline stages
            stageIf: document.getElementById("stage-if"),
            stageId: document.getElementById("stage-id"),
            stageEx: document.getElementById("stage-ex"),
            stageMem: document.getElementById("stage-mem"),
            stageWb: document.getElementById("stage-wb"),
            
            ifInstr: document.getElementById("if-instr"),
            ifDetail: document.getElementById("if-detail"),
            ifStatus: document.getElementById("if-status"),
            
            idInstr: document.getElementById("id-instr"),
            idDetail: document.getElementById("id-detail"),
            idStatus: document.getElementById("id-status"),
            
            exInstr: document.getElementById("ex-instr"),
            exDetail: document.getElementById("ex-detail"),
            exStatus: document.getElementById("ex-status"),
            
            memInstr: document.getElementById("mem-instr"),
            memDetail: document.getElementById("mem-detail"),
            memStatus: document.getElementById("mem-status"),
            
            wbInstr: document.getElementById("wb-instr"),
            wbDetail: document.getElementById("wb-detail"),
            wbStatus: document.getElementById("wb-status"),
            
            // Panels
            registersGrid: document.getElementById("registers-grid"),
            memoryGrid: document.getElementById("memory-grid"),
            outputLog: document.getElementById("output-log"),
            programListing: document.getElementById("program-listing"),
            btnClearOutput: document.getElementById("btn-clear-output"),
            memRangeSelect: document.getElementById("mem-range-select"),
            
            // ALU
            aluA: document.getElementById("alu-a"),
            aluB: document.getElementById("alu-b"),
            aluOp: document.getElementById("alu-op"),
            aluResult: document.getElementById("alu-result"),
            
            // Flags
            flagZ: document.getElementById("flag-z"),
            flagC: document.getElementById("flag-c"),
            flagV: document.getElementById("flag-v"),
            flagN: document.getElementById("flag-n"),
            flagH: document.getElementById("flag-h"),
            
            // Large Stats
            statTotalCycles: document.getElementById("stat-total-cycles"),
            statTotalInstr: document.getElementById("stat-total-instr"),
            statTotalStalls: document.getElementById("stat-total-stalls"),
            statTotalFlushes: document.getElementById("stat-total-flushes"),
            statTotalCpi: document.getElementById("stat-total-cpi"),
            statStatus: document.getElementById("stat-status"),
            headerWordSize: document.getElementById("header-word-size"),
            
            // Overlay
            haltOverlay: document.getElementById("halt-overlay"),
            haltCycle: document.getElementById("halt-cycle"),
            btnHaltReset: document.getElementById("btn-halt-reset"),
            btnHaltDismiss: document.getElementById("btn-halt-dismiss")
        };

        this.initEvents();
        this.fetchState();
    }

    initEvents() {
        // Control buttons
        this.dom.btnReset.addEventListener("click", () => this.postAction("/api/reset"));
        this.dom.btnStep.addEventListener("click", () => this.postAction("/api/step"));
        this.dom.btnRun.addEventListener("click", () => this.startRunning());
        this.dom.btnPause.addEventListener("click", () => this.pauseRunning());
        
        // Speed slider
        this.dom.speedSlider.addEventListener("input", (e) => {
            const hz = e.target.value;
            this.dom.speedValue.textContent = hz + " Hz";
            if (this.state && this.state.status === "RUNNING") {
                this.startRunning(); // Update speed on-the-fly
            }
        });

        // Program selection
        this.dom.programSelect.addEventListener("change", (e) => {
            const prog = e.target.value;
            if (prog !== "custom") {
                this.postAction(`/api/load-program?name=${prog}`);
            } else {
                if (this.state) {
                    this.state.program_name = "custom";
                    this.renderAll();
                }
            }
        });

        // Clear output console
        this.dom.btnClearOutput.addEventListener("click", () => {
            this.dom.outputLog.innerHTML = `<div class="output-empty">Esperando ejecución...</div>`;
        });

        // Toggle format button active classes
        document.querySelectorAll(".format-toggle .fmt-btn").forEach(btn => {
            btn.addEventListener("click", (e) => {
                document.querySelectorAll(".format-toggle .fmt-btn").forEach(b => b.classList.remove("active"));
                e.target.classList.add("active");
                this.displayFormat = e.target.dataset.format;
                this.renderRegisters();
                this.renderMemory();
                this.renderALU();
            });
        });

        // Memory display size toggle
        this.dom.memRangeSelect.addEventListener("change", () => {
            this.renderMemory();
        });

        // Halted overlay reset
        this.dom.btnHaltReset.addEventListener("click", () => {
            this.postAction("/api/reset").then(() => {
                this.haltDismissed = false;
                this.dom.haltOverlay.classList.add("hidden");
            });
        });

        // Halted overlay dismiss
        this.dom.btnHaltDismiss.addEventListener("click", () => {
            this.haltDismissed = true;
            this.dom.haltOverlay.classList.add("hidden");
        });

        // Keyboard shortcuts
        document.addEventListener("keydown", (e) => {
            if (document.activeElement && 
                (document.activeElement.tagName === "INPUT" || document.activeElement.tagName === "TEXTAREA")) {
                return;
            }
            if (e.key.toLowerCase() === "s") {
                this.dom.btnStep.click();
            } else if (e.key.toLowerCase() === "r") {
                this.dom.btnReset.click();
            } else if (e.key === " ") {
                e.preventDefault();
                if (this.state && this.state.status === "RUNNING") {
                    this.dom.btnPause.click();
                } else {
                    this.dom.btnRun.click();
                }
            }
        });
    }

    async postAction(endpoint) {
        try {
            const response = await fetch(endpoint, { method: "POST" });
            const data = await response.json();
            this.updateState(data);
        } catch (error) {
            console.error("Action error:", error);
        }
    }

    async fetchState() {
        try {
            const url = this.currentVersion ? `/api/state?version=${this.currentVersion}` : "/api/state";
            const response = await fetch(url);
            const data = await response.json();
            if (data && typeof data.version !== "undefined") {
                this.currentVersion = data.version;
            }
            this.updateState(data);
            
            // Si seguimos en modo polling, lanzar la siguiente peticion inmediatamente
            if (this.isPolling) {
                this.pollTimeout = setTimeout(() => this.fetchState(), 5);
            }
        } catch (error) {
            console.error("Polling error:", error);
            // Reintentar tras un breve retraso en caso de error de conexion
            if (this.isPolling) {
                this.pollTimeout = setTimeout(() => this.fetchState(), 1000);
            }
        }
    }

    startRunning() {
        const speed = this.dom.speedSlider.value;
        this.postAction(`/api/run?speed=${speed}`).then(() => {
            this.dom.btnRun.classList.add("hidden");
            this.dom.btnPause.classList.remove("hidden");
            
            // Start client polling
            this.startPolling();
        });
    }

    pauseRunning() {
        this.postAction("/api/pause").then(() => {
            this.dom.btnPause.classList.add("hidden");
            this.dom.btnRun.classList.remove("hidden");
            this.stopPolling();
        });
    }

    startPolling() {
        if (this.isPolling) return;
        this.isPolling = true;
        this.fetchState();
    }

    stopPolling() {
        if (!this.isPolling) return;
        this.isPolling = false;
        if (this.pollTimeout) {
            clearTimeout(this.pollTimeout);
            this.pollTimeout = null;
        }
    }

    updateState(newState) {
        this.previousState = this.state;
        this.state = newState;
        if (newState && typeof newState.version !== "undefined") {
            this.currentVersion = newState.version;
        }
        
        // Auto-switch runner state if halted externally
        if (this.state.status !== "RUNNING" && this.isPolling) {
            this.stopPolling();
            this.dom.btnPause.classList.add("hidden");
            this.dom.btnRun.classList.remove("hidden");
        }

        // Show/hide halt overlay
        if (this.state.status === "HALTED") {
            if (!this.haltDismissed) {
                this.dom.haltOverlay.classList.remove("hidden");
                this.dom.haltCycle.textContent = this.state.cycles;
            }
        } else {
            this.haltDismissed = false;
            this.dom.haltOverlay.classList.add("hidden");
        }

        this.renderAll();
    }

    // ─── Dynamic Dropdown Filtering by Word Size ─────────
    filterDropdownByWordSize() {
        const ws = this.state.word_size || 8;
        const select = this.dom.programSelect;
        const options = select.querySelectorAll("option");

        options.forEach(opt => {
            const val = opt.value;
            if (ws === 4) {
                // 4-bit: only fibonacci and custom
                opt.hidden = (val !== "fibonacci" && val !== "custom");
            } else if (ws === 8) {
                // 8-bit: fibonacci, semaforo, compresor, custom (hide ambos)
                opt.hidden = (val === "ambos");
            } else {
                // 16-bit: show all
                opt.hidden = false;
            }
        });

        // If current selection is hidden, switch to fibonacci
        const currentOpt = select.querySelector(`option[value="${select.value}"]`);
        if (currentOpt && currentOpt.hidden) {
            select.value = "fibonacci";
        }
    }

    renderAll() {
        if (!this.state) return;

        // Filter dropdown options based on word size
        this.filterDropdownByWordSize();

        // Synchronize program select dropdown
        if (this.state.program_name) {
            let pName = this.state.program_name.toLowerCase();
            if (pName.includes("compresor") && !pName.includes("ambos")) pName = "compresor";
            if (pName.includes("ambos")) pName = "ambos";
            const opt = this.dom.programSelect.querySelector(`option[value="${pName}"]`);
            if (opt && !opt.hidden && this.dom.programSelect.value !== pName) {
                this.dom.programSelect.value = pName;
            }
        }

        // Word Size
        this.dom.headerWordSize.textContent = this.state.word_size;

        // Mini stats
        this.dom.statCycle.textContent = this.state.cycles;
        this.dom.statInstr.textContent = this.state.instructions;
        this.dom.statCpi.textContent = this.state.cpi > 0 ? this.state.cpi.toFixed(2) : "—";

        // Full stats
        this.dom.statTotalCycles.textContent = this.state.cycles;
        this.dom.statTotalInstr.textContent = this.state.instructions;
        this.dom.statTotalStalls.textContent = this.state.stalls;
        this.dom.statTotalFlushes.textContent = this.state.flushes;
        this.dom.statTotalCpi.textContent = this.state.cpi > 0 ? this.state.cpi.toFixed(2) : "—";
        this.dom.statStatus.textContent = this.state.status;
        this.dom.statStatus.className = `stat-card-value status-${this.state.status.toLowerCase()}`;

        // Render sections
        this.renderPipeline();
        this.renderRegisters();
        this.renderFlags();
        this.renderALU();
        this.renderProgram();
        this.renderMemory();
        this.renderOutput();
        this.renderProcess();
    }

    renderPipeline() {
        const pipeline = this.state.pipeline;

        const updateStage = (elementId, stageData) => {
            const element = document.getElementById(elementId);
            const instrEl = element.querySelector(".stage-instr");
            const detailEl = element.querySelector(".stage-detail");
            const statusEl = element.querySelector(".stage-status");

            if (!stageData || !stageData.valid) {
                element.className = "pipeline-stage bubble";
                instrEl.textContent = "NOP";
                detailEl.textContent = "Bubble / Stall";
                if (statusEl) statusEl.textContent = "Bubble";
                return;
            }

            element.className = `pipeline-stage ${stageData.status ? stageData.status.toLowerCase() : "active"}`;
            instrEl.textContent = stageData.instr || "NOP";
            detailEl.textContent = `PC: 0x${stageData.pc.toString(16).toUpperCase().padStart(2, "0")}`;
            if (statusEl) statusEl.textContent = stageData.status || "ACTIVE";
        };

        updateStage("stage-if", pipeline.IF);
        updateStage("stage-id", pipeline.ID);
        updateStage("stage-ex", pipeline.EX);
        updateStage("stage-mem", pipeline.MEM);
        updateStage("stage-wb", pipeline.WB);

        // Forwarding indicators
        const fwdMemEx = document.getElementById("fwd-mem-ex");
        const fwdWbEx = document.getElementById("fwd-wb-ex");
        const fwdFlags = document.getElementById("fwd-flags");
        const exValid = pipeline.EX && pipeline.EX.valid;
        if (exValid) {
            fwdMemEx.classList.add("hidden");
            fwdWbEx.classList.add("hidden");
            fwdFlags.classList.add("hidden");
        }
    }

    formatValue(val) {
        if (this.displayFormat === "hex") {
            const width = Math.ceil(this.state.word_size / 4);
            return "0x" + val.toString(16).toUpperCase().padStart(width, "0");
        } else if (this.displayFormat === "bin") {
            return "0b" + val.toString(2).padStart(this.state.word_size, "0");
        } else {
            return val.toString(10);
        }
    }

    renderRegisters() {
        const regs = this.state.registers;
        const prevRegs = this.previousState ? this.previousState.registers : [];
        this.dom.registersGrid.innerHTML = "";

        for (let i = 0; i < regs.length; i++) {
            const val = regs[i];
            const changed = prevRegs.length > 0 && prevRegs[i] !== val;
            
            const cell = document.createElement("div");
            cell.className = `register-cell ${changed ? "changed" : ""} ${val === 0 ? "zero" : ""}`;
            
            cell.innerHTML = `
                <span class="reg-name">R${i}</span>
                <span class="reg-value">${this.formatValue(val)}</span>
            `;
            
            this.dom.registersGrid.appendChild(cell);
        }
    }

    renderFlags() {
        const flags = this.state.flags;

        const updateFlag = (el, val) => {
            if (val) {
                el.classList.add("set");
            } else {
                el.classList.remove("set");
            }
        };

        updateFlag(this.dom.flagZ, flags.Z);
        updateFlag(this.dom.flagC, flags.C);
        updateFlag(this.dom.flagV, flags.V);
        updateFlag(this.dom.flagN, flags.N);
        updateFlag(this.dom.flagH, flags.H);
    }

    renderALU() {
        const alu = this.state.alu;

        this.dom.aluA.textContent = this.formatValue(alu.a);
        this.dom.aluB.textContent = this.formatValue(alu.b);
        this.dom.aluResult.textContent = this.formatValue(alu.result);

        let opName = "NOP";
        if (alu.op && alu.op !== "NOP") {
            opName = alu.op.split(" ")[0];
        }
        this.dom.aluOp.textContent = opName;
    }

    renderProgram() {
        const program = this.state.program;
        const pipeline = this.state.pipeline;
        this.dom.programListing.innerHTML = "";

        const pcs = {
            [pipeline.IF.pc]: { label: "IF", class: "badge-if" },
            [pipeline.ID.pc]: { label: "ID", class: "badge-id" },
            [pipeline.EX.pc]: { label: "EX", class: "badge-ex" },
            [pipeline.MEM.pc]: { label: "MEM", class: "badge-mem" },
            [pipeline.WB.pc]: { label: "WB", class: "badge-wb" }
        };

        let currentProg = this.dom.programSelect.value;
        this.dom.programName.textContent = currentProg.toUpperCase();

        program.forEach((line) => {
            if (line.addr >= 64 && line.raw === 0 && line.addr > pipeline.IF.pc + 5) return;

            const item = document.createElement("div");
            const activeStage = pcs[line.addr];
            let classes = "prog-line";
            if (activeStage) {
                classes += " current";
            }

            const hexAddr = "0x" + line.addr.toString(16).toUpperCase().padStart(2, "0");
            const hexRaw = "0x" + line.raw.toString(16).toUpperCase().padStart(Math.ceil(this.state.word_size / 4), "0");

            const parts = line.instr.split(' ');
            const mnemonic = parts[0] || "NOP";
            const operands = parts.slice(1).join(' ') || "";

            item.className = classes;
            item.innerHTML = `
                <span class="prog-addr">${hexAddr}</span>
                <span class="prog-hex">${hexRaw}</span>
                <span class="prog-mnemonic">${mnemonic}</span>
                <span class="prog-operands">${operands}</span>
                <div class="line-badges">
                    ${activeStage ? `<span class="pipeline-badge ${activeStage.class}">${activeStage.label}</span>` : ""}
                </div>
            `;
            
            this.dom.programListing.appendChild(item);
        });
    }

    renderMemory() {
        const mem = this.state.memory;
        const prevMem = this.previousState ? this.previousState.memory : [];
        const limit = parseInt(this.dom.memRangeSelect.value);
        this.dom.memoryGrid.innerHTML = "";

        const corner = document.createElement("div");
        corner.className = "mem-header";
        this.dom.memoryGrid.appendChild(corner);

        for (let c = 0; c < 16; c++) {
            const colHeader = document.createElement("div");
            colHeader.className = "mem-header";
            colHeader.textContent = c.toString(16).toUpperCase();
            this.dom.memoryGrid.appendChild(colHeader);
        }

        for (let r = 0; r < limit && r < mem.length; r += 16) {
            const rowHeader = document.createElement("div");
            rowHeader.className = "mem-row-header";
            rowHeader.textContent = "0x" + r.toString(16).toUpperCase().padStart(2, "0");
            this.dom.memoryGrid.appendChild(rowHeader);

            for (let col = 0; col < 16; col++) {
                const i = r + col;
                if (i >= mem.length || i >= limit) {
                    const spacer = document.createElement("div");
                    spacer.className = "mem-cell";
                    spacer.innerHTML = "&mdash;";
                    this.dom.memoryGrid.appendChild(spacer);
                    continue;
                }

                const val = mem[i];
                const changed = prevMem.length > 0 && prevMem[i] !== val;
                
                const cell = document.createElement("div");
                let classes = "mem-cell";
                if (val !== 0) classes += " nonzero";
                if (changed) classes += " changed";
                
                const isRead = this.state.mem_reads && this.state.mem_reads.includes(i);
                const isWrite = this.state.mem_writes && this.state.mem_writes.includes(i);
                if (isRead) classes += " fwd-read-pulse";
                if (isWrite) classes += " fwd-write-pulse";
                
                cell.className = classes;
                cell.textContent = this.formatValue(val);
                cell.title = `Dirección: 0x${i.toString(16).toUpperCase().padStart(2, "0")}`;
                
                this.dom.memoryGrid.appendChild(cell);
            }
        }
    }

    renderOutput() {
        const output = this.state.output;
        if (output.length === 0) {
            this.dom.outputLog.innerHTML = `<div class="output-empty">Esperando ejecución...</div>`;
            return;
        }

        this.dom.outputLog.innerHTML = "";
        output.forEach(entry => {
            const div = document.createElement("div");
            div.className = "output-entry";
            div.innerHTML = `
                <span class="output-cycle">[Ciclo ${entry.cycle}]</span>
                <span class="output-value">${this.formatValue(entry.value)}</span>
            `;
            this.dom.outputLog.appendChild(div);
        });

        this.dom.outputLog.scrollTop = this.dom.outputLog.scrollHeight;
    }

    // ─── Compressor Control Buttons HTML ────────────────
    _renderCompressorButtons() {
        const isAuto = this.state.compressor_auto !== undefined ? this.state.compressor_auto : true;
        const isManualPressed = this.state.compressor_manual_pressed || false;

        return `
            <div class="compressor-controls" style="display: flex; gap: 10px; margin-top: 15px;">
                <button id="btn-toggle-auto" class="ctrl-btn ${isAuto ? 'success' : ''}" 
                        style="flex: 1; justify-content: center; display: flex; align-items: center; gap: 8px; transition: all 0.3s ease;">
                    <span class="btn-icon"></span>
                    <strong>AUTOMÁTICO: ${isAuto ? 'ON' : 'OFF'}</strong>
                </button>
                <button id="btn-manual-press" class="ctrl-btn ${isManualPressed ? 'warning' : 'primary'}" 
                        style="flex: 1; justify-content: center; display: flex; align-items: center; gap: 8px; transition: all 0.3s ease; ${isAuto ? 'opacity: 0.3; pointer-events: none;' : ''}"
                        ${isAuto ? 'disabled' : ''}>
                    <span class="btn-icon"></span>
                    <strong>${isManualPressed ? 'BOMBEANDO...' : 'MANTENER PRESIONADO'}</strong>
                </button>
            </div>
        `;
    }

    // ─── Bind Compressor Control Events ─────────────────
    _bindCompressorEvents() {
        const btnAuto = document.getElementById("btn-toggle-auto");
        const btnManual = document.getElementById("btn-manual-press");

        if (btnAuto) {
            btnAuto.addEventListener("click", () => {
                this.postAction("/api/toggle-auto");
            });
        }

        if (btnManual) {
            // Mouse events
            btnManual.addEventListener("mousedown", (e) => {
                e.preventDefault();
                this.postAction("/api/manual-press?press=1");
            });
            btnManual.addEventListener("mouseup", (e) => {
                e.preventDefault();
                this.postAction("/api/manual-press?press=0");
            });
            btnManual.addEventListener("mouseleave", (e) => {
                // Release if mouse leaves the button while pressed
                if (this.state && this.state.compressor_manual_pressed) {
                    this.postAction("/api/manual-press?press=0");
                }
            });
            // Touch events
            btnManual.addEventListener("touchstart", (e) => {
                e.preventDefault();
                this.postAction("/api/manual-press?press=1");
            });
            btnManual.addEventListener("touchend", (e) => {
                e.preventDefault();
                this.postAction("/api/manual-press?press=0");
            });
            btnManual.addEventListener("touchcancel", (e) => {
                this.postAction("/api/manual-press?press=0");
            });
        }
    }

    // ─── Render Semáforo Widget HTML ────────────────────
    _renderSemaforoWidget(stateVal) {
        let statusText = "ROJO (DETENER)";
        let statusClass = "status-red";
        if (stateVal === 1) {
            statusText = "VERDE (AVANZAR)";
            statusClass = "status-green";
        } else if (stateVal === 2) {
            statusText = "VERDE + AMARILLO (PREPARAR)";
            statusClass = "status-holding";
        }

        return `
            <div class="traffic-light-post"></div>
            <div class="traffic-light-casing">
                <div class="light-shade red-shade">
                    <div class="traffic-light red ${stateVal === 0 ? 'active' : ''}"></div>
                </div>
                <div class="light-shade yellow-shade">
                    <div class="traffic-light yellow ${stateVal === 2 ? 'active' : ''}"></div>
                </div>
                <div class="light-shade green-shade">
                    <div class="traffic-light green ${stateVal === 1 || stateVal === 2 ? 'active' : ''}"></div>
                </div>
            </div>
            <div class="process-details" style="flex: 1;">
                <div class="process-title">Semáforo Vial</div>
                <div class="status-box ${statusClass}">
                    <span class="status-indicator-dot" style="background: ${stateVal === 0 ? '#ef4444' : (stateVal === 1 ? '#10b981' : '#fbbf24')}; box-shadow: 0 0 8px ${stateVal === 0 ? '#ef4444' : (stateVal === 1 ? '#10b981' : '#fbbf24')}"></span>
                    <span>ESTADO: <strong>${statusText}</strong></span>
                </div>
            </div>
        `;
    }

    // ─── Render Compresor Widget HTML ───────────────────
    _renderCompresorWidget(pressure, tankFill, compressorOn, showButtons) {
        return `
            <div class="gauge-container">
                <svg class="gauge-svg" viewBox="0 0 100 100">
                    <defs>
                        <linearGradient id="gauge-grad" x1="0%" y1="0%" x2="100%" y2="0%">
                            <stop offset="0%" stop-color="#22d3ee"/>
                            <stop offset="70%" stop-color="#f59e0b"/>
                            <stop offset="100%" stop-color="#fb7185"/>
                        </linearGradient>
                    </defs>
                    <path class="gauge-track" d="M 20 80 A 40 40 0 1 1 80 80" fill="none" stroke="rgba(255,255,255,0.05)" stroke-width="7" stroke-linecap="round"/>
                    <path class="gauge-fill" d="M 20 80 A 40 40 0 1 1 80 80" fill="none" stroke="url(#gauge-grad)" stroke-width="7" stroke-linecap="round"
                          stroke-dasharray="188.5" stroke-dashoffset="${188.5 - (188.5 * Math.min(1, pressure / 180.0) * 0.75)}"/>
                </svg>
                <div class="gauge-value-display">
                    <div class="gauge-number" style="color: ${pressure >= 180 ? '#fb7185' : '#22d3ee'}">${pressure}</div>
                    <div class="gauge-unit">PSI</div>
                </div>
            </div>
            <div class="process-details" style="flex: 1;">
                <div class="process-title">Compresor PSI</div>
                <div class="compressor-status-badge ${compressorOn ? 'status-pumping' : 'status-holding'}">
                    <span class="compressor-dot-pulse" style="background: ${compressorOn ? '#10b981' : '#6b7280'}"></span>
                    <span>COMPRESOR: <strong>${compressorOn ? 'BOMBEANDO (ON)' : 'DETENIDO (OFF)'}</strong></span>
                </div>
                <div class="tank-visualization" style="margin-top: 12px;">
                    <div style="border: 2px solid rgba(255,255,255,0.15); border-radius: 6px; height: 24px; position: relative; overflow: hidden; background: rgba(0,0,0,0.2);">
                        <div style="width: ${tankFill}%; height: 100%; transition: width 0.3s ease; background: ${compressorOn ? 'rgba(16, 185, 129, 0.35)' : 'rgba(34, 211, 238, 0.2)'}"></div>
                        <div style="position: absolute; inset: 0; display: flex; align-items: center; justify-content: center; font-size: 11px; font-weight: bold; color: #fff; text-shadow: 0 1px 2px rgba(0,0,0,0.8);">TANQUE (${tankFill}%)</div>
                    </div>
                </div>
                ${showButtons ? this._renderCompressorButtons() : ''}
            </div>
        `;
    }

    // ─── Fine-Grained Semáforo Update ───────────────────
    _updateSemaforoUI(parentEl, stateVal) {
        if (!parentEl) return;
        
        const redLight = parentEl.querySelector(".traffic-light.red");
        const yellowLight = parentEl.querySelector(".traffic-light.yellow");
        const greenLight = parentEl.querySelector(".traffic-light.green");
        
        if (redLight) redLight.classList.toggle("active", stateVal === 0);
        if (yellowLight) yellowLight.classList.toggle("active", stateVal === 2);
        if (greenLight) greenLight.classList.toggle("active", stateVal === 1 || stateVal === 2);
        
        const statusBox = parentEl.querySelector(".status-box");
        const statusDot = parentEl.querySelector(".status-indicator-dot");
        const statusStrong = parentEl.querySelector(".status-box strong");
        
        if (statusBox && statusDot && statusStrong) {
            let statusText = "ROJO (DETENER)";
            let statusClass = "status-red";
            let dotColor = "#ef4444";
            
            if (stateVal === 1) {
                statusText = "VERDE (AVANZAR)";
                statusClass = "status-green";
                dotColor = "#10b981";
            } else if (stateVal === 2) {
                statusText = "VERDE + AMARILLO (PREPARAR)";
                statusClass = "status-holding";
                dotColor = "#fbbf24";
            }
            
            statusBox.className = `status-box ${statusClass}`;
            statusDot.style.background = dotColor;
            statusDot.style.boxShadow = `0 0 8px ${dotColor}`;
            statusStrong.textContent = statusText;
        }
    }

    // ─── Fine-Grained Compressor Update ─────────────────
    _updateCompressorUI(parentEl, pressure, tankFill, compressorOn, isAuto, isManualPressed) {
        if (!parentEl) return;
        
        // 1. Gauge
        const gaugeFill = parentEl.querySelector(".gauge-fill");
        if (gaugeFill) {
            const offset = 188.5 - (188.5 * Math.min(1, pressure / 180.0) * 0.75);
            gaugeFill.setAttribute("stroke-dashoffset", offset);
        }
        
        const gaugeNumber = parentEl.querySelector(".gauge-number");
        if (gaugeNumber) {
            gaugeNumber.textContent = pressure;
            gaugeNumber.style.color = pressure >= 180 ? '#fb7185' : '#22d3ee';
        }
        
        // 2. Status Badge
        const statusBadge = parentEl.querySelector(".compressor-status-badge");
        const dotPulse = parentEl.querySelector(".compressor-dot-pulse");
        const statusStrong = parentEl.querySelector(".compressor-status-badge strong");
        
        if (statusBadge) {
            statusBadge.className = `compressor-status-badge ${compressorOn ? 'status-pumping' : 'status-holding'}`;
        }
        if (dotPulse) {
            dotPulse.style.background = compressorOn ? '#10b981' : '#6b7280';
        }
        if (statusStrong) {
            statusStrong.textContent = compressorOn ? 'BOMBEANDO (ON)' : 'DETENIDO (OFF)';
        }
        
        // 3. Tank Visualization
        const tankVis = parentEl.querySelector(".tank-visualization");
        if (tankVis) {
            const progressFill = tankVis.querySelector("div > div:first-child");
            const labelText = tankVis.querySelector("div > div:last-child");
            
            if (progressFill) {
                progressFill.style.width = `${tankFill}%`;
                progressFill.style.background = compressorOn ? 'rgba(16, 185, 129, 0.35)' : 'rgba(34, 211, 238, 0.2)';
            }
            if (labelText) {
                labelText.textContent = `TANQUE (${tankFill}%)`;
            }
        }
        
        // 4. Buttons
        const btnAuto = parentEl.querySelector("#btn-toggle-auto");
        const btnManual = parentEl.querySelector("#btn-manual-press");
        
        if (btnAuto) {
            btnAuto.classList.toggle("success", isAuto);
            const iconSpan = btnAuto.querySelector("span");
            const textStrong = btnAuto.querySelector("strong");
            if (iconSpan) iconSpan.textContent = '';
            if (textStrong) textStrong.textContent = `AUTOMÁTICO: ${isAuto ? 'ON' : 'OFF'}`;
        }
        
        if (btnManual) {
            btnManual.classList.toggle("warning", isManualPressed);
            btnManual.classList.toggle("primary", !isManualPressed);
            btnManual.style.opacity = isAuto ? '0.3' : '';
            btnManual.style.pointerEvents = isAuto ? 'none' : '';
            btnManual.disabled = isAuto;
            
            const iconSpan = btnManual.querySelector("span");
            const textStrong = btnManual.querySelector("strong");
            if (iconSpan) iconSpan.textContent = '';
            if (textStrong) textStrong.textContent = isManualPressed ? 'BOMBEANDO...' : 'MANTENER PRESIONADO';
        }
    }

    renderProcess() {
        const progName = (this.state.program_name || "fibonacci").toLowerCase();
        
        // Update header label
        const activeNameEl = document.getElementById("process-active-name");
        if (activeNameEl) {
            let label = "FIBONACCI";
            if (progName === "semaforo") label = "SEMÁFORO";
            else if (progName.includes("compresor") && !progName.includes("ambos")) label = "COMPRESOR PSI";
            else if (progName.includes("ambos")) label = "SEMÁFORO + COMPRESOR";
            activeNameEl.textContent = label;
        }

        const container = document.getElementById("process-content");
        if (!container) return;

        // Check if we need a full initial layout redraw
        const currentActive = container.getAttribute("data-active-program");
        
        if (currentActive !== progName) {
            container.setAttribute("data-active-program", progName);
            
            if (progName === "semaforo") {
                const stateVal = this.state.memory[0] || 0;
                container.innerHTML = `
                    <div class="process-wrapper semaforo-wrapper">
                        ${this._renderSemaforoWidget(stateVal)}
                    </div>
                `;
            } 
            else if (progName.includes("compresor") && !progName.includes("ambos")) {
                const pressure = this.state.memory[0] || 0;
                const tankFill = this.state.memory[1] || 0;
                const compressorOn = this.state.compressor_on || false;
                
                container.innerHTML = `
                    <div class="process-wrapper compresor-wrapper">
                        ${this._renderCompresorWidget(pressure, tankFill, compressorOn, true)}
                    </div>
                `;
                this._bindCompressorEvents();
            }
            else if (progName.includes("ambos")) {
                const semaforoState = this.state.memory[5] || 0;
                const pressure = this.state.memory[0] || 0;
                const tankFill = this.state.memory[1] || 0;
                const compressorOn = this.state.compressor_on || false;

                container.innerHTML = `
                    <div class="process-wrapper ambos-wrapper" style="display: flex; gap: 20px; flex-wrap: wrap;">
                        <div class="ambos-panel semaforo-wrapper" style="flex: 1; min-width: 250px; display: flex; gap: 15px; align-items: flex-start;">
                            ${this._renderSemaforoWidget(semaforoState)}
                        </div>
                        <div class="ambos-divider" style="width: 1px; background: rgba(255,255,255,0.08); align-self: stretch;"></div>
                        <div class="ambos-panel compresor-wrapper" style="flex: 1; min-width: 280px; display: flex; gap: 15px; align-items: flex-start;">
                            ${this._renderCompresorWidget(pressure, tankFill, compressorOn, true)}
                        </div>
                    </div>
                `;
                this._bindCompressorEvents();
            }
            else if (progName === "custom") {
                container.innerHTML = `
                    <div class="custom-editor-container">
                        <div class="editor-header">
                            <span class="editor-title">Editor de Código ASM</span>
                            <select id="template-select" class="small-select">
                                <option value="">Cargar Plantilla...</option>
                                <option value="suma">Suma Simple</option>
                                <option value="bucle">Bucle Contador</option>
                            </select>
                        </div>
                        <textarea id="custom-code-input" class="custom-code-textarea" placeholder="; Escribe tu programa aquí&#10;LDI R1, 5&#10;LDI R2, 10&#10;ADD R1, R2&#10;OUT R1&#10;HLT" spellcheck="false"></textarea>
                        <div id="linter-warnings" class="linter-warnings-container"></div>
                        <div class="editor-actions">
                            <button id="btn-compile-load" class="ctrl-btn primary success">
                                Compilar & Inyectar
                            </button>
                            <span id="compile-status" class="compile-status"></span>
                        </div>
                    </div>
                `;

                const statusEl = document.getElementById("compile-status");
                const templateSelect = document.getElementById("template-select");
                const codeInput = document.getElementById("custom-code-input");
                const linterWarnings = document.getElementById("linter-warnings");
                
                codeInput.addEventListener("input", () => {
                    this._runLinter(codeInput.value, linterWarnings);
                });

                templateSelect.addEventListener("change", (e) => {
                    const val = e.target.value;
                    if (val === "suma") {
                        codeInput.value = `; Suma Simple\nLDI R1, 5     ; R1 = 5\nLDI R2, 7     ; R2 = 7\nADD R1, R2    ; R1 = R1 + R2 = 12\nOUT R1        ; Enviar R1 al puerto de salida\nHLT           ; Detener`;
                    } else if (val === "bucle") {
                        codeInput.value = `; Bucle Contador\nLDI R1, 10    ; R1 = 10 (limite)\nLDI R2, 1     ; R2 = 1 (decremento)\nLDI R3, 0     ; R3 = 0 (contador)\nADD R3, R2    ; R3++\nSUB R1, R2    ; R1--\nJZ 0x7        ; Si R1 == 0, saltar a HLT\nOUT R3        ; Mostrar contador\nJMP 0x3       ; Volver al loop\nHLT           ; Fin`;
                    }
                    this._runLinter(codeInput.value, linterWarnings);
                });

                this._runLinter(codeInput.value, linterWarnings);

                const btnCompile = document.getElementById("btn-compile-load");
                btnCompile.addEventListener("click", async () => {
                    const code = codeInput.value;
                    statusEl.textContent = "Compilando...";
                    statusEl.style.color = "var(--accent-amber)";
                    
                    try {
                        const response = await fetch("/api/compile", {
                            method: "POST",
                            body: code
                        });
                        
                        const data = await response.json();
                        
                        if (data.error) {
                            statusEl.textContent = "❌ " + data.error;
                            statusEl.style.color = "var(--accent-rose)";
                        } else {
                            statusEl.textContent = "✔ ¡Compilado e inyectado!";
                            statusEl.style.color = "var(--accent-emerald)";
                            this.updateState(data);
                        }
                    } catch (err) {
                        statusEl.textContent = "❌ Error de conexión con el compilador";
                        statusEl.style.color = "var(--accent-rose)";
                    }
                });
            }
            else {
                // Default: Fibonacci Visualizer
                container.innerHTML = `
                    <div class="process-wrapper fibonacci-wrapper">
                        <div class="fibonacci-spiral-art">
                            <svg class="spiral-art-svg" viewBox="0 0 100 100">
                                <path class="animated-spiral" d="M 50 50 A 1 1 0 0 1 50 49 A 1 1 0 0 1 51 50 A 2 2 0 0 1 50 52 A 3 3 0 0 1 47 50 A 5 5 0 0 1 50 45 A 8 8 0 0 1 58 50 A 13 13 0 0 1 50 63 A 21 21 0 0 1 29 50 A 34 34 0 0 1 50 16 A 55 55 0 0 1 105 50" 
                                      fill="none" stroke="var(--accent-cyan)" stroke-width="1.5" stroke-linecap="round"/>
                            </svg>
                        </div>
                        <div class="fib-info-container">
                            <div class="process-title">Secuencia de Fibonacci</div>
                            <div class="process-desc">Generando progresión exponencial de crecimiento natural.</div>
                            <div class="fib-sequence-tiles"></div>
                        </div>
                    </div>
                `;
            }
        }

        // Now perform fine-grained updates of values inside the active layout
        if (progName === "semaforo") {
            const stateVal = this.state.memory[0] || 0;
            this._updateSemaforoUI(container, stateVal);
        }
        else if (progName.includes("compresor") && !progName.includes("ambos")) {
            const pressure = this.state.memory[0] || 0;
            const tankFill = this.state.memory[1] || 0;
            const compressorOn = this.state.compressor_on || false;
            const isAuto = this.state.compressor_auto !== undefined ? this.state.compressor_auto : true;
            const isManualPressed = this.state.compressor_manual_pressed || false;
            
            this._updateCompressorUI(container, pressure, tankFill, compressorOn, isAuto, isManualPressed);
        }
        else if (progName.includes("ambos")) {
            const semaforoState = this.state.memory[5] || 0;
            const pressure = this.state.memory[0] || 0;
            const tankFill = this.state.memory[1] || 0;
            const compressorOn = this.state.compressor_on || false;
            const isAuto = this.state.compressor_auto !== undefined ? this.state.compressor_auto : true;
            const isManualPressed = this.state.compressor_manual_pressed || false;
            
            const semWrapper = container.querySelector(".semaforo-wrapper");
            const compWrapper = container.querySelector(".compresor-wrapper");
            
            this._updateSemaforoUI(semWrapper, semaforoState);
            this._updateCompressorUI(compWrapper, pressure, tankFill, compressorOn, isAuto, isManualPressed);
        }
        else if (progName === "fibonacci" || !progName) {
            const outputLog = this.state.output || [];
            const lastValues = outputLog.slice(-5).map(e => e.value);
            const tilesContainer = container.querySelector(".fib-sequence-tiles");
            
            if (tilesContainer) {
                let listHTML = `<div class="fib-empty">Esperando datos de salida...</div>`;
                if (lastValues.length > 0) {
                    listHTML = lastValues.map((val, idx) => {
                        const sizeScale = 40 + Math.min(60, (val / 233.0) * 60);
                        return `
                            <div class="fib-card" style="border-color: var(--stage-wb); animation-delay: ${idx * 50}ms;">
                                <div class="fib-spiral-square" style="width: ${sizeScale}px; height: ${sizeScale}px; background: color-mix(in srgb, var(--accent-cyan) ${10 + idx * 20}%, transparent)">
                                    <span class="fib-num-label">${val}</span>
                                </div>
                            </div>
                        `;
                    }).join('');
                }
                tilesContainer.innerHTML = listHTML;
            }
        }
    }

    _runLinter(code, containerEl) {
        if (!containerEl) return;
        const warnings = [];
        const lines = code.split("\n");
        const wordSize = this.state ? this.state.word_size : 8;
        const maxReg = (wordSize === 8) ? 3 : 7;
        const maxAddr = (wordSize === 8) ? 7 : 2047;

        for (let i = 0; i < lines.length; i++) {
            const rawLine = lines[i].trim();
            // Ignorar vacías o comentarios completos
            if (rawLine === "" || rawLine.startsWith(";")) continue;

            // Quitar comentarios al final de la instrucción
            const instPart = rawLine.split(";")[0].trim();
            const tokens = instPart.split(/[\s,]+/);
            if (tokens.length === 0 || !tokens[0]) continue;

            const op = tokens[0].toUpperCase();
            const validOps = ["NOP", "LDA", "STA", "MOV", "ADD", "SUB", "AND", "OR", "XOR", "LDI", "JZ", "JC", "JV", "JMP", "OUT", "HLT"];
            
            if (!validOps.includes(op)) {
                warnings.push(`Línea ${i + 1}: Instrucción desconocida "${op}".`);
                continue;
            }

            // Comprobar comas para instrucciones con múltiples operandos
            if (["MOV", "ADD", "SUB", "AND", "OR", "XOR", "LDI"].includes(op)) {
                if (!instPart.includes(",")) {
                    warnings.push(`Línea ${i + 1}: Falta coma en "${instPart}" (e.g. ${op} Rd, Rs).`);
                }
            }

            // Comprobar límites de registros
            for (let t = 1; t < tokens.length; t++) {
                const token = tokens[t];
                if (token.toUpperCase().startsWith("R")) {
                    const regIdx = parseInt(token.substring(1));
                    if (isNaN(regIdx) || regIdx < 0 || regIdx > maxReg) {
                        warnings.push(`Línea ${i + 1}: Registro inválido "${token}" (Límite R0-R${maxReg} en modo ${wordSize} bits).`);
                    }
                }
            }

            // Comprobar direccionamiento directo o indirecto de LDA/STA
            if (op === "LDA" || op === "STA") {
                if (tokens.length >= 2) {
                    const arg = tokens[1];
                    if (arg.startsWith("[") && arg.endsWith("]")) {
                        const inner = arg.substring(1, arg.length - 1).toUpperCase();
                        if (inner.startsWith("R")) {
                            const regIdx = parseInt(inner.substring(1));
                            if (isNaN(regIdx) || regIdx < 0 || regIdx > maxReg) {
                                warnings.push(`Línea ${i + 1}: Puntero indirecto inválido "${arg}" (Límite [R0]-[R${maxReg}] en modo ${wordSize} bits).`);
                            }
                        } else {
                            warnings.push(`Línea ${i + 1}: Dirección indirecta inválida "${arg}" (se espera [Rx]).`);
                        }
                    } else {
                        // Dirección directa
                        const val = parseInt(arg);
                        if (!isNaN(val)) {
                            if (val < 0 || val > maxAddr) {
                                warnings.push(`Línea ${i + 1}: Dirección "${arg}" fuera de rango (0-${maxAddr} en modo ${wordSize} bits).`);
                            }
                        }
                    }
                }
            }

            // Advertencia didáctica sobre RAW Hazards (LDA seguido de uso del registro R1)
            if (i > 0) {
                const prevLine = lines[i - 1].trim();
                if (prevLine !== "" && !prevLine.startsWith(";")) {
                    const prevInst = prevLine.split(";")[0].trim();
                    const prevTokens = prevInst.split(/[\s,]+/);
                    const prevOp = prevTokens[0].toUpperCase();
                    
                    if (prevOp === "LDA" && ["MOV", "ADD", "SUB", "AND", "OR", "XOR", "OUT"].includes(op)) {
                        const currentReadsR1 = tokens.slice(1).some(t => t.toUpperCase() === "R1");
                        if (currentReadsR1) {
                            warnings.push(`Línea ${i + 1}: Riesgo de Datos (RAW). LDA en línea ${i} carga R1, y esta instrucción lee R1 inmediatamente. Generará un Stall de 1 ciclo en hardware.`);
                        }
                    }
                }
            }
        }

        if (warnings.length > 0) {
            containerEl.style.display = "flex";
            containerEl.innerHTML = warnings.map(w => `<div class="linter-warning-item">${w}</div>`).join("");
        } else {
            containerEl.style.display = "none";
            containerEl.innerHTML = "";
        }
    }
}

// Instantiate GUI on page load
window.addEventListener("DOMContentLoaded", () => {
    window.gui = new ProcessorGUI();
});
