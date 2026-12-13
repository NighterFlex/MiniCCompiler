# Compare the two instruction lists and check that a loop still has its jumps.
$ErrorActionPreference = 'Stop'

Push-Location -LiteralPath $PSScriptRoot
try {
    # The multiplication and addition should become a single stored number.
    $optimized = & .\compiler.exe examples/intermediate.mc --opt
    if ($LASTEXITCODE -ne 0) { throw 'The arithmetic example should compile.' }
    if ($optimized -match '^Phase [1-4] -') { throw '--opt should show only phase 5.' }
    if (!($optimized -match '^Phase 5 -')) { throw 'Phase 5 is missing.' }
    $rows = $optimized | Where-Object { $_ -match '^\(' } | Select-Object -Skip 1
    $expected = @('(=, 14, -, v1)', '(print, v1, -, -)')
    if (($rows -join '|') -cne ($expected -join '|')) { throw 'Expected the sum to fold to 14.' }

    # The original list should still show the work before optimization.
    $original = & .\compiler.exe examples/intermediate.mc --ir
    if ($LASTEXITCODE -ne 0 -or
        $original -cnotcontains '(*, 3, 4, t1)' -or
        $original -match '^Phase 5 -') { throw '--ir should show the original instructions.' }

    # The known sum inside the loop can fold. Its jumps and variable update still run.
    $loop = & .\compiler.exe examples/optimization.mc --all
    if ($LASTEXITCODE -ne 0) { throw 'The loop example should compile.' }
    $after = ($loop -join [Environment]::NewLine) -split 'Phase 5 - Optimization', 2
    if ($after.Count -ne 2) { throw '--all should include optimization.' }
    $rows = $after[1] -split [Environment]::NewLine
    $required = @('(print, 7, -, -)', '(if_false, t1, -, L2)', '(-, v1, 1, t3)', '(goto, -, -, L1)')
    foreach ($line in $required) {
        if ($rows -cnotcontains $line) { throw "Expected optimized instruction $line" }
    }

    Write-Output 'Optimization checks passed.'
} finally {
    Pop-Location
}
