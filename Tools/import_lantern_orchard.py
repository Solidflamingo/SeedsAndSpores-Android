"""Refresh the duplicate cue and the two orchard audio assets."""
from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
for job in ('markers','badges'):
    script=(base/'Tools'/('import_roll_'+job+'.py')).read_text()
    exec(script.replace("('Spore','Bloom','Twins')","('Twins',)"))
for key,src,dest in [('Honeylight',base.parent/'Exports','/Game/Audio/Music'),
                     ('OrchardEnter',base.parent/'Exports'/'BotanicalFX','/Game/Audio/SFX')]:
    song=asset(src/(key+'.wav'),replace=True)
    assert isinstance(song,u.SoundWave)
    lib.save_loaded_asset(song,False)
