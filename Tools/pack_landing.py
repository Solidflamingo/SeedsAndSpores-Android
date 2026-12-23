from pathlib import Path
import struct
root=Path(__file__).resolve().parents[2]
with (root/'Project/Content/Data/Landing.frames').open('wb') as out:
 for i in range(1,109):
  data=(root/f'Previews/Dewdrop/land_{i:04d}.jpg').read_bytes()
  out.write(struct.pack('<I',len(data))+data)
