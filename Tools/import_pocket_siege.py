"""Import only the original menu score from the local masters."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Audio/Music'
song=asset(base.parent/'Exports'/'PocketSiege.wav',replace=True)
assert isinstance(song,u.SoundWave)
song.set_editor_property('looping',True)
lib.save_loaded_asset(song,False)
u.log('Pocket Siege saved '+song.get_path_name())
