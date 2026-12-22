# Audio generation

Run `.\Tools\Generate-ElevenLabsAudio.ps1` from the project directory. On first run, it creates an isolated Python environment under `Tools\.venv` and installs `Tools\requirements.txt`. The generator reads `ELEVENLABS_API_KEY` from the project `.env` (or the process environment) without printing it and writes WAV files to `Content\Audio\Generated`.

To import generated audio without changing the level, open the project in Unreal Editor and use **File > Execute Python Script** with `Tools\import_generated_audio.py`. This creates or replaces the corresponding assets under `/Game/Audio/Ambience` and `/Game/Audio/SFX`.

## Gameplay art kit

Generate the whimsical, low-poly gameplay kit and preview with Blender 5.3.1. The kit includes Seed and Spore towers, evolved Seed and Spore variants, a placement marker, a rock, a creep, and two projectiles:

```powershell
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" --background --python .\Tools\build_gameplay_assets.py -- (Get-Location).Path
```

The script saves its editable source to `Content\Art\Blender\SeedsAndSporesGameplay.blend`, a rendered preview to `Content\Art\SeedsAndSporesGameplayPreview.png`, and nine FBX meshes to `Content\Art\Exports\Gameplay`. To import the meshes without changing the level, open the project in Unreal Editor and use **File > Execute Python Script** with `Tools\import_gameplay_assets.py`. The assets are created under `/Game/Art/Gameplay`.

## Botanical playable baseline

The botanical baseline uses the mapped `Perfect Poppy` and `Amethyst Deceiver` tower records, plus an enemy creep and a placement marker. It exports source, FBX meshes, and a preview to the sibling `Source`, `Exports\Gameplay`, and `Previews` folders on the same drive as the project:

```powershell
$runtime = "A:\ASSETS GAME\SeedsAndSpores\Source\.blender-runtime"
$env:APPDATA = Join-Path $runtime "Roaming"
$env:LOCALAPPDATA = Join-Path $runtime "Local"
$env:TEMP = Join-Path $runtime "Temp"
$env:TMP = $env:TEMP
$env:BLENDER_USER_CONFIG = Join-Path $runtime "Config"
$env:BLENDER_USER_SCRIPTS = Join-Path $runtime "Scripts"
$env:BLENDER_USER_DATAFILES = Join-Path $runtime "Datafiles"
$env:BLENDER_USER_EXTENSIONS = Join-Path $runtime "Extensions"
& "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe" --background --factory-startup --python-exit-code 1 --python "A:\ASSETS GAME\SeedsAndSpores\Source\build_botanical_assets.py" -- (Get-Location).Path
```

After the A: Unreal Engine registration is ready, run `Tools\import_gameplay_assets.py` from Unreal Editor to import the two tower meshes under `/Game/Art/Gameplay/BotanicalTowers` and the creep/placement meshes under `/Game/Art/Gameplay`.

## Nursery and field guide

The editable Blender scene lives in `../Source/Nursery.blend`. It contains a planting form and a grown form for every tower ID except the Garden Keeper. The Keeper uses its own existing model. The runtime loads the meshes and portraits in `/Game/Art/Gameplay/Nursery`. The original data files supply names, rarity and recipes.

Run these commands from the project root with the editor closed to regenerate the nursery. This overwrites the generated Blender scene, exports and imported nursery assets. Keep any manual Blender sculpting in a separate source file or integrate it into the generator first. The palette tool needs Pillow. The UI generator also uses NumPy.

```powershell
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup --python-exit-code 1 --python Tools/nursery.py
python Tools/nursery_palette.py
python Tools/grove_ui.py
$editor = 'A:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$game = (Resolve-Path SeedsAndSpores.uproject).Path
foreach ($task in 'import_nursery','import_grove_ui') {
    $file = (Resolve-Path "Tools/$task.py").Path
    & $editor $game -run=pythonscript "-script=$file" -unattended -nullrhi -nosound -nop4
}
python -m unittest discover -s Tools/tests
```

For an individual export, set `$env:GROVE_MODELS` to space separated names such as `Kernelh002 Crownh002` before running Blender and importing the nursery. Leave the variable unset for a full export. Partial exports preserve the palette positions used by the other models.

The optional development flag `-GardenCheck -GardenRecipe` runs one wave and captures the guide, followed by a temporary staged tower lineup. The flag pair `-GardenCheck -GardenLineup` runs only the staged comparison. Both write to `Saved/Screenshots/FieldGuide`. Start the game normally to play without automated actions.

## Mature tower art and rarity checks

The nursery generator uses three source files. The seed expressions and flower geometry live in `Tools/nursery.py`. Mature head shapes and expressions live in `Tools/grove_faces.py`. Tier structures and hybrid details live in `Tools/grove_growth.py`. A shared face can be retained across grades of the same species. Each botanical group needs an explicit mature design before Blender will export.

In the game, `ASeedSporeTower::ConfigureAbilities` applies the world dimensions, movement and pollen color when a plant is placed, combined or upgraded. Extra width at higher grades is canopy overhang. Ground occupancy stays at one tile. Use the existing `-GardenAudit` run to check all six dimensions per family against the actual model bounds. The test logs the result in centimeters under `GardenGrowth`.

The temporary `-GardenCheck -GardenLineup` scene also captures `GrowthA.png`, `GrowthB.png`, `Hybrids.png` and `SlateCast.png`. These show the Unreal models at the same zoom within each comparison. Names and headings on the comparison sheets are restricted to this test.
