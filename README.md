# JOR

**JOR** means “connect.” Powered by **ZAVNI**.

JOR is a native Windows 11 C++20/Qt 6 utility that loopback-captures the current shared-mode system playback mix and fan-outs it to two or more selected render endpoints. It is designed for ordinary Bluetooth Classic A2DP headphones as well as wired outputs.

## Routing and safety

`default Windows render endpoint → WASAPI loopback → float distributor → one buffer/resampler/render thread per target`

Choose the Windows default endpoint as the capture source in the dashboard. If selected as a participant, it plays directly through Windows. JOR never creates a render stream on its capture endpoint, avoiding feedback. Select the default headset as capture source and select it plus the second headset as outputs. Applications must actually play to the chosen source. The source can still play even when its checkbox is cleared.

**Exclusive headphone-only routing is not implemented.** Loopback capture does not suppress the original playback: if speakers are the capture source they can remain audible. JOR warns before starting in that situation. A properly functioning virtual render endpoint can instead be set as the Windows default and selected as the capture source; JOR does not supply or install such a driver. Source selection must match the Windows default, and JOR stops sharing if the default changes. Applications explicitly routed to other endpoints may still play there. No Windows routing or volume settings are changed by JOR.

The routing transaction and crash-recovery code is currently an isolated, mock-tested foundation; it is not connected to live Windows defaults and does not implement exclusive routing. Driver and signing prerequisites are documented in [docs/VIRTUAL_AUDIO.md](docs/VIRTUAL_AUDIO.md).

Windows controls the direct endpoint's volume; JOR's master and per-device volume affect mirrored outputs only. JOR cannot delay direct playback. It can add delay to a mirrored output, so if the direct headset is slower than the mirrored headset the latter can be delayed, but the reverse cannot be corrected in this mode.

## Requirements and build

- Windows 11 x64, a Bluetooth adapter/driver able to maintain the desired A2DP streams
- CMake 3.24+, Qt 6 Widgets, a C++20 compiler (MSVC is the intended release compiler)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

For the console proof of concept, run `jor-cli`; it lists output indices, then run `jor-cli 0 1`. The CLI captures the Windows default; the GUI allows explicit source selection.

To produce a portable Qt package after a Release build, run `scripts/deploy.ps1`. It invokes the Qt deployment tool and deliberately does not claim an installer is hardware-validated.

## Usage

1. Connect each headset in Windows and make sure it is in stereo/A2DP mode (not Hands-Free AG Audio).
2. Choose the Windows default headset as the capture source, select it and the other headset, then start sharing.
3. Use each card's delay slider (0–1000 ms) to align devices by ear. If one pair is later, add delay to the earlier pair.

## Limitations

- Bluetooth adapters and drivers may reject or destabilize multiple simultaneous A2DP streams. This is a hardware/driver limitation, not one JOR can bypass.
- WASAPI endpoint clocks do not expose the actual acoustic latency inside Bluetooth earbuds. The delay is therefore user-configured; adaptive resampling corrects stream-clock drift only.
- Exclusive-mode or protected content may be unavailable to loopback capture. Hands-free profile switching changes endpoint format and can interrupt playback.
- This build does not claim physical hardware validation.

See [docs/TESTING.md](docs/TESTING.md), [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md), and [DEVELOPMENT.md](DEVELOPMENT.md).
