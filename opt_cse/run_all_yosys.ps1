param(
  [Parameter(Mandatory = $false)]
  [string]$Yosys = "yosys",

  [Parameter(Mandatory = $false)]
  [string]$Plugin = ""
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$OutDir = Join-Path $ScriptDir "out"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$ArgsList = @()
if ($Plugin -ne "") {
  $ArgsList += @("-m", $Plugin)
}
$ArgsList += @("-s", (Join-Path $ScriptDir "run_before_after_yosys.ys"))

& $Yosys @ArgsList | Out-Host
if ($LASTEXITCODE -ne 0) {
  Write-Host ("Yosys failed (exit code={0}), skip rendering." -f $LASTEXITCODE)
  exit $LASTEXITCODE
}

$Dot = "dot.exe"
if (Test-Path "D:\Graphviz\bin\dot.exe") {
  $Dot = "D:\Graphviz\bin\dot.exe"
}

$BeforeDot = Join-Path $OutDir "yosys_before.dot"
$AfterDot = Join-Path $OutDir "yosys_after.dot"
$BeforePng = Join-Path $OutDir "yosys_before.png"
$AfterPng = Join-Path $OutDir "yosys_after.png"

if (!(Test-Path $BeforeDot) -or !(Test-Path $AfterDot)) {
  Write-Host "DOT files not found, skip rendering."
  exit 2
}

& $Dot -Tpng $BeforeDot -o $BeforePng | Out-Null
& $Dot -Tpng $AfterDot -o $AfterPng | Out-Null

Write-Host $BeforePng
Write-Host $AfterPng

