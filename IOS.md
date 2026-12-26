# iPhone and iPad playtest

The iOS target uses the shared Unreal touch controller, landscape HUD and 3D resolution budget. Metal targets 60 fps on iOS and iPadOS 17 or newer. The HUD keeps the full safe margin on both sides and omits Quit. Board picking and pinch gestures use the full viewport. Only Android applies the JNI surface correction.

## Shared playtest builds

After pushing main and the matching release tag, run `./Tools/BuildPlaytest.ps1 -Version 2.0.6` with the new version number. Set `SEEDS_IOS_HOST` to a trusted SSH alias for the configured Apple builder. Use `-CheckOnly` to check the shared source, versions and host connection, or `-IOSOnly` to finish a missing iPhone package. The host needs the toolchain below, GitHub access and noninteractive SSH. Each job uses a fresh checkout in the host's home directory. Retain it until the transferred IPA is verified.

All three builds must match the same tagged game files. This check does not establish network compatibility. When multiplayer lands, verify mixed Windows, Android and iPhone sessions including joining, synchronized wave progress, reconnects and incompatible version handling.

## Windows preview

Build the Development Editor target with Unreal 5.8 before running these checks. The PowerShell script accepts an alternate UnrealEditor.exe path with `-Editor`.

```powershell
.\Tools\TestTouchLayouts.ps1
.\Tools\TestTouchLayouts.ps1 -Devices Phone,Pad -Cases School
```

The first command exercises the shared touch path, menu navigation and edge placement for each layout. Screens and logs go to `Saved/TouchReview`. The optional tutorial run saves its frames separately in `Saved_ApplePhone` and `Saved_ApplePad`. The phone preview reserves 6.8% on each side and 5.4% below the canvas at 1512 Ãƒâ€” 698. The 1200 Ãƒâ€” 900 tablet preview reserves 2.5% below it. These are synthetic margins. Unreal supplies actual device insets at runtime.

## GitHub playtest package

The game needs a compiled iPhone device build before anyone can install it. For a tester who wants to sign their own copy, run the following on a build host with Unreal Engine 5.8 including the iOS target, Xcode with iOS 26 SDK, Metal tools and Python 3. Set `UE_ROOT` if Unreal is installed outside `/Users/Shared/Epic Games/UE_5.8`.

```bash
bash Tools/BuildIOS.sh sideload
```

This mode requests an unsigned Shipping build in a temporary project tree. It skips the team ID and checks the app identifier, version, device platform, arm64 executable and cooked content. It rejects signing material and creates `SeedsAndSpores-<version>-iOS-Unsigned.ipa` under `Saved/Apple/Build.*/Package`. Check the SHA-256 printed at completion and the IPA path in `ProductPath.txt`. No upload happens automatically.

This path still needs a real device build and installation check. Before attaching an IPA to a GitHub release, confirm that the game sources and assets match the release tag and test a personally signed copy on an iPhone. Never share the tester's signed copy, provisioning profile or keys.

An unsigned IPA requires each tester to sign it. One option is [AltStore Classic with a Windows PC](https://faq.altstore.io/altstore-classic/how-to-install-altstore-windows). The tester imports the IPA from Files in My Apps and [refreshes the app within seven days](https://faq.altstore.io/altstore-classic/your-altstore). For an invitation that works entirely on the tester's phone, [TestFlight](https://developer.apple.com/testflight/) uses a separate signed distribution build and requires beta review for external testers.

## Signed device build

Use a local or hosted Mac with Unreal Engine 5.8 including the iOS target, Xcode and its Metal toolchain. [Epic recommends Xcode 26.1.1 and the iOS 26 SDK](https://dev.epicgames.com/documentation/en-us/unreal-engine/ios-ipados-and-tvos-development-requirements-for-unreal-engine). Select the Xcode installation and sign in under Xcode settings. Ensure the signing team can provision the app identifier and the test device. The default identifier is provisional until registered with Apple. Set `IOS_BUNDLE_ID` to override it for your team. Set `UE_ROOT` if the installation is outside `/Users/Shared/Epic Games/UE_5.8`.

```bash
export APPLE_TEAM_ID="YOURTEAMID"
bash Tools/BuildIOS.sh development
```

Replace the example team ID with the one shown in Xcode. The script builds the committed source in a new directory under `Saved/Apple`, configures signing only in that copy, and checks the device app, version, arm64 architecture, cooked data and code signature. It records the verified app path in `ProductPath.txt`. Install it through Xcode's Devices and Simulators window. [Personal Team testing](https://developer.apple.com/support/compare-memberships/) requires periodic reprovisioning.

For TestFlight, use an enrolled developer team, a registered identifier, an App Store Connect app record, and the final app icon. Run `bash Tools/BuildIOS.sh distribution` to generate a Shipping archive. Use [Xcode Organizer](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-modern-xcode-in-unreal-engine) to validate the archive and manage its build number before distribution. Neither command uploads an app or creates accounts.

## Device checks before inviting testers

- Open the title, settings, history and Easy mode. Rotate between landscape orientations and check the corners, camera cutout and home indicator.
- Pan with one finger and pinch with two. Release either finger first. Verify no accidental planting or keeper commands. Try every edge with Plant and Cancel, then select towers close to each edge.
- Complete all six tutorial waves. Inspect the Field Guide, scroll the enemy list, pin a recipe, compare odds, combine at the crossing and move the spore. Return to the title.
- Background and resume during a wave and a combine. Check gesture cancellation, audio recovery, the save history and frame pacing during 16Ãƒâ€” combat.
- Verify Metal shadows, stitched fonts, live recipe previews and timing on actual hardware. Preview runs use the Windows renderer and muted audio.
