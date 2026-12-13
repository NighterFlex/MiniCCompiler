# Check the parse tree, phase flags, and recovery in Windows PowerShell and PowerShell 7.
$ErrorActionPreference = 'Continue'

function Get-CompilerResult($source, $flag) {
    $output = (& .\compiler.exe $source $flag 2>&1 |
        ForEach-Object { $_.ToString() }) -join "`n"
    return @{ Text = $output; Code = $LASTEXITCODE }
}

function Assert-Output($output, $pattern) {
    if ($output -notmatch $pattern) {
        throw "Expected output matching $pattern"
    }
}

Push-Location -LiteralPath $PSScriptRoot -ErrorAction Stop
try {
    $expression = Get-CompilerResult 'examples/parser-expression.mc' '--parse'
    if ($expression.Code -ne 0 -or $expression.Text -match 'Phase 1') {
        throw 'The expression should pass and show only the syntax phase.'
    }
    Assert-Output $expression.Text '(?m)^ {10}PLUS "\+" \(1:9\)$'
    Assert-Output $expression.Text '(?m)^ {12}STAR "\*" \(1:13\)$'

    $valid = Get-CompilerResult 'examples/parser.mc' '--all'
    if ($valid.Code -ne 0) { throw 'The control-flow example should pass.' }
    Assert-Output $valid.Text 'Phase 1 - Lexical analysis'
    Assert-Output $valid.Text 'Phase 2 - Syntax analysis'
    Assert-Output $valid.Text '(?m)^ {22}POWER "\^" \(3:17\)$'
    Assert-Output $valid.Text '(?m)^ {6}KW_ELSE "else" \(11:3\)$'
    Assert-Output $valid.Text '(?m)^ {12}KW_ELSE "else" \(8:7\)$'
    Assert-Output $valid.Text 'While statement'

    $invalid = Get-CompilerResult 'examples/parser-errors.mc' '--parse'
    if ($invalid.Code -ne 1) { throw 'The malformed program should fail with exit code 1.' }
    Assert-Output $invalid.Text ':2:1: syntax error: Expected.*after the declaration'
    Assert-Output $invalid.Text ':3:9: syntax error: Expected an expression'
    Assert-Output $invalid.Text ':6:5: syntax error: Expected.*after the print statement'
    Assert-Output $invalid.Text ':10:1: syntax error: Expected.*to close the block'
    Assert-Output $invalid.Text 'KW_PRINT "print" \(9:5\)'
    if ([regex]::Matches($invalid.Text, 'syntax error:').Count -ne 4) {
        throw 'Expected exactly four syntax errors.'
    }

    $lexOnly = Get-CompilerResult 'examples/parser-errors.mc' '--lex'
    if ($lexOnly.Code -ne 1 -or $lexOnly.Text -match 'Phase 2') {
        throw 'The selected phase should control display while syntax errors are still reported.'
    }
    Assert-Output $lexOnly.Text 'syntax error:'

    $lexError = Get-CompilerResult 'examples/lexer-errors.mc' '--all'
    if ($lexError.Code -ne 1 -or $lexError.Text -match 'Phase 2|syntax error:') {
        throw 'A lexical error should prevent parsing.'
    }
    Assert-Output $lexError.Text 'lexical error:'
    Write-Output 'Parser checks passed.'
} finally {
    Pop-Location
}
