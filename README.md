# Seeds and Spores

Private Unreal Engine 5.8 project and Android playtest releases.

[Install the latest APK](https://github.com/Solidflamingo/SeedsAndSpores-Android/releases/latest) · [Changelog](CHANGELOG.md)

Open `SeedsAndSpores.uproject` in Unreal Engine 5.8 and build the C++ modules. The playable level is `Content/Maps/SeedSporeArena.umap`. The repository includes the runtime assets, game data, configuration and project tools. Some asset generation tools use external source folders on the development PC.

## Publishing Android

1. Run `./Tools/StartGardenVersion.ps1 -Version 1.8 -Notes "Describe the player-facing changes"` with the next version. This updates both Android version fields and starts a changelog entry.
2. Finish the entry in `CHANGELOG.md`, build with `./Tools/BuildAndroid.ps1`, and test the APK.
3. Commit the source and changelog together and push to main. Run `./Tools/PublishGardenAndroid.ps1 -Version 1.8` for the matching build. The publisher takes release notes from the changelog and checks the APK against the version on main.

The first source snapshot is tagged `v1.7-source`. The original `v1.7` release predates the source import. Later releases use the source commit directly.
