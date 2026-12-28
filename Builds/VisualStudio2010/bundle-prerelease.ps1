param([string]$Version)

$ErrorActionPreference = 'Stop'
$output = Join-Path $PSScriptRoot 'Release-amd64'
$releases = Join-Path $output 'releases'
$destination = Join-Path $output 'prereleases'
$root = Resolve-Path "$PSScriptRoot\..\.."
$pattern = '^(\d+\.\d+(?:\.\d+)?)pre(\d+)$'

if (!$Version) {
  $builds = foreach ($folder in Get-ChildItem -LiteralPath $releases -Directory) {
    if ($folder.Name -match $pattern) {
      [pscustomobject]@{ Name = $folder.Name; Number = [int]$Matches[2] }
    }
  }
  $Version = ($builds | Sort-Object Number -Descending | Select-Object -First 1).Name
}
if ($Version -notmatch $pattern) {
  throw 'Expected a numbered preview such as 3.0pre54.'
}

$exe = "PedalBoard3-$Version-windows-x64.exe"
$source = Get-Item -LiteralPath "$releases\$Version\$exe"
if ($source.VersionInfo.ProductVersion -ne $Version) {
  throw "The executable version does not match $Version."
}
$archive = Join-Path $destination "PedalBoard$Version-windows-x64.zip"
if (Test-Path -LiteralPath $archive) {
  throw "Already bundled at $archive. Keep the existing package or move it before repackaging."
}

$null = New-Item -ItemType Directory -Force -Path $destination
$stage = Join-Path $destination ([guid]::NewGuid().ToString())
$null = New-Item -ItemType Directory -Path $stage
try {
  Copy-Item -LiteralPath $source.FullName -Destination $stage
  $scanner = Get-Item -LiteralPath "$releases\$Version\PedalBoardScanner.exe"
  if ($scanner.VersionInfo.ProductVersion -ne $Version) {
    throw "The scanner version does not match $Version."
  }
  Copy-Item -LiteralPath $scanner.FullName -Destination $stage
  Copy-Item -LiteralPath "$root\depends\JUCE9\LICENSE.md" -Destination "$stage\JUCE-LICENSE.md"
  Copy-Item -LiteralPath "$root\depends\JUCE9\modules\juce_audio_processors_headless\format_types\VST3_SDK\LICENSE.txt" -Destination "$stage\VST3-LICENSE.txt"
  Copy-Item -LiteralPath "$PSScriptRoot\GPL-3.0.txt" -Destination $stage
  @"
PedalBoard3 $Version for Windows x64

Extract all files to a writable folder before running the preview.
Close any running copy of PedalBoard3 first.

Keep PedalBoardScanner.exe beside the main EXE for VST3 discovery.
If it is missing, PedalBoard3 starts a separate copy of itself for each check.

Start-Isolated.bat keeps test settings and the plugin list in a separate
TestProfile folder beside the EXE. The first run starts with a fresh profile.
To use your regular settings instead, run $exe directly.
Save test patches under new names to protect your original files.

This preview has ASIO and VST2 hosting disabled.
Please include $Version when reporting feedback on the relevant issue.
https://github.com/RealRaven2000/PedalBoard3/issues

PedalBoard3 is based on Pedalboard2 by Niall Moody.
GNU General Public License version 3 or later. See GPL-3.0.txt.
Source project: https://github.com/RealRaven2000/PedalBoard3
"@ | Set-Content -LiteralPath "$stage\README.txt" -Encoding ASCII
  @"
@echo off
setlocal
set "PEDALBOARD2_PROFILE_DIR=%~dp0TestProfile"
start "" /D "%~dp0." "%~dp0$exe"
"@ | Set-Content -LiteralPath "$stage\Start-Isolated.bat" -Encoding ASCII

  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $temporaryZip = "$stage.zip"
  [IO.Compression.ZipFile]::CreateFromDirectory($stage, $temporaryZip)
  [IO.File]::Move($temporaryZip, $archive)
  Write-Output "Created $archive"
} finally {
  Remove-Item -LiteralPath $stage -Recurse -Force
  if (Test-Path -LiteralPath $temporaryZip) { Remove-Item -LiteralPath $temporaryZip }
}
