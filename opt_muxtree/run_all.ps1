$Yosys = $args[0]
$Plugin = $args[1]
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$OutDir = Join-Path $ScriptDir 'out'

if ([string]::IsNullOrWhiteSpace($Yosys)) {
    $Yosys = 'yosys'
}

try {
    $null = Get-Command $Yosys -ErrorAction Stop
} catch {
    Write-Host ('Cannot find yosys executable: ' + $Yosys)
    Write-Host 'Pass full path to yosys.exe, e.g.:'
    Write-Host '  powershell -ExecutionPolicy Bypass -File .\opt_muxtree\run_all.ps1 "C:\path\to\yosys.exe"'
    exit 1
}

New-Item -ItemType Directory -Path $OutDir -Force | Out-Null

$ys = Join-Path $ScriptDir 'run_before_after.ys'
if ([string]::IsNullOrWhiteSpace($Plugin)) {
    & $Yosys -s $ys
} else {
    & $Yosys -m $Plugin -s $ys
}

if ($LASTEXITCODE -ne 0) {
    if ($LASTEXITCODE -eq -1073741515) {
        Write-Host 'Yosys failed with 0xC0000135 (missing DLL/runtime).'
        Write-Host 'Fix: install OSS CAD Suite via the .exe installer (recommended), or run yosys from the suite environment script.'
        Write-Host 'After fixing, verify:  "...\yosys.exe" -V'
    }
    Write-Host ('Yosys failed (exit code=' + $LASTEXITCODE + '), skip rendering.')
    exit $LASTEXITCODE
}

if (!(Test-Path (Join-Path $OutDir 'before.dot')) -or !(Test-Path (Join-Path $OutDir 'after.dot'))) {
    Write-Host 'before.dot/after.dot not found, skip rendering.'
    exit 1
}

& powershell -ExecutionPolicy Bypass -File (Join-Path $ScriptDir 'render_png.ps1')
