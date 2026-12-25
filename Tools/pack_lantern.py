"""Write the 60 fps garden loop to two source-controlled UE streams."""
import hashlib,struct,sys
from pathlib import Path
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parents[1]
frames=Path(sys.argv[1]) if len(sys.argv)>1 else root/"Saved/Menu141/finished"
seen=set()
samples=[]
for chunk in range(2):
    with (root/'Saved'/f'Orchard{chunk}.frames').open('wb') as stream:
        for i in range(1+chunk*330,331+chunk*330):
            path=frames/f'{i:04d}.jpg'
            data=path.read_bytes()
            seen.add(hashlib.sha256(data).digest())
            with Image.open(path) as frame:
                assert frame.size==(1440,810)
                if i in (1,2,659,660):samples.append(np.array(frame,dtype=float))
            stream.write(struct.pack('<I',len(data)))
            stream.write(data)
print('Unique',len(seen),'loop MAD',*[abs(samples[a]-samples[b]).mean() for a,b in [(0,1),(3,0),(2,3)]])
assert len(seen)==660
assert abs(samples[3]-samples[0]).mean()<1.6*max(abs(samples[0]-samples[1]).mean(),abs(samples[2]-samples[3]).mean())
for chunk in range(2):
    name=f'Orchard{chunk}.frames'
    (root/'Saved'/name).replace(root/'Tools/TitleArchive'/name)
