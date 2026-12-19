# Development status

## UI refinement

- The unchanged ZAVNI SVG is rendered on transparency by a shared branding widget with a restrained neutral halo. Its original paths and gradients remain unchanged.
- The routing view is responsive, wraps long endpoint names, grows vertically for additional outputs, and uses curved paths and real measured secondary levels for activity. Device-node clicks open the corresponding controls. Device cards use scalable headphone/speaker icons, explicit checkmarks and expandable diagnostics; primary delay controls are hidden.
- Home now has a single scrolling content area and a fixed playback bar. Devices, Settings and About also have scrollable content. Stop clears live meters and current buffer details instead of displaying stale playback as active.
- Debug and Release builds passed 3/3 automated tests, including offscreen routing-view growth and click handling. The real UI was inspected with Wave Pro and RONIN selected, sharing started and stopped, and an expanded device reached by mouse-wheel scrolling. The Windows default returned to Wave Pro. This does not verify listening quality or long-session synchronization.
- Screenshots of actual idle routing, active routing, expanded settings, Settings and About are in `docs/screenshots`. A separate approved design-reference screenshot was not included. Exact 1280×720, 1366×768, 1920×1080, 2560×1440 and 100–200% display-scaling combinations were not all tested; the UI was visually inspected at the available desktop size and in a restored window. A clean-PC deployment test remains outstanding.

## Desktop redesign

- Added sidebar navigation, compact device rows, routing diagram, status and session metrics, light/dark/system themes, diagnostics export, minimize-to-tray and persistent window geometry. JOR PNG and ZAVNI SVG are embedded without modifying the supplied files; the Windows icon is generated from the supplied JOR image.
- Routing visualization uses the actual selected endpoints and output peak levels. The primary endpoint has no measured signal meter; acoustic latency is not measured. Only available controls are exposed; automatic reconnect, start with Windows and buffer-size controls remain unimplemented.
- Underrun investigation: the ring buffer increments `underrunFrames` for every requested input frame not available. This includes startup and loopback periods without packets, so it is not a reliable count of audible glitches. The renderer previously asked for an extra 1% plus three frames on every callback; it now requests the minimum interpolation input based on its current phase and rate. Missing frames are still counted and displayed, not reset or hidden.
- A separate approved UI reference was not present in the supplied files; implementation follows the written brief and supplied original logos. Audio listening quality, long-session behavior and high-DPI/multi-monitor testing still require hardware validation.
- Debug and Release builds and the two automated tests passed. Home, Devices, Settings and About were inspected in the running Debug app; dark and light themes and device selection/options were exercised. Screenshots are under `docs/screenshots`. The existing `dist/JOR.exe` was initially in use; after it closed, the portable package was refreshed in `dist`.
- The deployment script now follows PE imports from the app and deployed Qt plugins to include matching MSYS2/MinGW runtime DLLs. A clean-machine installation test has not been performed.

## Driverless primary routing

JOR now uses a selected physical endpoint as the Windows default and loopback source, and renders only to other selected endpoints. `WindowsAudioRouting` uses the undocumented `IPolicyConfig::SetDefaultEndpoint` COM interface, verifies each role, and reports failure; it is not a supported SDK contract. The persisted role journal is integrated for rollback/recovery. Primary volume is controlled with `IAudioEndpointVolume` and conditionally restored. Changes to the multimedia default during sharing stop the session. These features require Windows/hardware validation; apps pinned to specific endpoints are outside this routing model.

Debug and Release automated tests passed (2/2 in each). A real Release switch-and-restore probe succeeded. With Wave Pro and RONIN active, a short Windows test sound was issued with each as primary; the engine reported nonzero captured and secondary-render frames in both cases, and the original Realtek default was restored. This checks stream activity, not audible quality, speaker silence, long-term stability, drift or the full acceptance matrix. An initial Release probe crashed due to compiler devirtualization of a private COM interface; the corrected COM ABI call passed the repeated probe.

## Exclusive routing work in progress

- Added a platform-independent transaction and persistent journal for saving, switching and restoring the three playback-role endpoint IDs. Recovery refuses to overwrite a default that the user changed after activation. The journal is retained if rollback fails. Mock backend tests exercise activation, restart recovery and partial-failure rollback.
- This layer is not connected to Windows or the application: there is no verified virtual endpoint or production-signed driver package, and no validated Windows default-setting backend. No audio settings are changed by this work. Exclusive routing, installation, and real Windows/hardware validation remain incomplete.
- VS 2026 Community and MSVC 14.51 are installed. The WDK build directory was not found. See docs/VIRTUAL_AUDIO.md for the installation and signing requirements.
- Debug and Release builds passed both automated tests (`audio_core`, `routing_session`). The routing tests use a fake backend, not Windows default-device changes. `dist/JOR.exe` was locked by a running process, so the Release package was created in `dist-update` instead. No physical Bluetooth or driver test was performed.

## Critical audio investigation

- Endpoint loopback duplicates the mix and does not stop the original endpoint. The previous direct-playback design therefore cannot guarantee exclusive playback when the source is an unselected physical endpoint. No virtual driver is bundled; JOR now warns about this and rejects a capture source that differs from the Windows default. It stops when the default changes; it does not modify Windows routing, so there is nothing to restore.
- The previous resampler discarded unconsumed input every callback. It now reports consumption and preserves the remaining samples and fractional phase across render callbacks. A callback-boundary continuity test covers this defect. It remains a linear interpolator without anti-alias filtering for downsampling.
- Unknown or malformed mix formats are rejected, extended PCM/float tags and valid-bit fields are checked, float NaNs are sanitized, 32-bit integer conversion avoids overflow, and mono output averages stereo input. Surround formats remain unsupported.
- Process loopback can exclude JOR's process tree but does not redirect or suppress the original output; it is not implemented. A real virtual render driver is required for the requested exclusive architecture. Microsoft's SysVAD sample does not provide a working loopback mix by itself. Driver development, signing, installation and hardware validation remain outstanding; see docs/VIRTUAL_AUDIO.md.
- The five requested hardware acceptance scenarios, uninterrupted playback, acoustic delay, and noise measurements remain unverified. These changes do not establish that all distortion or the reported hardware routing bug is resolved.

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
