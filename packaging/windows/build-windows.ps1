# Builds MediaPlayer for Windows: executable, Qt deployment, portable zip and (optionally) the installer.
# Requirements: Qt 6 for MSVC or MinGW (QTDIR/bin in PATH), CMake, Ninja, and Inno Setup 6 (ISCC.exe) for the installer.
# Usage (Developer PowerShell):  .\packaging\windows\build-windows.ps1
$ErrorActionPreference = "Stop"
$root = Resolve-Path "$PSScriptRoot\..\.."
Set-Location $root

$cml = Get-Content CMakeLists.txt -Raw
$version = [regex]::Match($cml, 'project\(MediaPlayer VERSION ([0-9.]+)').Groups[1].Value

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMEDIAPLAYER_BUILD_TESTS=OFF
cmake --build build

Remove-Item dist -Recurse -Force -ErrorAction SilentlyContinue
New-Item dist -ItemType Directory | Out-Null
Copy-Item build\MediaPlayer.exe dist\
# Copies Qt DLLs, the platform plugin and the multimedia backend plugin, plus the VC++ runtime installer
windeployqt --release --no-translations --compiler-runtime --dir dist dist\MediaPlayer.exe
Copy-Item LICENSE, THIRD_PARTY_NOTICES.md dist\

Compress-Archive -Path dist\* -DestinationPath "MediaPlayer-$version-windows-portable.zip" -Force

$iscc = Get-Command ISCC.exe -ErrorAction SilentlyContinue
if ($iscc) {
    & $iscc.Source "/DAppVersion=$version" "/DDeployDir=$root\dist" "packaging\windows\installer.iss"
} else {
    Write-Warning "Inno Setup (ISCC.exe) not found: only the portable zip was created."
}
