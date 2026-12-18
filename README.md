# JOR

**JOR** means “connect.” Powered by **ZAVNI**.

The desktop interface includes Home, Devices, Settings and About pages, with the supplied JOR and ZAVNI logos embedded as Qt resources. Settings supports dark, light and system themes, live-signal animation and optional minimize-to-tray behavior. Diagnostics can be exported from Settings.

JOR is a native Windows 11 C++20/Qt 6 audio-sharing utility. Windows plays directly to one selected primary endpoint; JOR captures its shared-mode mix and mirrors it to the other selected endpoints. Bluetooth Classic A2DP headphones and wired outputs can participate.

## Routing and safety

`Windows audio → selected primary (direct playback) → WASAPI loopback → independent renderers for other selected outputs`

JOR prefers the current Windows default when selected, otherwise the first selected device. Choose a different primary using the primary selector before starting. JOR saves the existing console, multimedia, and communications defaults, switches all three to the primary and verifies each change before capturing. The primary must remain selected, and JOR never renders its capture back into that endpoint. Stop sharing to change the primary.

Applications following the Windows defaults should play only on the selected endpoints; applications explicitly assigned to other endpoints may still play there. Protected and exclusive-mode streams may not be captured. JOR stops sharing if the multimedia default changes externally. On stop, exit, or next launch after interruption it attempts to restore saved defaults, without overwriting a later change to another device.

Windows exposes default-device discovery through documented APIs, but the `IPolicyConfig` COM interface used here to change defaults is undocumented and unsupported. Its behavior can change in a Windows update. JOR checks that changes took effect; if switching fails, select the primary as default in Windows Sound settings and retry. JOR does not install drivers or change Windows security settings.

The primary volume slider controls its Windows endpoint volume. JOR restores a changed primary volume on stop when it still matches the value JOR set; later external volume changes are preserved. JOR's master slider affects mirrored outputs only. JOR cannot delay direct playback. If a secondary is already slower than the primary, adding delay to it cannot synchronize the pair.

## Requirements and build

- Windows 11 x64, a Bluetooth adapter/driver able to maintain the desired A2DP streams
- CMake 3.24+, Qt 6 Widgets and SVG, a C++20 compiler (MSVC is the intended release compiler)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

For the console proof of concept, run `jor-cli`; it lists output indices, then run `jor-cli 0 1`. The CLI captures the Windows default; the GUI allows explicit source selection.

To produce a portable Qt package after a Release build, run `scripts/deploy.ps1`. It invokes the Qt deployment tool and deliberately does not claim an installer is hardware-validated.

## Usage

1. Connect each headset in Windows and make sure it is in stereo/A2DP mode (not Hands-Free AG Audio).
2. Select the desired outputs, optionally choose a selected primary device, and start sharing.
3. Use each card's delay slider (0–1000 ms) to align devices by ear. If one pair is later, add delay to the earlier pair.

## Limitations

- Bluetooth adapters and drivers may reject or destabilize multiple simultaneous A2DP streams. This is a hardware/driver limitation, not one JOR can bypass.
- WASAPI endpoint clocks do not expose the actual acoustic latency inside Bluetooth earbuds. The delay is therefore user-configured; adaptive resampling corrects stream-clock drift only.
- Exclusive-mode or protected content may be unavailable to loopback capture. Hands-free profile switching changes endpoint format and can interrupt playback.
- A short automated stream-activity check with Wave Pro and RONIN has been run, but listening quality, synchronization, long playback, and the full hardware acceptance matrix remain unverified.
- The displayed missing-input-frame count includes startup and times when Windows sends no loopback packets during silence. It is not a direct count of audible glitches.

See [docs/TESTING.md](docs/TESTING.md), [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md), and [DEVELOPMENT.md](DEVELOPMENT.md).
