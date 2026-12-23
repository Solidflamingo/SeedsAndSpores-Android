from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'refresh_soil.py').read_text().replace('T_Earth','T_GroveLawn'))
exec((base/'Tools'/'import_garden.py').read_text().split("material('Earth',13)")[0])
tex=lib.load_asset(dest+'/T_GroveLawn')
tex.set_editor_property('srgb',True)
lib.save_loaded_asset(tex)
material('GroveLawn',10)
u.log('Garden turf imported')
