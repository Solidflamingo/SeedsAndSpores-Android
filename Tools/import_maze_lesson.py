# Run after the GardenMazePlate capture. Keep the exact viewport aspect and projection.
from pathlib import Path
import unreal as u
root=Path(u.Paths.project_dir()).resolve()
exec((root/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/GroveUI'
for name in ['MazeOpen','MazeFirst','MazeBoth']:
    src=root/'Saved'/'Screenshots'/'FieldGuide'/(name+'.png')
    path=src.with_name('T_'+src.name)
    path.write_bytes(src.read_bytes())
    tex=asset(path,replace=True)
    tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('compression_no_alpha',True)
    tex.set_editor_property('srgb',True)
    tex.set_editor_property('never_stream',True)
    lib.save_loaded_asset(tex)
