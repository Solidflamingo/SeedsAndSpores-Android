from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/GroveUI'
for name in ('T_GroveMotion','T_LuckyPetals','T_GroveCasts'):
    tex=asset(base.parent/'Exports'/'Garden'/(name+'.png'),replace=True)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('filter',u.TextureFilter.TF_BILINEAR)
    lib.save_loaded_asset(tex)
