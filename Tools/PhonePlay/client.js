import {Config,PixelStreaming} from '@epicgames-ps/lib-pixelstreamingfrontend-ue5.8';
const $=id=>document.getElementById(id),pad=$('surface');
const cfg=new Config({useUrlParams:false,initialSettings:{ss:'ws://'+location.host+location.pathname+'play',AutoConnect:false,AutoPlayVideo:true,StartVideoMuted:true,HoveringMouse:true,KeyboardInput:false,MouseInput:false,TouchInput:false,GamepadInput:false,WaitForStreamer:true,TimeoutIfIdle:false}});
const ps=new PixelStreaming(cfg,{videoElementParent:$('screen')});
const emit=(name,...values)=>ps.toStreamerHandlers.get(name)?.(values);
const key=(code)=>{emit('KeyDown',code,0);setTimeout(()=>emit('KeyUp',code),100)};
const sound=on=>{
 const a=ps._webRtcController?.streamController?.audioElement;
 for(const media of [...document.querySelectorAll('audio,video'),a].filter(Boolean)){
   media.muted=!on;media.play().catch(()=>{});
 }
 $('sound').classList.toggle('on',on);
};
const full=()=>{if(document.fullscreenElement)document.exitFullscreen();else document.documentElement.requestFullscreen?.().catch(()=>{})};
$('full').onclick=full;
$('sound').onclick=()=>sound(!$('sound').classList.contains('on'));
$('home').onclick=()=>key(36);$('build').onclick=()=>key(66);$('bag').onclick=()=>key(75);
$('plus').onclick=()=>emit('MouseWheel',120,32767,32767);
$('minus').onclick=()=>emit('MouseWheel',-120,32767,32767);
$('back').onclick=()=>{emit('MouseDown',2,32767,32767);emit('MouseUp',2,32767,32767)};
$('go').onclick=()=>{ $('cover').hidden=true;ps.play();sound(true);emit('MouseEnter');full() };
const watch=setInterval(()=>{
 const video=document.querySelector('video');
 if(video?.videoWidth && video.readyState>=2){
  clearInterval(watch);$('state').textContent='The garden is ready';$('go').disabled=false;$('go').textContent='Play with sound';
 }
},200);
setTimeout(()=>{if($('go').disabled){$('state').textContent='Still connecting. Check that the game is running on the PC.';$('go').disabled=false;$('go').textContent='Reconnect';$('go').onclick=()=>location.reload()}},45000);
const points=new Map(),held=new Set();
let down=false,timer,last=[32767,32767],multi=false;
const move=p=>{emit('MouseMove',p[0],p[1],0,0);last=p};
const xy=e=>{const r=pad.getBoundingClientRect();return [(e.clientX-r.left)/r.width,(e.clientY-r.top)/r.height].map(v=>Math.round(65535*Math.max(0,Math.min(1,v))))};
const press=()=>{down=true;emit('MouseDown',0,...last)};
const release=()=>{if(down)emit('MouseUp',0,...last);down=false};
function pan(keys){for(const k of held)if(!keys.includes(k)){emit('KeyUp',k);held.delete(k)}
 for(const k of keys)if(!held.has(k)){emit('KeyDown',k,0);held.add(k)}}
pad.onpointerdown=e=>{
 e.preventDefault();pad.setPointerCapture(e.pointerId);points.set(e.pointerId,[e.clientX,e.clientY]);
 if(points.size>1){multi=true;clearTimeout(timer);release();return}
 emit('MouseEnter'); move(xy(e));timer=setTimeout(press,175);
};
pad.onpointermove=e=>{
 if(!points.has(e.pointerId))return;
 if(!multi){move(xy(e));return}
 const [x,y]=points.get(e.pointerId),dx=e.clientX-x,dy=e.clientY-y;
 pan([dx>15?37:dx<-15?39:0,dy>15?38:dy<-15?40:0].filter(Boolean));
};
pad.onpointerup=e=>{
 clearTimeout(timer);points.delete(e.pointerId);
 if(multi){pan([]);if(!points.size)multi=false;return}
 move(xy(e));if(!down)press();release();
};
window.onblur=pad.onpointercancel=()=>{clearTimeout(timer);pan([]);release();points.clear();multi=false};
document.oncontextmenu=e=>e.preventDefault();
ps.connect();
