# Check scope lookup, operand types, and errors after successful parsing.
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
    # Check which count is used before, inside, and after the block.
    $valid = Get-CompilerResult 'examples/semantic.mc' '--semantic'
    if ($valid.Code -ne 0 -or $valid.Text -match 'Phase 1|Phase 2') {
        throw 'The valid example should pass and show only semantic analysis.'
    }
    Assert-Output $valid.Text '(?m)^#1\s+0\s+int\s+1\s+5\s+count$'
    Assert-Output $valid.Text '(?m)^#3\s+1\s+float\s+4\s+11\s+count$'
    Assert-Output $valid.Text '(?m)^4\s+19\s+int\s+#1\s+"count"$'
    Assert-Output $valid.Text '(?m)^5\s+11\s+float\s+#3\s+"count"$'
    Assert-Output $valid.Text '(?m)^12\s+7\s+int\s+#1\s+"count"$'
    Assert-Output $valid.Text '(?m)^13\s+9\s+float\s+-\s+"\^"$'
    Assert-Output $valid.Text '(?m)^3\s+11\s+int\s+-\s+">"$'

    $all = Get-CompilerResult 'examples/semantic.mc' '--all'
    if ($all.Code -ne 0) { throw 'The valid example should pass all implemented phases.' }
    Assert-Output $all.Text '(?s)Phase 1 - Lexical analysis.*Phase 2 - Syntax analysis.*Phase 3 - Semantic analysis'

    $invalid = Get-CompilerResult 'examples/semantic-errors.mc' '--semantic'
    if ($invalid.Code -ne 1) { throw 'Semantic errors should return exit code 1.' }
    Assert-Output $invalid.Text ':1:5: semantic error: Cannot store a float'
    Assert-Output $invalid.Text ':2:5: semantic error:.*already declared'
    Assert-Output $invalid.Text ':3:1: semantic error:.*not declared'
    Assert-Output $invalid.Text ':8:11: semantic error:.*not declared'
    Assert-Output $invalid.Text ':10:1: semantic error: Cannot store a float'
    Assert-Output $invalid.Text ':11:7: semantic error:.*not declared'
    if ([regex]::Matches($invalid.Text, 'semantic error:').Count -ne 6) {
        throw 'Expected exactly six semantic errors.'
    }

    $hidden = Get-CompilerResult 'examples/semantic-errors.mc' '--parse'
    if ($hidden.Code -ne 1 -or $hidden.Text -match 'Phase 3') {
        throw 'The phase flag should hide semantic details but still report semantic errors.'
    }
    Assert-Output $hidden.Text 'semantic error:'

    # The semantic checker needs a complete and valid parse tree.
    $syntaxError = Get-CompilerResult 'examples/parser-errors.mc' '--all'
    if ($syntaxError.Code -ne 1 -or $syntaxError.Text -match 'Phase 3|semantic error:') {
        throw 'A syntax error should prevent semantic analysis.'
    }
    Assert-Output $syntaxError.Text 'syntax error:'
    Write-Output 'Semantic checks passed.'
} finally {
    Pop-Location
}
