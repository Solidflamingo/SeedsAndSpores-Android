from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
mat=lib.load_asset(dest+'/M_Foliage')
assert mat
for name in 'KeeperCottage Windmill MillSails Glasshouse FarmStand LilyPool Allotment0 Allotment1 Allotment2 Pickets Drift0 Drift1 Drift2 ChimneyPuff Skipper'.split():
    obj=asset(base.parent/f'Exports/Garden/SM_{name}.fbx',replace=True)
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
dest='/Game/Art/Gameplay/GroveUI'
for i in range(1,46):
    tex=asset(base.parent/'Exports/GrovePests/Portraits'/f'T_PestFace{i:02}.png',replace=True)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('never_stream',True)
    tex.set_editor_property('filter',u.TextureFilter.TF_BILINEAR)
    lib.save_loaded_asset(tex)
u.log('Village and portraits imported')
