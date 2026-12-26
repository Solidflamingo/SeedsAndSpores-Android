# Orchard art
The committed Content files work without regenerating the art.

* Run orchard_keeper.py and orchard_wear.py in Blender with the existing Garden exports and the Fabric034 CC0 displacement swatch at Exports/Bench/T_Fabric034.jpg. Use import_orchard_keeper.py and import_orchard_textiles.py in the Unreal project after the underlying loom and bench art has been imported.
* From this folder, copy the same swatch, make the Art directory and run npm ci --ignore-scripts. Decode it with ffmpeg -i T_Fabric034.jpg -pix_fmt gray -frames:v 1 -f rawvideo swatch.gray, then run node felt.js, node panels.js and node counters.js. The three output PNGs in Art are installed under Content/Data as GardenCaps.png, SewnPanel.png and GardenCounters.png respectively.
* Swatch from https://ambientcg.com/view?id=Fabric034 released under CC0. The rest of the UI is authored directly at the nine-slice coordinates used in SeedSporeDefenseHUD.
Run node mended.js to generate the menu layers. Install Art/MendedBase.png as Content/Data/FeltGarden.png alongside Sprout0.png, Sprout1.png and Sunpool.png.

## Shared controls

Use the same GardenCaps, GardenCounters and SewnPanel rendering path for the title, Help and the in-game Field Guide. Add new button labels to Tools/button_words.py and regenerate the atlas. Compare both Seeds pages with -GardenRaceCheck at mobile aspect ratio before release.
