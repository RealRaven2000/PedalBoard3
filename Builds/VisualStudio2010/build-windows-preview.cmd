@echo off
setlocal

set "pedalboardVersionHeader=%~dp0..\..\src\BuildVersion.h"
for /f "tokens=1,2,3" %%A in ('type "%pedalboardVersionHeader%"') do (
  if "%%A"=="#define" (
    if "%%B"=="PEDALBOARD_VERSION_MAJOR" set "pedalboardMajor=%%C"
    if "%%B"=="PEDALBOARD_VERSION_MINOR" set "pedalboardMinor=%%C"
    if "%%B"=="PEDALBOARD_VERSION_PATCH" set "pedalboardPatch=%%C"
    if "%%B"=="PEDALBOARD_BUILD_NUMBER" set "pedalboardBuild=%%C"
    if "%%B"=="PEDALBOARD_PREVIEW_BUILD" set "pedalboardIsPreview=%%C"
  )
)
if not defined pedalboardBuild (
  echo Could not read the build number from "%pedalboardVersionHeader%".
  exit /b 1
)

set "pedalboardFileVersion=%pedalboardMajor%.%pedalboardMinor%.%pedalboardPatch%.%pedalboardBuild%"
set "pedalboardProductVersion=%pedalboardMajor%.%pedalboardMinor%"
if not "%pedalboardPatch%"=="0" set "pedalboardProductVersion=%pedalboardProductVersion%.%pedalboardPatch%"
set "pedalboardArtifactVersion=%pedalboardProductVersion%-build%pedalboardBuild%"
if "%pedalboardIsPreview%"=="1" (
  set "pedalboardProductVersion=%pedalboardProductVersion%pre%pedalboardBuild%"
  set "pedalboardArtifactVersion=%pedalboardProductVersion%pre%pedalboardBuild%"
)

set "pedalboardOutputDir=Release-amd64\releases\%pedalboardArtifactVersion%"
set "pedalboardTarget=PedalBoard3-%pedalboardArtifactVersion%-windows-x64"
set "pedalboardExe=%~dp0%pedalboardOutputDir%\%pedalboardTarget%.exe"
set "pedalboardZip=%~dp0%pedalboardOutputDir%\%pedalboardTarget%.zip"
if exist "%pedalboardZip%" (
  echo Build %pedalboardArtifactVersion% is already packaged at "%pedalboardZip%".
  echo Increase PEDALBOARD_BUILD_NUMBER in src\BuildVersion.h for the next distributed build.
  exit /b 1
)

if not exist "%~dp0..\..\depends\JUCE9\modules\juce_core\juce_core.h" (
  echo The Visual Studio project could not find the JUCE modules.
  echo Check this checkout's depends\JUCE9 directory.
  exit /b 1
)

for /f "delims=" %%I in ('where MSBuild.exe 2^>nul') do if not defined pedalboardMSBuild set "pedalboardMSBuild=%%I"
if not defined pedalboardMSBuild if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" (
  for /f "usebackq delims=" %%I in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\Current\Bin\MSBuild.exe`) do if not defined pedalboardMSBuild set "pedalboardMSBuild=%%I"
)
if not defined pedalboardMSBuild (
  echo MSBuild was not found. Use Visual Studio 2022 Build Tools with MSVC v143 and a Windows SDK.
  exit /b 1
)

if not defined ASIO_SDK_ROOT set "ASIO_SDK_ROOT=%~dp0Release-amd64\asio-sdk"
if not exist "%ASIO_SDK_ROOT%\common\iasiodrv.h" (
  echo Set ASIO_SDK_ROOT to the ASIO SDK folder containing common\iasiodrv.h.
  exit /b 1
)
set "CL=%CL% /I"%ASIO_SDK_ROOT%\common" /DJUCE_ASIO=1 /DJUCE_PLUGINHOST_VST=0"
"%pedalboardMSBuild%" "%~dp0Pedalboard2-amd64.vcxproj" /t:Build /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /p:TargetName=%pedalboardTarget% /p:OutDir=.\%pedalboardOutputDir%\ /p:IntDir=.\Release-amd64\diagnostic\asio-obj\ /m /v:minimal
if errorlevel 1 exit /b 1
rem Reuse the scanner across host-only builds, even when shared JUCE objects change.
set "scannerCache=%~dp0Release-amd64\diagnostic\scanner-bin\PedalBoardScanner.exe"
set "scannerSource=%~dp0..\..\src"
powershell.exe -NoProfile -Command "$ErrorActionPreference = 'Stop'; if (!(Test-Path -LiteralPath $env:scannerCache)) { exit 1 }; $built = (Get-Item -LiteralPath $env:scannerCache).LastWriteTimeUtc; foreach ($name in 'PedalBoardScanner.cpp','ScanWorker.h','ScannerProtocol.h') { if ((Get-Item -LiteralPath (Join-Path $env:scannerSource $name)).LastWriteTimeUtc -gt $built) { exit 1 } }; exit 0"
if errorlevel 1 goto buildScanner
echo Reusing cached PedalBoardScanner.exe
goto copyScanner

:buildScanner
"%pedalboardMSBuild%" "%~dp0Pedalboard2-amd64.vcxproj" /t:Build /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /p:TargetName=PedalBoardScanner /p:ScannerBuild=true /p:HostObjects=.\Release-amd64\diagnostic\asio-obj\ /p:OutDir=.\Release-amd64\diagnostic\scanner-bin\ /p:IntDir=.\Release-amd64\diagnostic\scanner-obj\ /m /v:minimal
if errorlevel 1 exit /b 1
:copyScanner
copy /y "%~dp0Release-amd64\diagnostic\scanner-bin\PedalBoardScanner.exe" "%~dp0%pedalboardOutputDir%\" >nul
if errorlevel 1 exit /b 1
set "pedalboardScanner=%~dp0%pedalboardOutputDir%\PedalBoardScanner.exe"
if errorlevel 1 exit /b 1

powershell.exe -NoProfile -Command "$metadata = (Get-Item -LiteralPath $env:pedalboardExe -ErrorAction Stop).VersionInfo; if ($metadata.FileVersion -ne $env:pedalboardFileVersion -or $metadata.ProductVersion -ne $env:pedalboardProductVersion -or $metadata.IsPreRelease -ne ($env:pedalboardIsPreview -eq '1')) { throw 'The executable version does not match BuildVersion.h.' }; Compress-Archive -LiteralPath $env:pedalboardExe,$env:pedalboardScanner,'%~dp0..\..\SourceSans3-OFL.txt' -DestinationPath $env:pedalboardZip -ErrorAction Stop"
if errorlevel 1 exit /b 1

echo Created "%pedalboardZip%"
