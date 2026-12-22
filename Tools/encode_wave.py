"""Mux the game viewport with its own main output. Resample on wall clock."""
from pathlib import Path
import subprocess, shutil, bisect, sys
import numpy as np

project=Path(__file__).resolve().parents[1]
ffmpeg=shutil.which('ffmpeg') or str(next((project/'Saved'/'VideoTools').rglob('ffmpeg*.exe')))
wave=next((arg for arg in sys.argv[1:] if arg in ('5','8')),'')
base=project/'Saved'/('WaveCapture'+wave)
out=project.parent/'Previews'/(f'Wave {wave}.mp4' if wave else 'Garden Combat.mp4' if '--maze' in sys.argv else 'Wave Three Botanical.mp4')
hz,channels,duration=(base/'info.txt').read_text().split()
hz,channels,duration=int(hz),int(channels),float(duration)
assert hz and channels
data=np.loadtxt(base/'frames.txt')
timestamps=data[:,0]
w,h=map(int,data[0,1:])
assert (data[:,1:]==[w,h]).all()
size=w*h*4
assert len(timestamps)*size==(base/'picture.bgra').stat().st_size
samples=np.fromfile(base/'mixer.f32',dtype='<f4')
soundtime=len(samples)/channels/hz
rms=np.sqrt(np.mean(samples**2))
print('frames',len(data),w,h,'intervals',np.percentile(np.diff(timestamps),[50,95,100]))
print('video',duration,'audio',soundtime,'RMS',rms,'peak',np.abs(samples).max())
assert rms>1e-5 and abs(soundtime-duration)<1.0
fps=30
command=[ffmpeg,'-y','-v','error','-f','rawvideo','-pixel_format','bgra','-video_size',f'{w}x{h}',
         '-framerate',str(fps),'-i','pipe:0','-f','f32le','-ar',str(hz),'-ac',str(channels),
         '-i',str(base/'mixer.f32'),'-c:v','libx264','-threads','6','-pix_fmt','yuv420p','-preset','veryfast',
         '-crf','16','-af',f'atempo={soundtime/duration:.8f},volume={min(8,.075/rms):.5f},acompressor=threshold=0.25:ratio=3:attack=2:release=65,alimiter=limit=0.9:level=0:latency=1,apad',
         '-ac','2','-ar','48000','-c:a','aac','-b:a','192k','-shortest','-movflags','+faststart',str(out)]
with subprocess.Popen(command,stdin=subprocess.PIPE) as proc, (base/'picture.bgra').open('rb') as src:
    last=-1
    for i in range(round(fps*duration)):
        t=i/fps
        j=min(len(data)-1,bisect.bisect_left(timestamps,t))
        if j>0 and abs(timestamps[j-1]-t)<abs(timestamps[j]-t):j-=1
        if j!=last:
            src.seek(j*size)
            pixels=src.read(size)
            last=j
        proc.stdin.write(pixels)
    proc.stdin.close()
    if proc.wait():raise RuntimeError('Encoder failed')
print(out, out.stat().st_size)

