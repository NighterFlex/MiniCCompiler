# Build the compiler with the installed MinGW C++ compiler.
$sourceDir = Join-Path $PSScriptRoot 'src'
$sourceFiles = @('main.cpp', 'lexer.cpp', 'parser.cpp', 'semantic.cpp') |
    ForEach-Object { Join-Path $sourceDir $_ }
$compilerPath = Join-Path $PSScriptRoot 'compiler.exe'
& g++ -std=c++14 -Wall -Wextra -pedantic -static-libgcc -static-libstdc++ @sourceFiles -o $compilerPath
exit $LASTEXITCODE
