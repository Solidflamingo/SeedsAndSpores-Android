from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Audio/SFX'
for name in 'KeepCommon KeepUncommon KeepRare KeepEpic KeepMythic KeepAncient MergeUncommon MergeRare MergeEpic MergeMythic MergeAncient VineLift VineLand'.split():
    obj=asset(base.parent/'Exports'/'BotanicalFX'/(name+'.wav'),replace=True)
    assert isinstance(obj,u.SoundWave)
    lib.save_loaded_asset(obj)
exec((base/'Tools'/'import_root_motion.py').read_text())
exec((base/'Tools'/'import_village.py').read_text().split("dest='/Game/Art/Gameplay/GroveUI'")[0])
u.log('Reward sounds and grove imported')
