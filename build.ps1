<#
.SYNOPSIS
    Builds FluidCursor.exe (native C++20 + OpenGL 3.3) and optionally packages FluidCursor-Setup.msi (WiX 5).
.NOTES
    Requires MinGW-W64 g++ & windres on PATH (or pass -MingwBin).
    Optional: WiX Toolset v5 (`dotnet tool install --global wix`) for MSI packaging.
#>
param(
    [string]$MingwBin = "",
    [string]$Version = "1.1.8",
    [switch]$BuildMsi
)

$ErrorActionPreference = "Stop"
$gpp = if ($MingwBin) { Join-Path $MingwBin "g++.exe" } else { "g++" }
$windres = if ($MingwBin) { Join-Path $MingwBin "windres.exe" } else { "windres" }

Write-Host "[1/2] Compiling Windows resources..."
& $windres "src\app.rc" -O coff -o "src\app.res"

Write-Host "[2/2] Compiling FluidCursor.exe (C++20, static runtime, stripped)..."
& $gpp -std=c++20 -O2 -s -mwindows -municode `
    "src\main.cpp" "src\app.res" `
    -o "dist\FluidCursor.exe" `
    -static -static-libgcc -static-libstdc++ `
    -lopengl32 -lgdi32 -luser32 -lshell32 -ldwmapi -lws2_32 -lwinmm -lole32 -lwtsapi32

Write-Host "Built dist\FluidCursor.exe successfully."

if ($BuildMsi) {
    New-Item -ItemType Directory -Force -Path "release" | Out-Null
    $msiOut = "release\FluidCursor-Setup-$Version.msi"
    Write-Host "[MSI] Packaging $msiOut via WiX 5..."
    Push-Location "installer"
    try { wix build "FluidCursor.wxs" -arch x64 -pdbtype none -o "..\$msiOut" } finally { Pop-Location }
    Write-Host "Packaged $msiOut successfully."
}
