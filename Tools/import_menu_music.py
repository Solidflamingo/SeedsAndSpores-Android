import unreal as u
from pathlib import Path
import os
for name in os.environ.get('GARDEN_CUES','Canopy LogoBloom BudClick GardenStart SoilThump SpadeTwang GroveStart LeafPress DewSelect Purse RootPop SunSeed WaveClear RoyalBloom LeafRise').split():
    t=u.AssetImportTask()
    t.filename=str(Path(u.Paths.project_dir()).resolve().parent/'Exports'/'Menu18'/(name+'.wav'))
    t.destination_path='/Game/Audio/Music' if name=='Canopy' else '/Game/Audio/SFX'
    t.automated=True
    t.save=True
    t.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    assert u.EditorAssetLibrary.does_asset_exist(t.destination_path+'/'+name)
