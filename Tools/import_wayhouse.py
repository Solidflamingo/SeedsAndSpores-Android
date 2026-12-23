from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
obj=asset(base.parent/'Exports/Garden/SM_GroveWayhouse.fbx',replace=True)
obj.set_material(0,lib.load_asset(dest+'/M_Foliage'))
lib.save_loaded_asset(obj)
dest='/Game/Art/Gameplay/GroveUI'
tex=asset(base.parent/'Exports/Garden/T_Wayhouse.png',replace=True)
tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
lib.save_loaded_asset(tex)
