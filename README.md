# Atrax

![Atrax on the Code Engine desktop](docs/preview.png)

Atrax is a standalone Dear ImGui interface for Windows, built with C++20 and DirectX 11. The layout pairs a collapsible header with two scrollable control columns. It runs offline. All switches, lists and profiles affect the local interface only. The Lua page is a visual example and does not execute scripts.

## Try it

- Click the three dots on the left edge of the header to collapse the controls.
- Drag the color strip in the first tab to change the accent, or open a color swatch in **Visuals**.
- Drag either end of the range slider in **Players**. Scroll inside the panel to reach the lower controls.
- Press **F5** to save the current settings in memory and **F9** to restore them. Use **Ctrl + mouse wheel** to resize the window.

## Build on Windows

Install Visual Studio 2026 with Desktop development with C++, MSVC v145 and a Windows SDK. Open [Atrax.sln](Atrax.sln), select **Release | x64** and run with **Ctrl+F5**. The build writes to `bin/Release/Atrax.exe`. No downloads are required by the build.

To run the offline smoke and input tests, open PowerShell in the repository root and run `pwsh -NoProfile -File ./build.ps1 -Test`.

## Source

The [screen](framework/gui.cpp), [controls](framework/widgets/controls.hpp), [renderer](framework/helpers/), [application host](framework/main.cpp) and [input tests](framework/tests/replay.hpp) are separate.

## Credits

An unofficial UI recreation by Code Engine, based on the [Atrax showcase by Past Owl](https://www.youtube.com/watch?v=VcMPcczKWz4). Some secondary states were inferred. This project is independent of the original developers.

Bundled licenses cover [Dear ImGui](thirdparty/imgui/LICENSE.txt), [Chakra Petch](framework/data/fonts/OFL.txt), [Inter](framework/data/fonts/Inter-OFL.txt) and [Font Awesome](framework/data/fonts/FontAwesome-LICENSE.txt).
