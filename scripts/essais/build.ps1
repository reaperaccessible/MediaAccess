# Build MediaAccess on 21 cores (90 % of the CPU), then put back the published installers.
# build_new.bat rewrites Output\MediaAccessInstaller_<version>.exe and
# Output\MediaAccessInstaller.exe: every installer already in Output\ is
# saved to tmp\build_backup first and restored after the build.
# Usage: powershell -File scripts\essais\build.ps1 [-log <name>] [-keepNew]
#   -keepNew : keep the freshly built installers (for a new version).
param([string]$log = 'build', [switch]$keepNew)
$proj = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out  = Join-Path $proj 'Output'
$bak  = Join-Path $proj 'tmp\build_backup'
New-Item -ItemType Directory -Force $bak, (Join-Path $proj 'build_log') | Out-Null
if (-not $keepNew) { Copy-Item "$out\MediaAccessInstaller*.exe" $bak -Force -ErrorAction SilentlyContinue }
$env:CL = '/MP21'
$logFile = Join-Path $proj "build_log\$log.txt"
cmd /c "cd /d `"$proj`" && `"$proj\build_new.bat`" > `"$logFile`" 2>&1"
$code = $LASTEXITCODE
if (-not $keepNew) {
  Get-ChildItem $bak -Filter 'MediaAccessInstaller*.exe' | ForEach-Object { Copy-Item $_.FullName $out -Force }
  Remove-Item $bak -Recurse -Force
}
Select-String -Path $logFile -Pattern ' error |: error|Build successful|failed' | ForEach-Object { $_.Line }
"exit=$code"
