# Check the scanner using the example files and their expected results.
# Windows PowerShell 5.1 treats the compiler's expected stderr as PowerShell errors.
$ErrorActionPreference = 'Continue'

function Assert-Output($output, $pattern) {
    if ($output -notmatch $pattern) {
        throw "Expected output matching $pattern"
    }
}

Push-Location -LiteralPath $PSScriptRoot -ErrorAction Stop
try {
    $validOutput = & .\compiler.exe 'examples/lexer.mc' --lex 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { throw 'The valid example should pass lexical analysis.' }
    Assert-Output $validOutput '(?m)^3\s+14\s+FLOAT\s+"0\.5"\r?$'
    Assert-Output $validOutput '(?m)^6\s+14\s+LESS_EQUAL\s+"<="\r?$'
    Assert-Output $validOutput '(?m)^7\s+17\s+POWER\s+"\^"\r?$'
    Assert-Output $validOutput '(?m)^10\s+7\s+STRING\s+"'
    Assert-Output $validOutput '(?m)^2\s+5\s+5\s+count\r?$'
    if ($validOutput -match 'lexical error|entire|comment') { throw 'Comments should be skipped and the valid input should have no errors.' }

    $invalidOutput = (& .\compiler.exe 'examples/lexer-errors.mc' --lex 2>&1 |
        ForEach-Object { $_.ToString() }) -join "`n"
    if ($LASTEXITCODE -ne 1) { throw 'The invalid example should return exit code 1.' }
    Assert-Output $invalidOutput ':1:16: lexical error: Invalid number'
    Assert-Output $invalidOutput ':2:7: lexical error: Unterminated string'
    Assert-Output $invalidOutput '(?m)^3\s+5\s+IDENTIFIER\s+"valid"\r?$'
    Assert-Output $invalidOutput ':4:1: lexical error: Unexpected character'
    Assert-Output $invalidOutput ':5:1: lexical error: Unterminated block comment'
    if ([regex]::Matches($invalidOutput, 'lexical error:').Count -ne 4) { throw 'Expected exactly four lexical errors.' }
    Write-Output 'Lexer checks passed.'
} finally {
    Pop-Location
}
