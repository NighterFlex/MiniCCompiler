# Check both the compiler's output and the executable it writes to disk.
$ErrorActionPreference = 'Continue'

Push-Location -LiteralPath $PSScriptRoot -ErrorAction Stop
try {
    $target = & .\compiler.exe examples/executable.mc --target
    if ($LASTEXITCODE -ne 0) { throw 'The target example should build and run.' }
    if (!($target -match '^Phase 6 -') -or ($target -match '^Phase [1-5] -')) {
        throw '--target should show only phase 6.'
    }
    $expected = @('3', '2', '1', '1.5', 'done "now"')
    $output = $target | Select-Object -Skip ([array]::IndexOf($target, 'Program output') + 1)
    if (($output -join '|') -cne ($expected -join '|')) { throw 'Unexpected program output.' }

    # Run the generated executable by itself to check that it also works outside the CLI.
    $pathLine = $target -match '^Executable: '
    if ($pathLine.Count -ne 1) { throw 'Expected one executable path.' }
    $exe = $pathLine[0].Substring('Executable: '.Length)
    if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'The executable file is missing.' }
    $standalone = & (Resolve-Path -LiteralPath $exe)
    if ($LASTEXITCODE -ne 0 -or ($standalone -join '|') -cne ($expected -join '|')) {
        throw 'The standalone executable produced different output.'
    }

    # A single-phase flag still runs the program after compiling it.
    $lex = & .\compiler.exe examples/intermediate.mc --lex
    if ($LASTEXITCODE -ne 0 -or ($lex -match '^Phase [2-6] -') -or
        $lex -notcontains 'Program output' -or $lex -notcontains '14') {
        throw '--lex should show tokens and the program output.'
    }

    # The native program should report division by zero when it runs.
    $invalid = & .\compiler.exe examples/runtime-error.mc --target 2>&1 |
        ForEach-Object { $_.ToString() }
    if ($LASTEXITCODE -ne 1 -or !($invalid -match 'Runtime error: division by zero')) {
        throw 'Expected a runtime error from the generated executable.'
    }
    Write-Output 'Target code checks passed.'
} finally {
    Pop-Location
}
