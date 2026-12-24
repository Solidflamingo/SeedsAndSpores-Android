"""Master compact contact cues, preserving the family and each plant's individual attack."""
from pathlib import Path
exec((Path(__file__).parent/'master_calls.py').read_text().split('assert len(set(k.lower()')[0])
import hashlib
seen=set()
for k in sorted(prompts):
 rec=records[k]
 family=rec['family']
 stage=list(grades).index(rec['grade']) if family else 3+int(bool(rec.get('base_id') in prompts))
 style=forms[family or k]
 if k in ('h01A','h02O','h040'):style='Silver'
 if k=='h03X':style='Pearl'
 source=read('Strike_'+style)
 tint=read('Cast109_'+k)
 # Keep the first contact crisp, and bring out the species texture after the hit.
 n=int(rate*(.195+.041*stage))
 t=np.arange(n)
 pitch=1.16-.063*stage+(int(hashlib.sha1(k.encode()).hexdigest()[:2],16)/255-.5)*.11
 y=np.interp(t*pitch,np.arange(len(source)),source,right=0)
 y+=.41*np.interp((t-530)*1.19,np.arange(len(tint)),tint,left=0,right=0)
 if stage>=3:y+=.26*np.interp((t-1250)*.73,np.arange(len(source)),source,left=0,right=0)
 y=np.tanh(y*.26/max(.001,np.sqrt(np.mean(y*y))))
 y*=np.minimum(1,t/27)*np.minimum(1,t[::-1]/(n*.42))**2
 y*=min(.91/max(abs(y)),(.118+.009*stage)/np.sqrt(np.mean(y*y)))
 assert .04<np.sqrt(np.mean(y*y))<.2,k
 seen.add(y.tobytes())
 save(dest/('SFX_Strike_'+k+'.wav'),y)
assert len(seen)==119
print(len(seen),'distinct impact files')
