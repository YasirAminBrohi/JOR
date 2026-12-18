# Troubleshooting

- **Cannot start two Bluetooth outputs:** the adapter/driver may only expose one stable A2DP stream. Update the Bluetooth driver, remove/re-pair the devices, or use a different adapter.
- **No captured sound:** check that the Windows default playback endpoint is playing shared-mode audio. Protected or exclusive-mode audio may not be capturable.
- **No audio on a target:** make sure the source selector points to the endpoint actually receiving audio from the app. The capture source plays directly and is never rendered back into itself.
- **Audio is late on one pair:** increase the delay on the pair that sounds earlier. WASAPI cannot measure Bluetooth acoustic latency.
- **Poor call quality:** switch headphones back to Stereo/A2DP; Hands-Free AG Audio has a different low-bandwidth endpoint.
