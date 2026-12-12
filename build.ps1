# Build the compiler with the installed MinGW C++ compiler.
$sourceDir = Join-Path $PSScriptRoot 'src'
$mainSource = Join-Path $sourceDir 'main.cpp'
$lexerSource = Join-Path $sourceDir 'lexer.cpp'
$compilerPath = Join-Path $PSScriptRoot 'compiler.exe'
& g++ -std=c++14 -Wall -Wextra -pedantic -static-libgcc -static-libstdc++ $mainSource $lexerSource -o $compilerPath
exit $LASTEXITCODE
