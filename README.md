<div align="center">

<img src="https://capsule-render.vercel.app/api?type=soft&color=0:080808,50:211019,100:080808&height=180&text=UwUClient&fontSize=58&fontColor=FFB6D9&fontAlignY=48&animation=fadeIn"/>

<img src="https://readme-typing-svg.demolab.com?font=Nunito&weight=600&size=17&duration=3000&pause=1000&color=FFB6D9&center=true&vCenter=true&width=500&lines=Roblox+External;Aimbot+%2B+ESP+%2B+Movement;Written+in+C%2B%2B20"/>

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
&nbsp;&nbsp;&nbsp;
<a href="#keybinds">Keybinds</a>

</div>

---

## Overview

**UwUClient** is a C++20 external overlay for Roblox, built straight on process memory - no Lua injection, no exec layer. It reads and writes the target process directly through a DirectX 11 / ImGui overlay, with offsets resolved from a live dumper and cached locally per client build.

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
<td>Standalone executable, self-updating</td>
</tr>
<tr>
<td><b>Configuration</b></td>
<td>Persistent JSON profile</td>
</tr>
</table>

## Features

| Module | Capabilities |
|:--|:--|
| Aimbot | Camera-write and cursor-move modes, sticky lock, FOV circle, hitbox select, prediction |
| Silent Aim | Independent target search, always-on or keybound, visualizer dot |
| ESP | Boxes, chams, skeleton, tracers, health/name/distance, offscreen arrows, team color/rainbow |
| Movement | Fly, noclip, infinite jump, walk speed, jump power, click-to-teleport |
| World | Fog, time of day, ambient/outdoor ambient, color grading, skybox orientation, atmosphere override |
| Offsets | Live dumper fetch, local cache, known-layout gap patching |

## Requirements

| Dependency | Version |
|:--|:--|
| Windows | 10 or 11, x64 |
| Visual Studio | 2022 |
| MSVC | v143 |
| CMake | 3.20+ |
| Ninja | Required |

Visual Studio requires the `Desktop development with C++` workload.

Bundled libraries are located inside `vendor/` and `ui/sweetie/`.

<div align="center">

<img src="https://img.shields.io/badge/ImGui-FFB6D9?style=for-the-badge"/>
<img src="https://img.shields.io/badge/nlohmann%2Fjson-FFB6D9?style=for-the-badge"/>
<img src="https://img.shields.io/badge/WinHTTP-FFB6D9?style=for-the-badge"/>

</div>

## Build

```bash
git clone https://github.com/kapaisu/UwUClient.git
cd UwUClient
cmake -S . -B build -G Ninja
cmake --build build --target lit
```

Output

```text
build/uwuclient.exe
```

## Configuration

| File | Location | Description |
|:--|:--|:--|
| `config.json` | `%appdata%\lit\` | Saved settings, loaded on launch |
| `offsets\<version>.json` | `%appdata%\lit\` | Cached offset dump per Roblox build |
| `diag.log` | next to the executable | Feature tick diagnostics, append-only |

Settings are saved automatically on every change.

## Keybinds

| Key | Action |
|:--|:--|
| <kbd>Insert</kbd> | Toggle interface |
| <kbd>End</kbd> | Instant exit |
| <kbd>Right Mouse</kbd> | Aim key (default) |

All keybinds are rebindable from their respective tabs.

## Structure

```text
UwUClient
├── src/
│   ├── app/
│   ├── core/
│   ├── features/
│   └── roblox/
├── ui/
│   └── sweetie/
├── tools/
│   └── injector/
├── vendor/
└── CMakeLists.txt
```

## Technology

<div align="center">

<img src="https://skillicons.dev/icons?i=cpp,cmake,visualstudio,git&theme=dark"/>

</div>

---

<div align="center">

<img src="https://readme-typing-svg.demolab.com?font=Nunito&weight=600&size=14&duration=3500&pause=2000&color=FFB6D9&center=true&vCenter=true&width=400&lines=Developed+by+kapaisu"/>

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:080808,50:FFB6D9,100:080808&height=90&section=footer"/>

</div>
