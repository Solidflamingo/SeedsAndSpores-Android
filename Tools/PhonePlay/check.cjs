const {chromium}=require('playwright-core'),fs=require('fs');
(async()=>{
const b=await chromium.launch({channel:'chrome',headless:true,args:['--mute-audio','--autoplay-policy=no-user-gesture-required']});
try{
const page=await b.newPage({viewport:{width:932,height:430},hasTouch:true,isMobile:true});
page.on('pageerror',e=>console.log('ERROR',e.message));
page.on('console',m=>{if(m.type()==='error'||m.type()==='warning')console.log(m.text().slice(0,135))});
const url=fs.readFileSync('test.log','utf8').split(/\s+/)[2];
await page.addInitScript(()=>{const Base=window.RTCPeerConnection;window.RTCPeerConnection=class extends Base{constructor(...a){super(...a);window.rtc=this}}});
await page.goto(url);
await page.locator('#go').tap({timeout:12000});
await page.waitForTimeout(800);
await page.screenshot({path:'ready.png'});
await page.locator('#bag').tap();await page.waitForTimeout(800);
await page.screenshot({path:'bag.png'});
await page.locator('#bag').tap();await page.waitForTimeout(400);
const r=await page.locator('#surface').boundingBox();
for(const [x,y] of [[.735,.854],[.55,.47]]){await page.touchscreen.tap(r.x+r.width*x,r.y+r.height*y);await page.waitForTimeout(1400)}
await page.screenshot({path:'placed.png'});
console.log(await page.evaluate(async()=>Array.from((await window.rtc.getStats()).values()).filter(s=>s.type==='inbound-rtp').map(s=>[s.kind,s.bytesReceived,s.totalAudioEnergy,s.framesDecoded])));
await page.locator('#minus').tap();
await page.waitForTimeout(500);
await page.screenshot({path:'zoom.png'});
}finally{await b.close()}
})();
