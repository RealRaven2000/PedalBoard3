See also readme.md

What Needs to Happen Technically

**1. Update the Plugin Hosting Engine**

*    Integrate Steinberg’s VST3 SDK alongside the existing VST2 loader
*    Wrap plugin loading to support both formats
*    Handle VST3 plugin factories, component/controller separation


**2. Update the GUI / Plugin Chain Editor**

*   No major redesign needed — just ensure it accepts VST3 modules#
*   Ensure plugin parameter automation + state recall are working for VST3
*   Once we understand the architecture, make it easier creating / routing stereo connections.

**3. Upgrade Build System**

*    Use JUCE 7.x or modern CMake + Projucer project
*    Ensure compatibility with latest Visual Studio or CLion

**4. Handle Plugin Scanning (VST3 standard folders)**

*    %ProgramFiles%\Common Files\VST3
*    C:\Users\%USERNAME%\Documents\VST3
