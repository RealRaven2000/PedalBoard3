param([switch]$ShowTarget)

$ErrorActionPreference = 'Stop'

try {
  $release = Join-Path $PSScriptRoot 'Release-amd64'
  $diagnostic = Join-Path $release 'diagnostic'
  $packages = Join-Path $release 'releases'
  $profile = Join-Path $diagnostic 'profile'

  $buildFolders = @($diagnostic, $release)
  if (Test-Path -LiteralPath $packages -PathType Container) {
    $buildFolders += Get-ChildItem -LiteralPath $packages -Directory |
      Select-Object -ExpandProperty FullName
  }

  $latest = foreach ($folder in $buildFolders) {
    if (Test-Path -LiteralPath $folder -PathType Container) {
      Get-ChildItem -LiteralPath $folder -File -Filter 'PedalBoard*.exe'
    }
  }
  $latest = $latest | Sort-Object -Property LastWriteTimeUtc -Descending | Select-Object -First 1
  if ($null -eq $latest) {
    throw "No PedalBoard Windows x64 build was found under $release."
  }
  if (!(Test-Path -LiteralPath $profile -PathType Container)) {
    throw "The PedalBoard test profile folder is missing: $profile"
  }

  if ($ShowTarget) {
    $latest.FullName
    return
  }

  $env:PEDALBOARD2_PROFILE_DIR = $profile
  Start-Process -FilePath $latest.FullName -WorkingDirectory $latest.DirectoryName
} catch {
  if ($ShowTarget) {
    throw
  }

  Add-Type -AssemblyName System.Windows.Forms
  [void][System.Windows.Forms.MessageBox]::Show($_.Exception.Message, 'PedalBoard3 Test Launcher', 'OK', 'Error')
  exit 1
}
