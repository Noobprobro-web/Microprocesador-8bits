# Microprocesador en SystemC

Simulador de un procesador segmentado con ALU, registros, memoria, programas de ejemplo y una interfaz web. El nombre histórico del repositorio es «Microprocesador 8bits»; la configuración incluida en `config.h` utiliza palabras de 16 bits.

## Contenido

- `Microprocesador 8bits/`: fuentes C++, encabezados, programas y bancos de prueba.
- `Microprocesador 8bits/web/`: interfaz HTML, CSS y JavaScript.
- [Documentación del hardware](Microprocesador%208bits/Documentacion.md).
- [Documentación de la interfaz y API](Microprocesador%208bits/Documentacion_Web.md).

## Configuración de desarrollo

El proyecto de Visual Studio utiliza C++20, el toolset `v145` y SystemC. El servidor utiliza WinSock2, por lo que esta configuración está orientada a Windows.

La configuración de SystemC incluida corresponde a **Debug | x64**. Instala y compila SystemC con una arquitectura y configuración compatibles antes de compilar el simulador. Las configuraciones restantes requieren sus propias rutas y bibliotecas compatibles.

Para indicar la ubicación de SystemC sin cambiar el archivo de proyecto:

- Define la variable de entorno `SYSTEMC_HOME` con la carpeta que contiene `src`, o pasa la propiedad MSBuild `SystemCRoot`.
- Si la biblioteca no está en `build\src\Debug`, pasa la propiedad `SystemCLibraryDir` con la carpeta que contiene `SystemC.lib`.
- El valor predeterminado de `SystemCRoot` conserva la ubicación `C:\systemc` del proyecto original.

Abre `Microprocesador 8bits.slnx` y selecciona **Debug | x64**. Para servir la interfaz, ejecuta el simulador con `Microprocesador 8bits/` como directorio de trabajo; el servidor lee los archivos de `web/` mediante rutas relativas y anuncia `http://localhost:8080`.

Los archivos `tb_*.cpp` son bancos de prueba individuales. Varios definen su propio `sc_main`; deben seleccionarse por separado al preparar una configuración de pruebas. El proyecto incluido utiliza la entrada de `sim_server.cpp`.

El repositorio guarda fuentes, documentación y configuración compartida. Las cachés del IDE, resultados de compilación y preferencias personales se excluyen mediante `.gitignore`.
