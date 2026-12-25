"""Import the Blender kick set and matching ElevenLabs effects."""
from pathlib import Path
tools=Path(__file__).resolve().parent
exec((tools/'import_roll_markers.py').read_text().split('for kind in')[0])
for kind in ('Eyes','Cloud','Flash'):
    mesh=asset(folder/('SM_Kick'+kind+'.fbx'),replace=True)
    mesh.set_material(0,paint)
    lib.save_loaded_asset(mesh,False)
    u.log('Roll badge '+kind+' '+str(mesh.get_bounds().box_extent))
dest='/Game/Audio/SFX'
for name in ('BootThock','PollenPoof','CrownGoal'):
    cue=asset(folder/(name+'.wav'),replace=True)
    assert isinstance(cue,u.SoundWave)
    lib.save_loaded_asset(cue,False)
