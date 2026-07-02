$dot = "D:\Graphviz\bin\dot.exe"
if (!(Test-Path $dot)) {
    Write-Host "dot.exe not found at $dot"
    exit 1
}

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$OutDir = Join-Path $ScriptDir "out"
New-Item -ItemType Directory -Path $OutDir -Force | Out-Null

& $dot -Tpng (Join-Path $OutDir "before.dot") -o (Join-Path $OutDir "before.png")
& $dot -Tpng (Join-Path $OutDir "after.dot") -o (Join-Path $OutDir "after.png")
