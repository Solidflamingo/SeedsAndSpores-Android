"""Bring the three Blender-rendered combination badges into the seed rail."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
src=base.parent/'Exports'/'GroveUI'
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/GroveUI'
for key in ('Spore','Bloom','Twins'):
    tex=asset(src/('T_Roll'+key+'.png'),replace=True)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    u.EditorAssetLibrary.save_loaded_asset(tex)
    u.log('Roll badge '+tex.get_path_name())
