from pathlib import Path

# Unreal runs Python scripts with the project directory as its working directory.
import unreal as u
src=Path(u.Paths.project_dir()).resolve()/'Tools'
pipeline=(src/'import_orchard_keeper.py').read_text()
exec(pipeline[:pipeline.index("asset(base.parent/")]+pipeline[pipeline.index("m=lib.load_asset"):pipeline.index("for name in")]+
    "for name in ['RestFace','RestPalmL','RestPalmR','FocusFace','JoyFace','WonderFace']:"+pipeline[pipeline.index(":"+chr(10)+"    obj=asset")+1:])
