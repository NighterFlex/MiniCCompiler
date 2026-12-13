# Check the instructions for expressions, variables, and control flow.
$ErrorActionPreference = 'Continue'

Push-Location -LiteralPath $PSScriptRoot -ErrorAction Stop
try {
    $output = & .\compiler.exe examples/intermediate.mc --ir
    if ($LASTEXITCODE -ne 0) { throw 'The arithmetic example should compile.' }
    if ($output -match '^Phase [123]') { throw '--ir should display only phase 4.' }
    $actual = $output | Where-Object { $_ -match '^\(' } | Select-Object -Skip 1
    $expected = @(
        '(*, 3, 4, t1)'
        '(+, 2, t1, t2)'
        '(=, t2, -, v1)'
        '(print, v1, -, -)'
    )
    if (($actual -join '|') -cne ($expected -join '|')) { throw 'Incorrect arithmetic instructions.' }

    $flow = & .\compiler.exe examples/semantic.mc --all
    if ($LASTEXITCODE -ne 0) { throw 'The control-flow example should compile.' }
    foreach ($phase in 1..4) {
        if (!($flow -match "^Phase $phase -")) { throw "Missing phase $phase." }
    }
    foreach ($instruction in @('(int_to_float, v1, -, t1)', '(print, v3, -, -)', '(print, v1, -, -)', '(goto, -, -, L3)')) {
        if ($flow -cnotcontains $instruction) { throw "Missing instruction $instruction." }
    }

    $invalid = & .\compiler.exe examples/semantic-errors.mc --all 2>&1 | ForEach-Object { $_.ToString() }
    if ($LASTEXITCODE -ne 1 -or ($invalid -match '^Phase 4 -')) { throw 'Semantic errors should stop code generation.' }
    Write-Output 'Intermediate code checks passed.'
} finally {
    Pop-Location
}
