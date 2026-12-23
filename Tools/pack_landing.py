from pathlib import Path
import struct
root=Path(__file__).resolve().parents[2]

def pack(prefix,name,count):
    folder=root/'Previews'/'Dewdrop'
    target=root/f'Project/Content/Data/{name}.frames'
    paths=[folder/f'{prefix}_{i:04d}.jpg' for i in range(1,count+1)]
    assert all(p.is_file() for p in paths)
    with target.open('wb') as out:
        for path in paths:
            data=path.read_bytes()
            assert data.startswith(bytes([255,216])) and data.endswith(bytes([255,217])),path
            out.write(struct.pack('<I',len(data))+data)
    print(name,count,target.stat().st_size)

if __name__=='__main__':
    pack('grove','Dewdrop',960)
    pack('land','Landing',330)
