# MiniCCompiler PowerShell commands

## Open the project and build

~~~powershell
Set-Location 'E:\repos\MiniCCompiler'
.\build.ps1
.\compiler.exe --help
~~~

`Set-Location` opens the project folder, `build.ps1` creates `compiler.exe`, and `--help` lists the compiler flags. Run the build again after changing the C++ code.

## Inspect a source file

| Command | What it shows |
|---|---|
| `.\compiler.exe examples\lexer.mc --lex` | Tokens and the scanner's identifier table |
| `.\compiler.exe examples\parser-expression.mc --parse` | The syntax tree for a short arithmetic expression |
| `.\compiler.exe examples\semantic.mc --semantic` | Declared variables, scopes, and the types the compiler checked |
| `.\compiler.exe examples\intermediate.mc --ir` | The four-part instructions for a short arithmetic example |
| `.\compiler.exe examples\intermediate.mc --opt` | The instruction list after optimization |
| `.\compiler.exe examples\executable.mc --target` | Generated C++, executable path, and program output |
| `.\compiler.exe examples\intermediate.mc --all` | All six phases and the program output |

Replace the example path with your own `.mc` file. Put quotes around a path that contains spaces. The flag chooses which phase details are shown. For valid input, every flag also builds and runs the program. The generated C++ file and executable are saved in a new folder under `minic-build` in the current directory.

## Try examples with errors

| Command | What to look for |
|---|---|
| `.\compiler.exe examples\lexer-errors.mc --lex` | Invalid characters and unterminated text |
| `.\compiler.exe examples\parser-errors.mc --parse` | Missing punctuation, a missing value, and recovery at later statements |
| `.\compiler.exe examples\semantic-errors.mc --semantic` | Undeclared names, duplicate declarations, and incompatible types |
| `.\compiler.exe examples\runtime-error.mc --target` | A divide-by-zero error reported by the generated executable |
| `$LASTEXITCODE` | The last executable's exit code. `0` means success, `1` means a source or runtime error, and `2` means a command, file, or build error |

Run `$LASTEXITCODE` immediately after the compiler command you want to check.

## Run the checks

Run these commands from the project root. The quotes are needed because the test folder name contains a space.

~~~powershell
& ".\powershell tests\test-lexer.ps1"
& ".\powershell tests\test-parser.ps1"
& ".\powershell tests\test-semantic.ps1"
& ".\powershell tests\test-ir.ps1"
& ".\powershell tests\test-optimization.ps1"
& ".\powershell tests\test-target.ps1"
~~~

Each script runs its example files and checks the expected output. Run `.\build.ps1` first so the tests use your latest build.
