# Target code generation

The compiler reads the optimized quadruples and writes a C++ program. For `(=, 14, -, v1)`, it writes `v1 = 14LL;`. A `print` quadruple becomes a line that sends the value to the console. The `LL` suffix gives the generated C++ literal a wider integer type so arithmetic can be checked before it is stored.

The generator declares variables and temporaries at the top of the generated program. A label marks a place to jump to. An `if_false` instruction jumps when the condition is zero, and a `goto` instruction jumps every time. These jumps let the generated program choose a branch or repeat a loop.

MiniC `int` uses signed 32-bit storage and `float` uses C++ `double`. The generated program reports division by zero, integer overflow, and floating-point results that are not finite when it reaches those operations. The compiler reports an out-of-range literal during target code generation.

The compiler starts `g++` to build the C++ source. It saves `program.cpp` and `program.exe` in a new folder under `minic-build` in the current directory, then starts `program.exe` and shows its output. The executable can also run on its own.
