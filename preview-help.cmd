@echo off
REM Test local help documentation in PedalBoard3.
REM This script launches the latest Windows preview build with --docsHome
REM pointing to the repository's documentation folder.
REM Choose Help > Documentation to open the local manual in your browser.
setlocal
set "docsHome=%~dp0documentation"
set "releases=%~dp0Builds\VisualStudio2010\Release-amd64\releases"
powershell.exe -NoProfile -Command ^
  "$exe = Get-ChildItem -LiteralPath $env:releases -Directory |" ^
  "  Where-Object Name -Match '^\d+\.\d+(\.\d+)?pre\d+$' |" ^
  "  Sort-Object { [int]($_.Name -replace '^.*pre','') } -Descending |" ^
  "  ForEach-Object { Join-Path $_.FullName ('PedalBoard3-' + $_.Name + '-windows-x64.exe') } |" ^
  "  Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1;" ^
  "if (!$exe) { throw 'No Windows preview executable found.' };" ^
  "if (!(Test-Path -LiteralPath (Join-Path $env:docsHome 'index.html'))) { throw ('Missing index.html in ' + $env:docsHome) };" ^
  "Start-Process -FilePath $exe -ArgumentList ('--docsHome ' + [char]34 + $env:docsHome + [char]34) -ErrorAction Stop"
exit /b %errorlevel%
