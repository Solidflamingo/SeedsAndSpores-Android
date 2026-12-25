from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
folder=base.parent/'Exports'/'BotanicalFX'
dest='/Game/Audio/SFX'
for name in ('BudShiver','BudBreak','CrownBreak','BudSparkle','SpadeSlam','MouldRise','SpadeWhip','SeedSurge'):
    obj=asset(folder/(name+'.wav'),replace=True)
    assert isinstance(obj,u.SoundWave)
    lib.save_loaded_asset(obj)
