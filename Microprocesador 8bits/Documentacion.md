# 📖 Manual Técnico de Hardware del Microprocesador Segmentado SystemC

Este documento proporciona una especificación técnica de nivel de ingeniería para la arquitectura interna del microprocesador segmentado de 5 etapas desarrollado en **SystemC**. Detalla el diseño físico, el funcionamiento lógico de sus etapas, el conjunto de instrucciones (ISA), la gestión avanzada de riesgos de pipeline (Hazards) y la escalabilidad multiresolución, finalizando con un análisis crítico de pros, contras y mejoras futuras.

---

## 1. ⚙️ Filosofía de Diseño y Arquitectura General

El microprocesador está diseñado bajo el paradigma **RISC** (Reduced Instruction Set Computer) con una arquitectura **Harvard simplificada** (memoria de instrucciones y memoria de datos separadas). Todo el hardware se simula de forma concurrente y precisa a nivel de ciclo de reloj utilizando **SystemC 3.0.2**, lo que permite modelar compuertas, registros y buses con la máxima fidelidad al silicio real.

### Parámetros Principales de Diseño:
* **Segmentación Estricta**: Estructura de pipeline de 5 etapas para maximizar la frecuencia de reloj.
* **Ancho de Palabra Dinámico (`WORD_SIZE`)**: Escalabilidad nativa que permite reconfigurar todo el procesador (buses, ALU, registros y memoria) a **4, 8 o 16 bits** cambiando una única constante de compilación.
* **Control Hazards & Data Hazards**: Lógica combinacional integrada para detectar colisiones de datos y saltos en vuelo, protegiendo la integridad de la ejecución.

---

## 2. 🔀 Arquitectura del Pipeline de 5 Etapas

La ejecución de cada instrucción se divide en 5 etapas secuenciales. Entre cada etapa existen registros de acoplamiento (**Pipeline Latches**: `IF/ID`, `ID/EX`, `EX/MEM`, `MEM/WB`) que capturan el estado de los buses en el flanco de subida del reloj (`clk.pos()`), permitiendo que hasta 5 instrucciones se procesen de forma simultánea.

```mermaid
graph LR
    subgraph IF [Etapa IF]
        PC[Program Counter] --> IC[Instruction Cache]
    end
    subgraph ID [Etapa ID]
        IC --> DEC[Decoder]
        DEC --> RF[Register File]
        DEC --> HD[Hazard Unit]
    end
    subgraph EX [Etapa EX]
        RF --> ALU[ALU]
        ALU --> FLG[Flags Reg]
    end
    subgraph MEM [Etapa MEM]
        ALU --> RAM[Data Memory]
    end
    subgraph WB [Etapa WB]
        RAM --> MUX[Mux WB]
        ALU --> MUX
        MUX -->|Writeback| RF
    end
    
    style IF fill:#ffe4e6,stroke:#f43f5e,stroke-width:2px
    style ID fill:#fef3c7,stroke:#d97706,stroke-width:2px
    style EX fill:#ecfdf5,stroke:#10b981,stroke-width:2px
    style MEM fill:#eff6ff,stroke:#2563eb,stroke-width:2px
    style WB fill:#faf5ff,stroke:#8b5cf6,stroke-width:2px
```

### 2.1. IF — Instruction Fetch (Búsqueda de Instrucción)
* **Responsabilidad**: Obtener la siguiente instrucción binaria desde la caché de instrucciones (`Instruction_Cache`).
* **Componentes**: 
  * `Program_Counter (PC)`: Registro de acoplamiento que almacena la dirección de la instrucción actual.
  * Multiplexor de PC: Selecciona entre `PC + 1` (ejecución secuencial) o la dirección de salto (`jump_addr`) si hay un salto condicional confirmado o un salto incondicional en vuelo.
* **Pipeline Latch (IF/ID)**: Guarda la instrucción leída (`instr`), el `PC + 1` y un bit de validez (`valid`) para gestionar flushes.

### 2.2. ID — Instruction Decode (Decodificación y Registros)
* **Responsabilidad**: Interpretar el patrón binario de la instrucción, leer los operandos del Register File y extender el signo del valor inmediato.
* **Componentes**:
  * `Decoder`: Lógica combinacional que extrae el `OpCode`, los índices de registros fuente (`rs1`, `rs2`) y destino (`rd`), y la dirección/inmediato (`addr` / `imm`).
  * `Register File`: Contiene 8 registros físicos de 16 bits. Cuenta con 2 puertos de lectura asíncronos (los datos se leen al instante de presentar los índices) y 1 puerto de escritura síncrono.
  * `Hazard Detection Unit`: Compara los registros fuente con el registro destino de las instrucciones en las etapas `EX` y `MEM` para detectar dependencias de datos de tipo RAW (Read After Write). Si detecta un riesgo, desactiva las señales de control de IF/ID para inyectar una "burbuja" (`stall`) y congela el avance del `PC`.
* **Pipeline Latch (ID/EX)**: Propaga todas las señales de control del procesador (reg_wr, mem_wr, mem_rd, alu_op, etc.) y los valores de datos leídos.

### 2.3. EX — Execution (Ejecución y ALU)
* **Responsabilidad**: Realizar la operación aritmética o lógica especificada y calcular las banderas lógicas de estado.
* **Componentes**:
  * `ALU`: Unidad central que procesa los operandos `A` y `B`. El operando `A` siempre proviene del registro `rs1` (que por defecto coincide con `rd`). El operando `B` puede venir de un registro `rs2` o del valor inmediato extendido por el decodificador (`alu_src` mux).
  * `Flags Register`: Almacena de forma síncrona el estado de los flags de la ALU en la etapa de ejecución:
    * **Zero (Z)**: Se activa si el resultado de la ALU es exactamente 0.
    * **Carry (C)**: Se activa si hay un acarreo/préstamo del bit más significativo en sumas/restas.
    * **Overflow (V)**: Indica desbordamiento aritmético con signo.
    * **Negative (N)**: Es idéntica al bit más significativo (`MSB`) del resultado, indicando valor menor a cero.
    * **Half-Carry (H)**: Se activa si hay acarreo en la frontera del nibble medio, crucial para el control del compresor.
* **Pipeline Latch (EX/MEM)**: Propaga el resultado de la ALU, el registro destino y el dato a escribir en memoria.

### 2.4. MEM — Memory Access (Acceso a Memoria)
* **Responsabilidad**: Interactuar con la memoria de datos (`Data_Memory`) si la instrucción lo requiere.
* **Operaciones**:
  * **Escritura (`STA`)**: Si `mem_wr` está activo, escribe el contenido del registro `rs2` en la dirección de RAM especificada por el resultado de la ALU.
  * **Lectura (`LDA`)**: Si `mem_rd` está activo, lee el dato de la dirección de RAM especificada y lo coloca en el bus de salida de memoria.
  * En cualquier otra instrucción, el resultado de la ALU simplemente pasa de largo hacia la siguiente etapa.
* **Pipeline Latch (MEM/WB)**: Propaga el dato leído de memoria y el resultado de la ALU.

### 2.5. WB — Writeback (Escritura en Registros)
* **Responsabilidad**: Guardar el resultado final en el registro destino del `Register File`.
* **Multiplexor de WB**: Selecciona entre el dato leído de la memoria de datos (para `LDA`) o el resultado directo de la ALU (para operaciones aritméticas, lógicas y `LDI`), inyectándolo de vuelta en el flanco de subida del reloj.

---

## 3. 🎯 El Conjunto de Instrucciones (ISA - Instruction Set Architecture)

El microprocesador cuenta con un conjunto de instrucciones simplificado de **16 OpCodes** binarios codificados en los 4 bits más significativos de la palabra de instrucción.

### Formatos de Instrucción (Distribución de Bits):
* **Tipo R (Registro-Registro)**: `[OpCode (4b)] | [Rd (2-6b)] | [Rs (2-6b)]`
* **Tipo I (Inmediato)**: `[OpCode (4b)] | [Rd (2-6b)] | [Imm (2-6b)]`
* **Tipo J (Salto y Memoria)**: `[OpCode (4b)] | [Addr (4-12b)]`

### Tabla del Set de Instrucciones:

| OpCode (4 bits) | Mnemónico | Tipo | Operación Realizada | Flags Afectados |
|-----------------|-----------|------|---------------------|-----------------|
| `0000` (0x0) | **NOP** | R | Ninguna operación (pasa de largo) | Ninguno |
| `0001` (0x1) | **LDA** | J | `R1 = DM[addr]` (Carga acumulador en R1) | Ninguno |
| `0010` (0x2) | **STA** | J | `DM[addr] = R1` (Guarda acumulador R1 en RAM) | Ninguno |
| `0011` (0x3) | **MOV** | R | `Rd = Rs` (Copiar registro fuente a destino) | Ninguno |
| `0100` (0x4) | **ADD** | R | `Rd = Rd + Rs` (Suma con signo) | Z, C, V, N, H |
| `0101` (0x5) | **SUB** | R | `Rd = Rd - Rs` (Resta con signo: `Rd + (~Rs + 1)`) | Z, C, V, N, H |
| `0110` (0x6) | **AND** | R | `Rd = Rd & Rs` (Y lógico bit a bit) | Z, N |
| `0111` (0x7) | **OR** | R | `Rd = Rd \| Rs` (O lógico bit a bit) | Z, N |
| `1000` (0x8) | **XOR** | R | `Rd = Rd ^ Rs` (O exclusivo bit a bit) | Z, N |
| `1001` (0x9) | **LDI** | I | `Rd = Imm` (Carga inmediata de constantes) | Ninguno |
| `1010` (0xA) | **JMP** | J | `PC = Addr` (Salto absoluto incondicional) | Ninguno |
| `1011` (0xB) | **JZ** | J | `if Z == 1: PC = Addr` (Saltar si resultado es cero) | Ninguno |
| `1100` (0xC) | **JC** | J | `if C == 1: PC = Addr` (Saltar si hay acarreo/préstamo) | Ninguno |
| `1101` (0xD) | **JV** | J | `if V == 1: PC = Addr` (Saltar si hay desborde) | Ninguno |
| `1110` (0xE) | **OUT** | R | `BUS_OUT = Rd` (Envía el registro al bus de salida) | Ninguno |
| `1111` (0xF) | **HLT** | R | Detiene el avance físico de la simulación | Ninguno |

---

## 4. 💾 Registros y Memoria Física

* **Registro R0 Hardwired**: En el Register File, cualquier lectura de `R0` siempre devuelve `0`. Cualquier escritura en `R0` es ignorada por el hardware. Esto provee una fuente constante de cero absoluto, ideal para comparaciones, limpiezas de registros y direccionamiento base.
* **Data Memory Regulada**: El direccionamiento es lineal. Las primeras posiciones están reservadas por convención de hardware para la integración con los sensores físicos simulados en el backend:
  * `DM[0]`: Sensor de Presión del Compresor (0 a 180 PSI).
  * `DM[1]`: Sensor de Nivel de Llenado del Tanque (0% a 100%).
  * `DM[4]`: Estado del Compresor (1 = Bombear, 0 = Apagado).
  * `DM[5]`: Estado de Luces del Semáforo (0 = Rojo, 1 = Verde, 2 = Amarillo).

---

## 5. ⚠️ Gestión de Riesgos de Pipeline (Hazards)

Al segmentar la CPU, surgen problemas físicos por instrucciones adyacentes que interfieren entre sí. Nuestro microprocesador implementa soluciones avanzadas para cada uno:

### 5.1. Data Hazards (Riesgos de Datos - RAW)
Ocurre cuando una instrucción lee un registro antes de que la instrucción anterior termine de escribirlo en WB.
* **Solución por Stall (Burbuja)**: La unidad de Hazard en `ID_Stage` detecta si el registro destino de una instrucción en ejecución (`ex_rd` o `mem_rd`) coincide con un registro fuente (`rs1`, `rs2`) de la instrucción en decodificación. Si esto ocurre, activa la señal `stall_out`, lo que provoca que:
  1. Se congele el Program Counter (`PC`).
  2. Se congele el latch `IF/ID` para re-analizar la instrucción.
  3. Se inyecten bits en cero (`NOP`) hacia la etapa `EX` (generando una burbuja de 1 ciclo).

### 5.2. Control Hazards (Riesgos de Control - Branch Penalty)
Ocurre cuando se procesa un salto (`JMP`, `JZ`, `JC`, `JV`). El procesador no sabe a dónde saltar hasta que la instrucción se decodifica (en `ID` para saltos incondicionales) o se evalúa el flag de la ALU (en `EX` para condicionales). Las instrucciones cargadas secuencialmente detrás del salto en el pipeline se vuelven inválidas.
* **Solución por Flush (Vaciado)**: Si el salto es exitoso, la unidad de control activa la señal `flush_out`, la cual invalida por completo el contenido del latch `IF/ID` en el siguiente flanco de reloj (convirtiendo las instrucciones erróneas cargadas en meros `NOP` inofensivos), evitando que alteren los registros o la memoria.

### 5.3. Reenvío de Banderas (Flags Forwarding) y Resolución Temprana de Saltos
* **Resolución en ID**: Para minimizar la penalización de saltos (Branch Penalty), la evaluación de todas las bifurcaciones (`JZ`, `JC`, `JV`, `JMP`) se realiza directamente en la etapa de Decodificación `ID`.
* **Flags Forwarding**: Diseñamos una red de reenvío de banderas en tiempo real. La etapa `ID` recibe directamente las banderas lógicas calculadas de forma combinacional en `EX` (si la instrucción en ejecución escribe flags), del latch `EX/MEM` o de `MEM/WB`, resolviendo el salto condicional al instante con el estado lógico más actualizado.
* **Resultado**: Se elimina el 100% de los `NOP` de banderas obligatorios en el código ensamblador, aumentando la densidad del código e incrementando el rendimiento (IPC).

---

## 6. 📐 Escalabilidad Multiresolución (4, 8 y 16 Bits)

El microprocesador demuestra una versatilidad extrema a través del cálculo matemático automático de sus buses según la constante principal `#define WORD_SIZE`:

$$\text{ADDR\_SIZE} = \text{WORD\_SIZE}$$

$$\text{MEM\_DEPTH} = 2^{\text{ADDR\_SIZE}}$$

$$\text{ALU\_WIDTH} = \text{WORD\_SIZE} + 1 \quad \text{(Para cálculo de Carry)}$$

### Distribución Dinámica de Instrucción:
El tamaño disponible para registros e inmediatos cambia drásticamente para mantener el formato de instrucción empaquetado en una sola palabra:

* **Modo 4 Bits**:
  * Instrucción de 4 bits: `[OpCode: 4 bits]`. Solo admite `NOP` y saltos secuenciales implícitos. `MEM_DEPTH` limitado a 16 palabras. Solo corre Fibonacci básico.
* **Modo 8 Bits**:
  * Instrucción de 8 bits: `[OpCode: 4b] | [Rd: 2b] | [Rs/Imm: 2b]`.
  * Registros direccionables: 4 (`R0` a `R3`).
  * Inmediatos directos: `0` a `3` (Módulo 8 en decodificador físico).
* **Modo 16 Bits**:
  * Instrucción de 16 bits: `[OpCode: 4b] | [Rd: 6b] | [Rs/Imm: 6b]`.
  * Registros direccionables: 8 físicos en hardware.
  * Inmediatos directos: **`0` a `63`** (Módulo 8 en decodificador físico corregido).

---

## 7. 🔀 Multitarea Cooperativa en 16 Bits

En el modo de 16 bits, el microprocesador aprovecha el amplio espacio de direccionamiento de 12 bits de salto y la disponibilidad de registros para ejecutar el programa **`Ambos`**.

Se trata de un único hilo de ejecución que realiza **Multitarea Cooperativa**. En cada iteración del bucle secuencial, el procesador procesa una rebanada de tiempo del Semáforo (usando un contador de ciclos físico) y, a continuación, procesa de forma cooperativa una rebanada de tiempo de la histéresis del Compresor, guardando sus estados lógicos en celdas de RAM independientes para que el servidor web los instrumente en widgets paralelos side-by-side.

---

## 8. 📊 Análisis Crítico: Pros, Contras, Limitaciones y Mejoras

Como toda arquitectura computacional, el diseño presenta balances de ingeniería.

### 👍 Pros (Fortalezas):
1. **Modularidad Absoluta**: SystemC permite simular el procesador como módulos de silicio modulares reales, aislados y altamente testeables.
2. **Escalabilidad de Palabra Elegante**: Rediseñar la CPU de 8 a 16 bits no requiere cambiar un solo componente físico, solo alterar una constante. Las máscaras lógicas se autocalculan por código.
3. **Control de Hazards Robusto**: El procesador cuenta con reenvío de datos y reenvío de banderas en caliente, eliminando la gran mayoría de stalls y flushes por dependencias.
4. **Bajo Consumo de Datos**: El tamaño reducido del JSON serializado permite tasas de refresco de 100 ms sin lag apreciable.

### 👎 Contras (Debilidades):
1. **Burbujas en el Pipeline (Stall Penalty)**: En caso de dependencias de flujo que no puedan ser resueltas por reenvío (como una lectura de memoria seguida de un uso inmediato), la inyección de `NOP` detiene la ejecución, reduciendo el IPC.
2. **Pérdida por Salto (Branch Penalty)**: Cada salto erróneamente predicho vacía la instrucción cargada en el pipeline, resultando en una penalización de 1 ciclo.

### 🚫 Limitaciones Físicas:
1. **No posee soporte de Interrupciones**: La CPU no puede reaccionar a eventos asíncronos externos en tiempo real; depende enteramente de sondeo activo (`polling`) en el código.
2. **Sin Unidad de Punto Flotante (FPU)**: Todas las operaciones matemáticas están estrictamente limitadas a enteros con/sin signo.
3. **Registros Limitados por Ancho de Instrucción**: Aunque el procesador en 16 bits puede codificar hasta 64 registros, físicamente solo se implementaron 8 para no incrementar la complejidad del silicio virtual.

### 🌟 Mejoras y Avances de Hardware Implementados:
1. **Unidad de Forwarding/Bypassing de Datos (EX Stage)**: Si una instrucción requiere el valor de un registro que está siendo modificado por la instrucción anterior (en `EX/MEM` o `MEM/WB`), el hardware cortocircuita el bus de datos y lo inyecta directamente como operando a la ALU, **eliminando stalls por dependencias RAW de registros**.
2. **Direccionamiento Registro-Indirecto Generalizado (`[Rs]`)**: Implementamos direccionamiento indirecto completo por punteros utilizando la dirección con bit MSB activo. Permite a **cualquier registro** (`R0-R7` en 16 bits, `R0-R3` en 8 bits) servir como puntero para lecturas/escrituras en memoria (ej: `LDA [R3]` y `STA [R1]`). Esto facilita la implementación de arrays, pilas y colas dinámicas.
3. **Reenvío de Banderas (Flags Forwarding)**: Conecta los flags combinacionales de la ALU en `EX`, o de los buffers en `MEM` y `WB` directamente al bloque de decisión de bifurcación en `ID`. Esto elimina por completo el delay slot (`NOP` obligatorio) después de comparar/restar valores antes de saltar.
4. **Predicción Estática de Saltos (BTFNT)**: Implementamos predicción estática de saltos (*Backward Taken, Forward Not Taken*) en la etapa `IF`. Los saltos hacia atrás se predicen tomados y los hacia adelante no. Esto reduce la penalización de salto a **0 ciclos de reloj** en predicciones correctas, y solo 1 ciclo en caso de predicción fallida (gracias a la detección rápida y el flush en `ID`).

### 🚀 Mejoras Propuestas para el Futuro:
1. **Predicción Dinámica de Saltos**: Incorporar un buffer de predicción de saltos de 1 bit o 2 bits (Branch Target Buffer) para mejorar las tasas de acierto en saltos dinámicos.
2. **Instrucciones de Saltos Relativos**: Permitir saltos relativos al PC actual (`JR`) para generar código de programa reubicable.
3. **Unidad de Interrupciones Básica**: Soporte para interrupciones vectorizadas simples que permitan manejar periféricos y sensores de forma reactiva sin polling continuo.
