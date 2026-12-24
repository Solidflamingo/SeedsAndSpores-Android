# Seeds and Spores visual checks

Use the Development Editor build from the A drive project. Each check runs in a standalone game process. The flags are only read in nonshipping builds. None of these fixtures are used by a normal Play session.

Run the following commands in PowerShell from the Unreal project folder after a build.

```powershell
$ue = 'A:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$game = (Resolve-Path SeedsAndSpores.uproject).Path
$view = @('-game','-unattended','-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-GardenCheck','-nop4','-nosplash')
& $ue $game -game -nullrhi -unattended -nosound -GardenAudit
& $ue $game @view -nosound -GardenRecipe
& $ue $game @view -nosound -GardenMaze
python Tools/garden_gallery.py
& $ue $game @view -AudioMixer -AllowCommandletAudio '-ExecCmds=t.MaxFPS 60' -GardenMovie
python Tools/encode_wave.py
```

The opening scenario uses a fixed seed draw to exercise the first combination. The character comparisons are staged after the wave. The maze scenario places a wall and towers, checks the route again after adding spores and runs Race wave 49. The movie plays the first two waves at increased speed with fixed draws and returns to normal before building for the third. Keep the audio mixer enabled for that check.

The gallery and movie are in the Previews folder next to Project. The encoder looks for FFmpeg on PATH or in Saved/VideoTools. Allow about 6 GB of free space for the temporary viewport frames in Saved/WaveCapture. The files there are replaced on each run.

## Art data

Run `python Tools/bloom_tiers.py` when changing visual stages. It checks all plant upgrade paths and writes the C++ lookup. The stage numbers have no effect on prices, damage or attack range. The 12 source slate recipes carry A02J. These spores fit in one cell and stay flat, including late recipes.

Blender runs Tools/nursery.py to generate the complete Nursery.blend and the matching meshes and portraits. Run Tools/nursery_palette.py after Blender, then import through Tools/import_nursery.py in the Unreal Python commandlet. The field guide and command frames are generated with Tools/grove_ui.py and imported with Tools/import_grove_ui.py.


## Harvest assets

Run Blender with Tools/nursery.py before Tools/growth_check.py in the saved Nursery.blend with -- --fit-only. Run Tools/nursery_palette.py and the Unreal script Tools/import_nursery.py. Keep the generated growth and mouth tables with their matching meshes. Tools/potting_huts.py also exports the cavern and its burrow texture for Tools/import_potting_huts.py. Run Tools/button_words.py on a workstation with Cooper Black installed for the button word artwork. Run Tools/panel_vine.py in Blender for the panel perimeter. The Signika (weight 535) and Bree Serif licenses are next to the font files in Content/Data/Type.
