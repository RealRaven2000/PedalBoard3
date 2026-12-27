param(
  [switch]$ShowTarget,
  [switch]$LocalHelp
)

$ErrorActionPreference = 'Stop'

try {
  $release = Join-Path $PSScriptRoot 'Release-amd64'
  $packages = Join-Path $release 'releases'

  # Only launch a completed preview, even while the next build is linking.
  $latest = Get-ChildItem -LiteralPath $packages -Directory |
    Where-Object Name -Match '^\d+\.\d+(\.\d+)?pre\d+$' |
    Sort-Object { [int]($_.Name -replace '^.*pre', '') } -Descending |
    ForEach-Object {
      $base = Join-Path $_.FullName "PedalBoard3-$($_.Name)-windows-x64"
      if ((Test-Path -LiteralPath "$base.exe" -PathType Leaf) -and
          (Test-Path -LiteralPath "$base.zip" -PathType Leaf)) {
        Get-Item -LiteralPath "$base.exe"
      }
    } | Select-Object -First 1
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
