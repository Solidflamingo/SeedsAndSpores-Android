# Seeds and Spores

Private Unreal Engine 5.8 project with Windows and Android playtest releases.

[Download the latest Windows ZIP or Android APK](https://github.com/Solidflamingo/SeedsAndSpores-Android/releases/latest) · [Changelog](CHANGELOG.md)

Open `SeedsAndSpores.uproject` in Unreal Engine 5.8 and build the C++ modules. The playable level is `Content/Maps/SeedSporeArena.umap`. The repository includes the runtime assets, game data, configuration and project tools. Some asset generation tools use external source folders on the development PC.

## Playing on Windows

Extract the entire Win64 ZIP into a new folder and open the top-level `SeedsAndSpores.exe`. Keep the Engine and SeedsAndSpores folders beside it.

## Publishing

1. Run `./Tools/StartGardenVersion.ps1 -Version 1.8 -Notes "Describe the player-facing changes"` with the next version. This updates both Android version fields and starts a changelog entry.
2. Finish the entry in `CHANGELOG.md`, build with `./Tools/BuildAndroid.ps1`, and test the APK.
3. Commit the source and changelog together and push to main. Run `./Tools/PublishGardenAndroid.ps1 -Version 1.8` for the matching build. The publisher takes release notes from the changelog and checks the APK against the version on main.

4. Run `./Tools/BuildWindows.ps1 -Version 1.8` with the same version. This packages the tagged source as a Win64 Shipping ZIP in `../Builds/Windows`. Test the extracted build, attach the ZIP to that release, and include its SHA256.

The first source snapshot is tagged `v1.7-source`. The original `v1.7` release predates the source import. The desktop update uses the `v1.7-win64` tag. Later releases use the source commit directly.
