from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Audio/SFX'
for family in ('Amethyst','Aquamarine','Diamond','Emerald','Opal','Ruby','Sapphire','Topaz'):
    for action in ('Pick','Fuse'):
        call=asset(base.parent/'Exports'/'BotanicalFX'/(action+family+'.wav'),replace=True)
        assert isinstance(call,u.SoundWave)
        lib.save_loaded_asset(call,False)
        u.log('Seed sound saved '+call.get_path_name())
