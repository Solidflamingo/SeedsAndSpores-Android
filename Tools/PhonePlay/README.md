# Phone Play

Open **Play on Phone** in the Seeds and Spores project folder on your PC. Leave the console running. Scan the private QR code using your phone camera on the same trusted home network. Turn the phone sideways, then tap **Play with sound**. The PC runs a separate session of the actual Unreal game. No phone installation is needed.

Tap to select, hold to move, and drag with two fingers to pan. Use B to build, K for inventory, the house to centre the camera, the curved arrow to cancel and the plus or minus keys to zoom. Tap the music note to toggle audio.

Press Enter in the Phone Play console to stop. The launcher also stops after ten minutes without a connected browser. Closing the game ends the run. A new launch creates a new private link.

The link grants control of this game to whoever uses it. Keep it private. Use a trusted LAN only. The web page uses HTTP and game media uses WebRTC. This launcher has no public relay. Avoid guest networks with device isolation. Windows Firewall may block the page or media. No firewall rules are installed by this launcher.

## Development

The launcher uses Node and the project's installed Unreal 5.8 editor. Run `npm ci` and `npm run build` from this folder if the browser bundle or dependencies are missing. To test locally run `node host.cjs --test > test.log` in a terminal and `node check.cjs` in another after the engine connects. The test binds only to loopback and exits after three minutes.
