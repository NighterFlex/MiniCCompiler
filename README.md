# MiniCCompiler

MiniCCompiler is a C++ command-line compiler for Windows. It reads a MiniC source file, shows the requested compiler details, builds a Windows executable with MinGW `g++`, and runs that executable.

## Build and run

Use Windows PowerShell with MinGW `g++` on your PATH. Check that `g++ --version` works, then run these commands from the project folder.

~~~powershell
.\build.ps1
.\compiler.exe examples\intermediate.mc --all
~~~

Under **Program output**, you should see `14`. To compile your own program, replace the example with your `.mc` file. Put quotes around the path if it contains spaces.

Each successful build puts `program.cpp` and `program.exe` in a new folder under `minic-build` in the current directory. Use `--target` or `--all` to see the exact paths. You can also run the generated executable on its own.

### Worked example

This is the MiniC code in `examples/intermediate.mc`.

~~~text
int answer = 2 + 3 * 4;
print(answer);
~~~

The screenshot shows all six compiler phases and the final output, `14`.

![PowerShell running intermediate.mc with --all, showing all six compiler phases and program output 14](design/images/worked-example.png)

## MiniC playground

The playground lets you edit MiniC code and follow it through the six compiler phases. Here, the Optimized tab shows the instructions before and after optimization, and the program prints 14.

![MiniC playground showing the source code, instructions before and after optimization, and program output 14](design/images/ui-playground.png)

With Node.js 18 or later installed, run the following from the project folder after building the compiler.

~~~powershell
node .\UI\server.js
~~~

Open [the playground](http://127.0.0.1:8080) in your browser. See the [UI setup guide](UI/README.md) for details.

## Compiler phases

The pipeline follows a MiniC file through all six phases to the executable and its output.

![The six compiler phases from MiniC source through target code generation to program output](design/images/compilation-pipeline.png)

| Flag | What it shows |
|---|---|
| `--lex` | Tokens and the list of identifier names found in the file |
| `--parse` | The syntax tree that groups tokens into statements and expressions |
| `--semantic` | Checked types and the symbol table that identifies variables |
| `--ir` | Intermediate instructions, shown as four-part rows called quadruples |
| `--opt` | The instruction list after optimization |
| `--target` | Generated C++ and the paths to the output files |
| `--all` | All six phases |

The flag selects what you see. For example, `.\compiler.exe examples\intermediate.mc --lex` shows the lexer’s work and then runs the program. Use `.\compiler.exe --help` to list the flags.

## Compiler design

### Architecture

The command-line driver connects the compiler modules. The back end calls MinGW g++ to build the executable, then runs it.

![Compiler architecture showing the command-line driver, front end, intermediate code modules, back end, and Windows tools](design/images/compiler-architecture.png)

### DFA scanner

The scanner reads one character at a time. The arrows show how it recognizes words, numbers, strings, and comments.

![DFA scanner transition diagrams for words, numbers, quoted strings, and slash or comment handling](design/images/scanner-dfa.png)

## MiniC basics

Declare variables with `int` or `float` and assign them with `=`. MiniC supports arithmetic, comparisons, and powers with `^`. Integer division drops the fractional part. A floating-point input keeps the fraction, so `3 / 2` gives `1` and `3 / 2.0` gives `1.5`.

Use braces for `if`, `else`, and `while` bodies. `print` accepts a numeric expression or a quoted string. End each declaration, assignment, and print statement with a semicolon.

~~~text
int count = 3;
while (count > 0) {
    print(count);
    count = count - 1;
}
~~~

## Project layout

| Path | Contents |
|---|---|
| `src/` | C++ modules for the six phases and the Windows executable runner |
| `examples/` | MiniC input files for demonstrations and error checks |
| `design/` | Notes on the language, compiler phases, and intermediate instructions |
| `POWERSHELL.md` | Build, run, and test commands |

See [POWERSHELL.md](POWERSHELL.md) for the test commands and examples with errors. The [workflow diagram](design/workflow.md) shows how the phases fit together. The [target code notes](design/target.md) explain how the executable is made.
