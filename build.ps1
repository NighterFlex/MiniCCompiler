# Build the compiler with the installed MinGW C++ compiler.
$sourceDir = Join-Path $PSScriptRoot 'src'
$mainSource = Join-Path $sourceDir 'main.cpp'
$lexerSource = Join-Path $sourceDir 'lexer.cpp'
$parserSource = Join-Path $sourceDir 'parser.cpp'
$compilerPath = Join-Path $PSScriptRoot 'compiler.exe'
& g++ -std=c++14 -Wall -Wextra -pedantic -static-libgcc -static-libstdc++ $mainSource $lexerSource $parserSource -o $compilerPath
exit $LASTEXITCODE
