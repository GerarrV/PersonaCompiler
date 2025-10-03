# PersonaCompiler

PersonaCompiler compila programas escritos en PersonaLang (un lenguaje con temática Persona) a C (genera un archivo `.c`). El compilador está implementado en C++17 con CMake.

## Características
- Lexer: tokens para palabras clave, identificadores, literales, operadores y símbolos.
- Parser: construye un AST con declaraciones, asignaciones, condicionales `TV(...) shadow(...)`, bucles `junes(...)`, funciones `arcana ... adachi ...` y expresiones.
- Semántica: chequeo básico de símbolos y tipos.
- Generación de código: emite `.c` ejecutable (compilable con GCC/Clang/MSVC). Las expresiones usadas como sentencia se imprimen en consola.
- Errores claros: léxicos, sintácticos y semánticos.

## Sintaxis
- Variables: `persona x = 10;`
- If/else: `TV (x > 0) { ... } shadow { ... }`
- While: `junes (i < 10) { ... }`
- Funciones: `arcana suma(a, b) { adachi a + b; }`
- Comentarios: `// ...`

Los tipos soportados: `int`, `float`, `string`, `bool`.

## Compilación del compilador (CMake)
```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

En Windows con Visual Studio/MSVC, puedes usar el mismo flujo anterior o abrir la carpeta con soporte CMake.

## Uso
Compilar un archivo `.plang` a C y luego compilar el `.c` generado:

```bash
./persona_compiler ../examples/hello.plang -o out.c

# Compilar el C generado (GCC/Clang)
cc -std=c11 -O2 out.c -o out
./out
```

Windows (MSVC):
```bat
persona_compiler ..\examples\hello.plang -o out.c
cl /O2 out.c
out.exe
```

## Ejemplo (`examples/hello.plang`)
```
persona x = 3;
persona y = 4;
arcana suma(a, b) {
  adachi(a + b);
}
TV (x < y) {
  persona z = suma(x, y);
  z; // imprime 7
} shadow {
  0; // imprime 0 si no se cumple
}
```

