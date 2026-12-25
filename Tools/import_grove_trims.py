from pathlib import Path
import unreal as u
src=Path(u.Paths.project_dir()).resolve().parent/'Exports'/'GroveUI'
for f in [src/'T_GroveTrims.png',src/'T_GrowthCard.png']:
    t=u.AssetImportTask()
    t.filename=str(f)
    t.destination_path='/Game/Art/Gameplay/GroveUI'
    t.automated=True
    t.replace_existing=True
    t.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex=u.EditorAssetLibrary.load_asset(t.destination_path+'/'+f.stem)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    u.EditorAssetLibrary.save_loaded_asset(tex)
