<#
.SYNOPSIS
Builds RexRain for x64 Release into ..\..\dist\RexRain.exe
#>

$solutionPath = Join-Path $PSScriptRoot "RexRain.sln"

if (!(Test-Path $solutionPath)) {
    Write-Host "Error: Could not find $solutionPath." -ForegroundColor Red
    exit 1
}

$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $msbuildPath = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe | Select-Object -First 1 | Select-Object -First 1
} else {
    Write-Host "Error: vswhere.exe not found. Is Visual Studio installed?" -ForegroundColor Red
    exit 1
}

if (-not $msbuildPath) {
    Write-Host "Error: MSBuild.exe not found." -ForegroundColor Red
    exit 1
}

Write-Host "Found MSBuild at: $msbuildPath" -ForegroundColor Green
& $msbuildPath $solutionPath /p:Configuration=Release /p:Platform=x64 /t:Rebuild /v:m
exit $LASTEXITCODE
