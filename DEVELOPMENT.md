# Development status

## Routing update

The selected capture endpoint can participate through direct Windows playback. The engine compares endpoint IDs and never opens a renderer on the capture source. The GUI exposes capture-source selection, and direct playback volume and delay controls are disabled. Source selection stays fixed during sharing. Default changes do not change the active capture endpoint. Virtual endpoint investigation: see docs/VIRTUAL_AUDIO.md. Physical two-headphone playback remains unverified.

Release rebuilt with Qt/MinGW; `ctest --test-dir build-release --output-on-failure` passed (1/1, including routing identity and duplicate checks). The CLI found Wave Pro and RONIN MYSTIQUE, with Realtek speakers reported as the current Windows default at test time. No playback or acoustic synchronization test was performed. The portable package was refreshed with `scripts/deploy.ps1`.

## Completed

- Phase 1: endpoint enumeration; console target selection; default-endpoint WASAPI loopback; two-or-more independent WASAPI shared-mode renderers; error reporting.
- Phase 2 foundations: SPSC bounded buffers, float conversion, linear resampling/channel mapping, individual gain, 0–1000 ms initial delay, adaptive buffer-level drift adjustment, MMCSS render threads, endpoint clock reads.
- Phase 3: Qt dashboard, device cards, diagnostics, persisted volume/delay, tray notification, dark/light theme, Bluetooth settings shortcut.
- Automated non-hardware coverage: ring buffer behavior, resampling, delay calculation.

## Known issues / remaining work

- Reconnection policy currently reports a failed stream; automatic renderer re-open with backoff remains to be implemented.
- Delay changes apply on stream start; seamless delay transition needs a delay-line crossfade.
- The linear resampler is intentionally dependency-free; a higher-quality band-limited resampler is a future improvement.
- Automatic acoustic calibration requires an optional microphone/user-assisted measurement workflow.
- An installer and `windeployqt` packaging script require validation against the release Qt/MSVC environment.

## Test results

- 2026-12-18: Debug configuration built successfully with CMake/Ninja and Qt 6.12 / MinGW x64. `ctest --output-on-failure` passed (`audio_core`).
- 2026-12-18: `duosound-cli` successfully enumerated the local Windows endpoints: Realtek speakers and one RONIN MYSTIQUE Bluetooth stereo endpoint. The Bluetooth endpoint was the Windows default/capture source; consequently this environment did not have two safe non-default targets and no physical multi-output playback claim is made.
- 2026-12-18: Release build succeeded and its test passed. `scripts/deploy.ps1` produced the portable package in `dist/`; Qt deployment emitted non-blocking warnings for optional Direct3D 12 shader components and unavailable translation catalog metadata.
