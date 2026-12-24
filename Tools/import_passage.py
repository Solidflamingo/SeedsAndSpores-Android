from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_wayhouse.py').read_text())
dest='/Game/Audio/SFX'
cue=asset(base.parent/'Exports'/'BotanicalFX'/'HutRattle.wav',replace=True)
assert isinstance(cue,u.SoundWave)
lib.save_loaded_asset(cue)
