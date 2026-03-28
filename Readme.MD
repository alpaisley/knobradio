# knobradio

Lean X-Plane 12 plugin to control COM1 radio via a Knobster device.
No UI window, no JSON config, no per-frame rendering overhead.

## Controls

| Knobster        | Action                        |
|-----------------|-------------------------------|
| Major dial CW   | COM1 standby MHz up           |
| Major dial CCW  | COM1 standby MHz down         |
| Minor dial CW   | COM1 standby KHz up (8.33)    |
| Minor dial CCW  | COM1 standby KHz down (8.33)  |
| Button press    | Flip COM1 active ↔ standby    |

## Prerequisites

- CMake 3.20+
- Visual Studio 2022 (with C++ workload) or any MSVC-compatible generator
- X-Plane SDK at `C:\Dev\XPlaneSDK`
- libknobster at `C:\Dev\vs2026\libknobster`

## Build

```bat
cd C:\Dev\Xplane\knobradio
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Output: `build/Release/knobradio.xpl`

## Install

Create the folder:
```
<XPlane12>\Resources\plugins\knobradio\64\
```

Copy into it:
- `knobradio.xpl`
- `knobster.dll` (from `C:\Dev\vs2026\libknobster\`)

## Notes

- Plugin auto-retries Knobster connection every 2 seconds if disconnected
- Poll interval is 10ms — low CPU overhead, responsive enough for radio tuning
- Logs to X-Plane's `Log.txt` with `[knobradio]` prefix