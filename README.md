<div align="center">

<img src="https://capsule-render.vercel.app/api?type=soft&color=0:080808,50:211019,100:080808&height=180&text=UwUClient&fontSize=58&fontColor=FFB6D9&fontAlignY=48&animation=fadeIn"/>

<img src="https://readme-typing-svg.demolab.com?font=Nunito&weight=600&size=17&duration=3000&pause=1000&color=FFB6D9&center=true&vCenter=true&width=500&lines=Roblox+External;Written+in+C%2B%2B20;Lightweight+by+design"/>

<br/>

<img src="https://img.shields.io/badge/C%2B%2B-20-FFB6D9?style=flat-square&labelColor=101010"/>
<img src="https://img.shields.io/badge/Platform-Windows-FFB6D9?style=flat-square&labelColor=101010"/>
<img src="https://img.shields.io/badge/Renderer-DirectX%2011-FFB6D9?style=flat-square&labelColor=101010"/>
<img src="https://img.shields.io/github/stars/kapaisu/UwUClient?style=flat-square&color=FFB6D9&labelColor=101010"/>

<br/><br/>

<a href="#overview">Overview</a>
&nbsp;&nbsp;&nbsp;
<a href="#requirements">Requirements</a>
&nbsp;&nbsp;&nbsp;
<a href="#build">Build</a>
&nbsp;&nbsp;&nbsp;
<a href="#configuration">Configuration</a>

</div>

---

## Overview

**UwUClient** is a C++20 external overlay utility for Roblox, featuring a DirectX 11 renderer, an ImGui interface, Lua scripting support and game-specific profiles.

<table>
<tr>
<td><b>Language</b></td>
<td>C++20</td>
</tr>
<tr>
<td><b>Rendering</b></td>
<td>DirectX 11 / ImGui</td>
</tr>
<tr>
<td><b>Architecture</b></td>
<td>Windows x64</td>
</tr>
<tr>
<td><b>Distribution</b></td>
<td>Standalone executable</td>
</tr>
<tr>
<td><b>Configuration</b></td>
<td>Persistent profiles</td>
</tr>
</table>

## Requirements

| Dependency | Version |
|:--|:--|
| Windows | 10 or 11, x64 |
| Visual Studio | 2022 |
| MSVC | v143 |
| CMake | 3.20+ |
| Git | Required |

Visual Studio requires the `Desktop development with C++` workload.

Bundled libraries are located inside `vendor/`.

<div align="center">

<img src="https://img.shields.io/badge/ImGui-FFB6D9?style=for-the-badge"/>
<img src="https://img.shields.io/badge/MinHook-FFB6D9?style=for-the-badge"/>
<img src="https://img.shields.io/badge/Ultralight-FFB6D9?style=for-the-badge"/>

</div>

## Build

```bash
git clone https://github.com/kapaisu/UwUClient.git
cd UwUClient
cmake -S . -B build -A x64
cmake --build build --config Release --target UwUClient
```

Output

```text
build/Release/UwUClient.exe
```

Release builds are recommended for normal use.

## Configuration

Optional assets can be placed alongside the executable.

| File | Description |
|:--|:--|
| `bg.jpg` | Custom launcher background |
| `poppop.mp3` | Startup audio |
| `config.bin` | Saved configuration |
| `preset_<GameName>.bin` | Individual game profile |

Settings are saved automatically.

## Keybinds

| Key | Action |
|:--|:--|
| <kbd>Right Shift</kbd> | Toggle interface |
| <kbd>End</kbd> | Save and exit |

## Structure

```text
UwUClient
├── src/
├── include/
├── offsets/
├── Framwork/
├── vendor/
├── resources.rc
└── CMakeLists.txt
```

## Technology

<div align="center">

<img src="https://skillicons.dev/icons?i=cpp,cmake,visualstudio,lua,git&theme=dark"/>

</div>

---

<div align="center">

<img src="https://readme-typing-svg.demolab.com?font=Nunito&weight=600&size=14&duration=3500&pause=2000&color=FFB6D9&center=true&vCenter=true&width=400&lines=Developed+by+q3c"/>

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:080808,50:FFB6D9,100:080808&height=90&section=footer"/>

</div>
