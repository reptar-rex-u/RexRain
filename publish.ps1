# Builds RexRain and publishes RexRain-<version>.zip to GitHub.
# RexApps reads reptar-rex-u/RexRain releases and installs that zip.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

Get-Process RexRain -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 400

& "$PSScriptRoot\Src\buildall.ps1"
if ($LASTEXITCODE -ne 0) { throw "RexRain build failed." }

$exe = Join-Path $PSScriptRoot "dist\RexRain.exe"
if (-not (Test-Path -LiteralPath $exe)) { throw "Missing $exe" }

$version = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($exe).ProductVersion
if ($version -match '^(\d+\.\d+\.\d+)') { $version = $Matches[1] }
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw "Unexpected product version: $version" }

$stage = Join-Path $env:TEMP "RexRain-publish-$version"
Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory $stage | Out-Null
Copy-Item $exe $stage
Copy-Item (Join-Path $PSScriptRoot "README.md") $stage
Copy-Item (Join-Path $PSScriptRoot "LICENSE") $stage
Copy-Item (Join-Path $PSScriptRoot "NOTICE") $stage

$zip = Join-Path $PSScriptRoot "dist\RexRain-$version.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -Force

$tag = "v$version"
$notes = "Windows build for RexApps. Right-click the tray icon for Configure and Exit. RexControls can still start, stop, and configure RexRain."
$prevEap = $ErrorActionPreference
$ErrorActionPreference = "Continue"
gh release view $tag --repo reptar-rex-u/RexRain --json tagName 1>$null 2>$null
$releaseExists = ($LASTEXITCODE -eq 0)
$ErrorActionPreference = $prevEap
if ($releaseExists) {
  gh release upload $tag $zip --repo reptar-rex-u/RexRain --clobber
} else {
  gh release create $tag $zip --repo reptar-rex-u/RexRain --title "RexRain $version" --notes $notes
}
if ($LASTEXITCODE -ne 0) { throw "GitHub release upload failed." }
Write-Host "Published $zip as $tag. RexApps will offer this version on its next check."
