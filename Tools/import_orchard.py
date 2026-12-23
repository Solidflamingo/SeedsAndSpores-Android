from pathlib import Path
import unreal as u
base=Path(u.Paths.project_dir()).resolve()
exec((base/'Tools'/'import_edging.py').read_text().split('def material(')[0])
dest='/Game/Art/Gameplay/Garden'
mat=lib.load_asset(dest+'/M_Foliage')
assert mat
for name in 'Meadow0 Meadow1 Meadow2 GeraniumPots Apiary BirdBath Toadstools Lavender StonePosy MazeHedge5 MazeHedge6 MazeHedge7'.split():
    obj=asset(base.parent/f'Exports/Garden/SM_{name}.fbx',replace=True)
    obj.set_material(0,mat)
    lib.save_loaded_asset(obj)
u.log('Orchard imported')
