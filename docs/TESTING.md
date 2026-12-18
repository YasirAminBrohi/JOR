# Hardware test plan

1. Connect two different-brand Bluetooth headphone pairs and verify each appears as an active stereo endpoint in the Windows Sound control panel.
2. Select both headphones in JOR. With speakers initially default, start sharing and confirm that JOR switches the default to a selected headphone.
3. Start a browser/music/video source, select both endpoints in JOR, and confirm audio on both.
4. Use a spoken transient or metronome, adjust the earlier device's delay until aligned by ear, and record values.
5. Run for two hours; note underruns, drops, CPU use, and audible drift.
6. Disconnect/reconnect one device; record the diagnostic message and verify the remaining renderer continues.
7. Trigger Hands-Free mode in a call and verify JOR reports the resulting endpoint failure/format change rather than silently misrouting.
