## About dialog

Update **Help → About** for PedalBoard3. The dialog follows the active colour scheme, with a light grey body in light schemes and a header tinted with the Audio Connection colour. The short accent is burnt orange in light schemes and uses the Audio Connection colour in dark schemes.

<img width="1016" height="664" alt="Redesigned PedalBoard3 About dialog" src="https://github.com/user-attachments/assets/75dc14d1-8edc-4991-bf2a-048ae8b669fa" />

- Display the full version from the shared build-version definition. The current preview shows **3.0.0pre1** in About, **3.0pre1** in the release filename, and **3.0.0.1** in Windows file metadata.
- Credit Niall Moody for Pedalboard2, Michael Smith for the JUCE 6 groundwork, and Axel Grude as maintainer. Keep the JUCE version and AudioPluginHost example credit visible.
- Show the GPL v3 or later notice, redistribution terms, and warranty notice. [GPL v3 explained](https://www.gnu.org/licenses/quick-guide-gplv3.html) · [Full license](https://gcc.gnu.org/onlinedocs/gcc/Copying.html)
- Give users direct links to the source repository and issue tracker. [PedalBoard3 source](https://github.com/RealRaven2000/PedalBoard3) · [PedalBoard3 issues](https://github.com/RealRaven2000/PedalBoard3/issues)
- Remove the local IP address from About. If it’s needed for OSC setup later, show it beside the OSC port in Preferences.

## Follow-up work

- **Release packaging.** Include the full license and applicable notices, and verify that the exact corresponding source is available alongside the published binary. The local preview ZIP currently contains only the executable. [GPL v3 distribution terms](https://gcc.gnu.org/onlinedocs/gcc/Copying.html)
- **Support site.** Outline setup, supported platforms and plug-in formats, and troubleshooting. Link to GitHub for downloads and issue reporting. [Proposed site](https://quickfolders.org/pedalboard3/)
- **macOS build.** Ask Michael Smith about a buildable branch or notes. Start with a reproducible build and verify Core Audio, VST3 scanning and editors, and patch save and reload. [Michael’s upstream repository](https://github.com/gunpowder-milkshake/PedalBoard2)
