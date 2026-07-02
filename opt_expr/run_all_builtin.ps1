param(
  [Parameter(Mandatory = $false)]
  [string]$Yosys = "yosys",

  [Parameter(Mandatory = $false)]
  [string]$DotExe = "D:\Graphviz\bin\dot.exe"
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$OutDir = Join-Path $ScriptDir "out"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

& $Yosys -s (Join-Path $ScriptDir "run_before_after_builtin.ys") | Out-Host
if ($LASTEXITCODE -ne 0) {
  Write-Host ("Yosys failed (exit code={0}), skip rendering." -f $LASTEXITCODE)
  exit $LASTEXITCODE
}

if (!(Test-Path $DotExe)) {
  Write-Host "dot.exe not found, skip rendering."
  exit 2
}

$BeforeDot = Join-Path $OutDir "builtin_before.dot"
$AfterDot = Join-Path $OutDir "builtin_after.dot"
$BeforePng = Join-Path $OutDir "builtin_before.png"
$AfterPng = Join-Path $OutDir "builtin_after.png"

& $DotExe -Tpng $BeforeDot -o $BeforePng | Out-Null
& $DotExe -Tpng $AfterDot -o $AfterPng | Out-Null

Write-Host $BeforePng
Write-Host $AfterPng

