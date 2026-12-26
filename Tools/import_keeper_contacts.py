from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_roll_markers.py').read_text().split('for kind in')[0])
mesh=asset(folder/'SM_KickFlash.fbx',replace=True)
mesh.set_material(0,paint)
lib.save_loaded_asset(mesh,False)
dest='/Game/Audio/SFX'
for key in ('CanRain','HeelPop','ForgeStrike','LeafFlick','SeedHappy'):
    cue=asset(base.parent/'Exports'/'Menu18'/(key+'.wav'),replace=True)
    assert isinstance(cue,u.SoundWave)
    lib.save_loaded_asset(cue,False)
