## Windows x64 VST3 hosting milestone

PedalBoard3 now builds as a 64-bit Windows standalone host with VST3 support. This milestone uses the JUCE 6.0.7 source already bundled in the repository and the MSVC v143 toolset. The implementation is in [d0d8e83](https://github.com/RealRaven2000/PedalBoard3/commit/d0d8e8342c5e91ca313afd17c0aab16efc9ade77).

### Build and JUCE migration

1. The repository already contained JUCE 6.0.7, but the application and generated Visual Studio projects still used older JUCE APIs and targeted the Windows 7.1 SDK. We built the x64 target with Visual Studio 2022 Build Tools and the Windows SDK, using `/p:PlatformToolset=v143` to select the current toolset for the legacy project.
2. We fixed JUCE module include paths and global configuration in the x64 project, forced inclusion of `JuceLibraryCode/AppConfig.h`, and added the bundled VST3 SDK headers to the Visual Studio projects. We enabled `JUCE_PLUGINHOST_VST3` in both `AppConfig.h` and `Pedalboard2.jucer`. The host registers JUCE's default formats, which supplies the VST3 scanner and loader.
3. Once the toolchain and headers were resolved, the first build reached C++ compilation and reported 523 errors. We migrated the application to the bundled API, including nested UI listener types, string and file handling, audio-buffer pointer access, ownership of XML and SVG objects, and the audio graph's typed node IDs and connections. The Windows x64 Release target then compiled and linked.
4. The regular configuration still enables ASIO and VST2, which require their SDK headers. For this test build, we disabled those two features on the compiler command line. Windows Audio (WASAPI), DirectSound, and VST3 were enabled. That supports the main test route from VB-Audio Hi-Fi Cable through PedalBoard3 to a Steinberg UR44C.

### Host and editor changes

- Plugin insertion and board loading now use the same graph helper to instantiate plugins. It supplies the graph's current sample rate and block size when available, passes ownership into the JUCE graph, and keeps the existing bypass wrapper for effects.
- The `.pdl` save and load code still stores plugin descriptions, encoded processor state, node IDs, and channel connections. The restore path recreates the plugin, restores saved state, and reconstructs the connections through the updated graph API. Real-plugin state recall and routing are still on the verification list below.
- The **e** button opens a VST3 plugin's native editor directly when available, including plugins inside the bypass wrapper. A generic parameter editor is available when the plugin supplies no native editor.
- The optional `PEDALBOARD2_PROFILE_DIR` environment variable lets the test build use its own settings, scan results, and startup `default.pdl`. This made it possible to test VST3 without opening the legacy VST2 startup board or overwriting its settings.

### Verification

- We built the implementation commit from a fresh export of its tracked files, with no objects from the development build. The Windows x64 Release target linked successfully using the toolset and feature flags below.
- During manual testing of the VST3 development builds, a full scan saved **895 VST3 descriptions across 390 module paths**. That included **IK Multimedia ARC 4** and **Waves** plugins. Some modules requested authorization or appeared in the scan's failed-to-load summary. Those results are separate from the successful discoveries.
- **Waves OVox Stereo** instantiated and opened its native editor via **e**. Instantiation took a while in this test. ARC 4 was confirmed in the scan results, with editor and correction-profile recall still to verify.
- JUCE's existing **Scan for new or updated** command checks the module's last-modified timestamp and skips initialization of unchanged cached VST3 modules.
- The Plugin List blacklist, bulk actions, and filters are tracked separately in #2.

### Reproducing the Windows test build

Use a Visual Studio 2022 Developer PowerShell with MSVC v143 and a Windows SDK installed. The legacy project and generated JUCE headers expect a `juce` directory two levels above the checkout root. For example, a checkout in `E:\Dev\PedalBoard3` resolves that directory to `E:\juce`. In the verified clean build, that path was a junction to the checkout's own `depends\JUCE` directory.

From the repository root, build with the same feature flags used for the verification:

```powershell
$previousCL = $env:CL
try {
  $env:CL = "$previousCL /DJUCE_ASIO=0 /DJUCE_PLUGINHOST_VST=0"
  msbuild .\Builds\VisualStudio2010\Pedalboard2-amd64.vcxproj `
    /t:Build /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v143 /m
} finally {
  $env:CL = $previousCL
}
```

The executable is `Builds\VisualStudio2010\Release-amd64\Pedalboard2-64bit.exe`. For a separate test profile, set `PEDALBOARD2_PROFILE_DIR` to a new folder before launching it.

### Remaining verification

- Open the ARC 4 editor, save a board with a selected correction profile, and reopen it to check profile recall, stereo routing, and audio output.
- Verify parameter mapping and state recall with representative VST3 effects and instruments. Retest the Hi-Fi Cable to UR44C signal path at 48 kHz through WASAPI, and check DirectSound as a fallback.
- Make the Windows build independent of the legacy `juce` directory layout. The wider JUCE upgrade or CMake migration, and testing VST2 and ASIO with their SDKs, remain follow-up work.
