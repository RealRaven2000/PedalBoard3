param(
  [switch]$ShowTarget,
  [switch]$LocalHelp
)

$ErrorActionPreference = 'Stop'

try {
  $release = Join-Path $PSScriptRoot 'Release-amd64'
  $diagnostic = Join-Path $release 'diagnostic'
  $packages = Join-Path $release 'releases'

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
  $launch = @{
    FilePath = $latest.FullName
    WorkingDirectory = $latest.DirectoryName
  }
  if ($LocalHelp) {
    $docs = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\documentation'))
    if (-not (Test-Path -LiteralPath (Join-Path $docs 'index.html') -PathType Leaf)) {
      throw "Cannot find the local help page: $docs\index.html"
    }
    $launch.ArgumentList = '--docsHome "' + $docs + '"'
  }
  if ($ShowTarget) {
    $latest.FullName
    if ($LocalHelp) { $launch.ArgumentList }
    return
  }

  # Use the normal PedalBoard3 application-data profile for preview builds.
  Remove-Item Env:PEDALBOARD2_PROFILE_DIR -ErrorAction SilentlyContinue
  Start-Process @launch
} catch {
  if ($ShowTarget) {
    throw
  }

  Add-Type -AssemblyName System.Windows.Forms
  [void][System.Windows.Forms.MessageBox]::Show($_.Exception.Message, 'PedalBoard3 Test Launcher', 'OK', 'Error')
  exit 1
}
