const http=require('node:http'),os=require('node:os'),path=require('node:path'),fs=require('node:fs');
const {randomBytes}=require('node:crypto'), {spawn}=require('node:child_process');
const {WebSocketServer}=require('ws'), QR=require('qrcode');
const test=process.argv.includes('--test'), root=path.resolve(__dirname,'../..');
const interfaces=Object.values(os.networkInterfaces()).flat();
const iface=interfaces.find(x=>test?x.address==='127.0.0.1':x.family==='IPv4'&&!x.internal&&/^(192\.168\.|10\.|172\.(1[6-9]|2\d|3[01])\.)/.test(x.address));
const addr=iface?.address;
if(!addr) throw Error("Connect to your home network before starting.");
const secret='/'+randomBytes(20).toString('hex'),url='http://'+addr+':8098'+secret+'/';
const send=(ws,type,fields={})=>{if(ws?.readyState===1)ws.send(JSON.stringify({type,...fields}))};
let game,client,engine,id=0,connected=false,ready=false;
const config={peerConnectionOptions:{iceServers:[]}};
const server=http.createServer((req,res)=>{
 const file=req.url===secret+'/'?'index.html':req.url===secret+'/client.js'?'client.bundle.js':null;
 if(!file||req.headers.host!==addr+':8098'){res.writeHead(404).end();return}
 res.writeHead(200,{'Content-Type':file.endsWith('js')?'text/javascript':'text/html; charset=utf-8','Cache-Control':'no-store','Referrer-Policy':'no-referrer'});
 res.end(fs.readFileSync(path.join(__dirname,file)));
});
const ue=new WebSocketServer({host:'127.0.0.1',port:8898,maxPayload:262144});
const viewer=new WebSocketServer({noServer:true,maxPayload:262144});
server.on('connection',socket=>{
 const peer=socket.remoteAddress?.split('.');
 const mask=iface.netmask.split('.');
 if(peer?.length!==4||addr.split('.').some((n,i)=>(n&mask[i])!==(peer[i]&mask[i]))) socket.destroy();
});
server.on('upgrade',(req,sock,head)=>{
 if(req.url!==secret+'/play'||req.headers.origin!=='http://'+addr+':8098'||client){sock.destroy();return}
 viewer.handleUpgrade(req,sock,head,ws=>viewer.emit('connection',ws,req));
});
function bind(ws,isGame){
 send(ws,'config',config);
 ws.on('error',()=>ws.terminate());
 ws.on('message',data=>{
  let m;try{m=JSON.parse(data)}catch{return}
  if(!m||typeof m.type!=='string')return;
  if(test)console.log(isGame?'UE':'Phone',m.type);
  if(m.type==='ping')return send(ws,'pong',{time:m.time});
  if(isGame){
   if(m.type==='endpointId'){ready=true;send(ws,'endpointIdConfirm',{committedId:'Grove'});send(client,'streamerList',{ids:['Grove']});return}
   if(m.playerId!==String(id))return;
   if(['offer','answer','iceCandidate'].includes(m.type))send(client,m.type,m);
   if(m.type==='disconnectPlayer')client?.close();
  }else{
   if(m.type==='listStreamers')return send(ws,'streamerList',{ids:ready?['Grove']:[]});
   if(m.type==='subscribe'&&ready&&!connected){
    connected=true;send(engine,'playerConnected',{playerId:String(id),dataChannel:true,sfu:false});return;
   }
   if(connected&&['answer','iceCandidate'].includes(m.type))send(engine,m.type,{...m,playerId:String(id)});
  }
 });
}
ue.on('connection',ws=>{
 if(engine)return ws.close();engine=ws;bind(ws,true);send(ws,'identify');
 ws.on('close',()=>{engine=null;ready=false;client?.close()});
});
viewer.on('connection',ws=>{
 client=ws;id++;bind(ws,false);
 ws.on('close',()=>{if(connected)send(engine,'playerDisconnected',{playerId:String(id)});connected=false;client=null});
});
server.listen(8098,addr,async()=>{
 console.log('Phone link',url);
 if(!test){
  console.log('Press Enter here to stop Phone Play. Do not share the private QR code.');
  process.stdin.once('data',()=>process.exit(0));
  const page=path.join(__dirname,'session.html');
  fs.writeFileSync(page,'<meta charset="utf-8"><title>Seeds and Spores</title><body style="text-align:center;background:#132e27;color:#ffe3aa;font:19px system-ui"><h1>Seeds and Spores</h1><p>Scan with your phone on the same home network.</p><img width="330" src="'+await QR.toDataURL(url,{width:660})+'"><p>'+url+'</p><p>Keep this link private. Close the Phone Play console to end the session.</p>');
  spawn('explorer.exe',[page],{windowsHide:true});
 }
 const exe='A:/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe';
 game=spawn(exe,[path.join(root,'SeedsAndSpores.uproject'),'-game','-EnablePlugins=PixelStreaming2','-PixelStreamingURL=ws://127.0.0.1:8898','-PixelStreamingEncoderCodec=H264','-RenderOffscreen','-ResX=1600','-ResY=900','-ForceRes','-unattended','-AudioMixer','-nosplash','-nop4','-ExecCmds=t.MaxFPS 45','-abslog='+path.join(root,'Saved/Logs/PhonePlay.log')],{cwd:root,stdio:'ignore',windowsHide:true});
 game.on('exit',()=>process.exit(0));
});
process.on('exit',()=>{game?.kill();if(!test)fs.rmSync(path.join(__dirname,'session.html'),{force:true})});
process.on('SIGINT',()=>process.exit(0));
process.on('SIGTERM',()=>process.exit(0));
if(!test){
 process.on('SIGHUP',()=>process.exit(0));
 let idleSince=Date.now();
 setInterval(()=>{if(client)idleSince=Date.now();else if(Date.now()-idleSince>600000)process.exit(0)},30000);
}
if(test)setTimeout(()=>process.exit(0),180000);

