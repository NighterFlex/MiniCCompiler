# Build the compiler with the installed MinGW C++ compiler.
$sourceDir = Join-Path $PSScriptRoot 'src'
$sourceFiles = foreach ($name in @('main.cpp', 'lexer.cpp', 'parser.cpp', 'semantic.cpp',
                                  'ir.cpp', 'optimizer.cpp', 'target.cpp', 'native.cpp')) {
    Join-Path $sourceDir $name
}
$compilerPath = Join-Path $PSScriptRoot 'compiler.exe'
& g++ -std=c++14 -Wall -Wextra -pedantic -static-libgcc -static-libstdc++ @sourceFiles -o $compilerPath
exit $LASTEXITCODE
