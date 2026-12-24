from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Audio/SFX'
for name in ('PullEpic','PullMythic','PullAncient'):
    cue=asset(base.parent/'Exports'/'BotanicalFX'/(name+'.wav'),replace=True)
    assert isinstance(cue,u.SoundWave)
    lib.save_loaded_asset(cue)
