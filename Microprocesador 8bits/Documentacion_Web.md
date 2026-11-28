# 🌐 Manual Técnico de Integración y Frontend Web (muProcessor GUI)

Este documento detalla la arquitectura de software de la interfaz web interactiva y su integración de alto rendimiento con el simulador de hardware en C++ (**SystemC**) mediante una API REST local y un servidor TCP socket ultraligero.

---

## 1. 📐 Arquitectura de Integración General

La solución está construida bajo un modelo **Cliente-Servidor desacoplado** de alto rendimiento. El núcleo de simulación SystemC corre de forma nativa en C++ (backend), y expone su estado interno en tiempo real a una interfaz gráfica rica e interactiva en HTML5/CSS3/JavaScript (frontend) a través de sockets TCP locales.

```mermaid
sequenceDiagram
    participant Web as Navegador Web (app.js)
    participant Server as Servidor TCP (sim_server.cpp)
    participant CPU as Núcleo SystemC (computer_top)

    Web->>Server: GET /api/state (Petición inicial, versión=0)
    Server-->>Web: Retorna estado inmediatamente (versión=V)
    
    loop Long Polling Reactivo
        Web->>Server: GET /api/state?version=V
        Note over Server: Bloquea hasta 250ms o hasta que sim_version > V
        Server->>CPU: Bloquear mutex y extraer estado (si hay cambios)
        CPU-->>Server: Retornar variables físicas
        Server-->>Web: Responder JSON optimizado (5 KB, versión=V+N)
        Web->>Web: Actualización DOM In-Place (Sin parpadeo)
    end
```

---

## 2. 🖥️ Servidor TCP Minimalista WinSock2 (`sim_server.cpp`)

Para evitar dependencias pesadas de terceros, el backend de C++ implementa su propio servidor HTTP síncrono minimalista basado en la API nativa **WinSock 2** de Windows.

### Detalles de Implementación:
* **Concurrencia y Sincronización (`std::mutex sim_mutex`)**: El hilo de simulación SystemC y el hilo del servidor de red acceden a los mismos recursos del procesador. Para evitar condiciones de carrera (race conditions), se utiliza un mutex compartido. Cada petición de red bloquea temporalmente el hilo de simulación mediante un `lock_guard<std::mutex>` para leer o alterar de forma segura los registros, la memoria RAM o el estado del reloj.
* **Control de Simulación Asíncrona**: El servidor administra el ciclo de ejecución continuo (`RUNNING`). Si el usuario presiona "PLAY", se inicia un bucle de simulación asíncrono en C++ que avanza el reloj SystemC a la velocidad seleccionada (Hz) y calcula la física del semáforo y del compresor de forma paralela.

---

## 3. 💾 Serialización de Estado y Optimización JSON (`state_exporter.h`)

Uno de los mayores desafíos de ingeniería fue habilitar la simulación en tiempo real sin lag en el modo de 16 bits. En este modo, el procesador cuenta con **$65536$ palabras de memoria RAM**. Una serialización JSON ingenua de toda la memoria y el desensamblador de programa generaba respuestas HTTP de **más de 4 Megabytes**, congelando el navegador web en cada consulta.

### Técnicas de Optimización Premium Aplicadas:
1. **Serialización Acotada de Memoria RAM (Top-256)**: Dado que el frontend web solo muestra las primeras direcciones del mapa de memoria en su rejilla visual, el exportador en C++ limita la exportación JSON a las primeras **256 posiciones** de memoria RAM (reduciendo el tamaño en un 99.6%).
2. **Filtrado Activo del PC para Instrucciones**: El desensamblador dinámico en C++ solo exporta las líneas de código ensamblador no vacías (con opcodes válidos) y aquellas situadas en un radio estrecho de $\pm 5$ instrucciones alrededor del Program Counter (`PC`) actual.
3. **Resultado**: Reducción drástica del tamaño del JSON de **>4 MB a solo ~5 KB** (una reducción de 1000 veces). El canal de comunicación queda libre y la simulación fluye a máxima velocidad de forma sedosa.

---

## 4. 🔌 Especificación de la API REST

El servidor web corre en `http://localhost:8080` y responde a los siguientes endpoints REST:

* **`GET /api/state?version=[X]`**: Devuelve el JSON completo con el estado físico actual del microprocesador (registros, ALU, banderas, pipeline, RAM acotada, CPI, ciclos, etc.). Si se proporciona el parámetro `?version=X` igual a la versión actual en el backend, la petición se bloquea (Long Polling) hasta por 250ms o hasta que ocurra un tick de reloj en el procesador. Esto reduce a 0% el uso de CPU cuando la simulación está en pausa.
* **`POST /api/step`**: Avanza exactamente **1 ciclo de reloj completo** en la simulación SystemC.
* **`POST /api/reset`**: Fuerza un reset físico de hardware (pone la señal de reset en `true`, corre 10 ns, limpia los registros y reinicia el programa actual).
* **`POST /api/load-program?name=[nombre]`**: Detiene la ejecución y carga dinámicamente en la caché de instrucciones el binario predefinido seleccionado (`fibonacci`, `semaforo`, `compresor`, `ambos`).
* **`POST /api/toggle-auto`**: Alterna el estado del compresor entre modo automático (controlado por la CPU) y manual.
* **`POST /api/manual-press?press=1|0`**: Envía un pulso manual al compresor (1 = presionado, 0 = liberado), emulando los eventos de mouse `mousedown`/`mouseup` y gestos táctiles.
* **`POST /api/compile`** (Body: Texto ASM): Endpoint del compilador/ensamblador personalizado. Toma el texto plano del editor web, lo tokeniza línea por línea, valida la sintaxis, ensambla los opcodes e inmediatos al vuelo, y los inyecta directamente en la caché de instrucciones del procesador segmentado, reseteando la simulación al instante.

---

## 5. 🎨 Frontend Dashboard Moderno (`web/app.js` & `web/style.css`)

El panel de control visual está diseñado con las mejores prácticas de desarrollo frontend moderno, ofreciendo una experiencia altamente interactiva y de primera calidad.

### 5.1. Estética Premium e Interfaz Reactiva
* **Diseño Glassmorphic**: Utiliza fondos oscuros semi-transparentes (`rgba`), filtros de desenfoque de fondo (`backdrop-filter: blur()`), bordes finos brillantes y sombras de colores armónicos (HSL) para dar una sensación de profundidad y tecnología futurista.
* **Micro-animaciones CSS**: Las luces de las etapas del pipeline, los ledes de los semáforos, los pistones del compresor y el bus de salida de datos cuentan con transiciones suaves de color y escala que reaccionan con dinamismo a cada ciclo de instrucción.

### 5.2. Motor de Actualización Fina del DOM (In-Place Updates)
Para evitar el parpadeo de pantalla y la pérdida de interacción (como clics de botones que se cancelan a mitad del gesto), el motor visual en `web/app.js` evita reescribir bloques completos con `innerHTML` en cada ciclo de sondeo de 100ms.
* **Actualización Fina**: Se realiza una selección puntual de los nodos DOM mediante selectores específicos (por ejemplo: `this.dom.flagZ.classList.toggle("active", state.flags.Z)` o `element.textContent = formattedValue`). Esto reduce drásticamente el consumo de CPU del navegador y asegura que los botones táctiles y gestos se sientan sumamente responsivos.

### 5.3. Formateo de Datos Dinámico al Vuelo (ALU y Registros)
Tanto la ALU como la rejilla de los 8 registros de la CPU responden al unísono a un selector de formato en el panel principal. El usuario puede alternar instantáneamente entre:
* **HEX**: Hexadecimal formateado en 16 bits (ej. `0x00FA`).
* **DEC**: Valor entero decimal correspondiente (ej. `250`).
* **BIN**: Binario completo de 16 bits segmentado en bloques de 4 bits para legibilidad (ej. `0000 0000 1111 1010`).

### 5.4. Renderizado Inteligente Lado a Lado (Side-by-Side)
El frontend web lee dinámicamente la configuración activa.
* **Filtros por Bits**: Si la CPU reporta `word_size = 4`, el dropdown de la interfaz web oculta automáticamente todos los programas complejos no compatibles.
* **Visualización Dual**: Cuando se ejecuta el programa cooperativo `"Ambos"`, la interfaz web detecta el nombre del programa y renderiza de forma adaptativa los dos widgets (el Semáforo leyendo de `DM[5]` y el compresor regulando `DM[0]` y `DM[1]`) en columnas paralelas, compartiendo la pantalla de simulación en perfecta sintonía.

### 5.5. Dialogo de HALT Dismissible
Cuando se ejecuta la instrucción `HLT`, la interfaz muestra un overlay blurreado muy elegante informando de la detención. 
* Gracias al flag virtual `haltDismissed`, el usuario puede hacer clic en **`Ver Estado Final`**. Esto oculta el aviso emergente y detiene el refresco visual dinámico de forma inteligente, permitiéndole al usuario interactuar y analizar el estado exacto de registros y ALU sin forzar un reinicio prematuro.

### 5.6. Mapa de Calor de Memoria (RAM Heatmap)
Añadimos destellos de opacidad dinámicos en la visualización de la memoria de datos (RAM). El frontend lee de la simulación los vectores `"mem_reads"` y `"mem_writes"` que representan las celdas accedidas por la instrucción en curso:
* **Lectura (`LDA`)**: Provoca un destello de color **azul cian traslúcido** (`--accent-cyan`) con una sombra difuminada suave.
* **Escritura (`STA`)**: Provoca un destello de color **rosa/rojo traslúcido** (`--accent-rose`) con sombra difuminada suave.
* Las celdas regresan progresivamente a su estado normal a través de transiciones CSS de desvanecimiento suave (`transition: background-color 1.5s cubic-bezier(0.1, 0.8, 0.3, 1)`).

### 5.7. Linter Didáctico en el Editor ASM
El editor de código para programas personalizados (`custom`) implementa un analizador estático en Javascript que realiza comprobaciones lógicas al vuelo a medida que el usuario escribe:
* **Límites de Registros**: Alerta si se usan registros fuera de rango (ej. `R4` o superior en modo de 8 bits, o `R8` o superior en modo de 16 bits).
* **Límites de Direcciones**: Alerta si la dirección directa excede el tamaño físico de la memoria.
* **Comprobación de Sintaxis**: Advierte si faltan comas separadoras entre los operandos de destino y fuente (e.g. `ADD R1 R2` en lugar de `ADD R1, R2`).
* **Riesgos de Datos (RAW Hazards)**: Detecta dependencias críticas como una lectura del registro R1 justo después de una carga de memoria (`LDA`) que modifica R1, explicando al usuario de forma educativa que esta instrucción generará un stall automático de 1 ciclo en hardware.
