const $=id=>document.getElementById(id), face=$('display'), ctx=face.getContext('2d');
const gallery=[], cap=204800, lamps=['#ffffff','#ff5e7e','#38bdf8','#4ade80','#facc15','#a855f7'];
let rx, profile, current=0, page='view', bright=1, lampIdx=0, busy=false, startX=0, timer, lastTouch=Date.now(), syncedClock='';
const names=['Gallery','Slideshow','Flashlight','Light','Delete','Settings','Update','Power off'];
const colors=['#387fff','#fa9448','#16b6bc','#e9ad35','#ef5664','#7365ed','#38ae82','#64748b'];
const paths=[
'M-10 -8H10V8H-10ZM-6 4L-1 -2L3 2L6 -1L9 4',
'M-8 -10H10V7H-8ZM-12 -6V11H6M-2 -5L4 -1L-2 3Z',
'M-10 -11H10V-6L5 0V11H-5V0L-10 -6ZM-9 -6H9M0 1V4',
'M0 -7A7 7 0 1 0 .01 -7M0 -13V-10M0 10V13M-13 0H-10M10 0H13M-9 -9L-7 -7M7 7L9 9M-9 9L-7 7M7 -7L9 -9',
'M-11 -7H11M-4 -8V-11H4V-8M-8 -7L-6 11H6L8 -7M-3 -3V6M3 -3V6',
'M0 -6A6 6 0 1 0 .01 -6M0 -11A11 11 0 1 0 .01 -11M0 -14V-10M0 10V14M-14 0H-10M10 0H14',
'M0 -11V5M-6 -1L0 5L6 -1M-10 9H10',
'M0 -11V-1M-7 -6A9 9 0 1 0 7 -6'];
function circle(c,x,y,r,color){c.fillStyle=color;c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fill()}
function wallpaper(day){
 const a=document.createElement('canvas');a.width=a.height=240;
 const c=a.getContext('2d'),g=c.createLinearGradient(0,0,0,240);
 const pal=day?['#17225e','#c96b86','#ffc58a','#7d526c','#182442']:['#031228','#0a6481','#88eccd','#216079','#051128'];
 pal.forEach((v,i)=>g.addColorStop(i/4,v));c.fillStyle=g;c.fillRect(0,0,240,240);
 for(let i=0;i<76;i++)circle(c,i*83%240,i*i*13%94,i%3/3,'#ffffffaa');
 circle(c,146,88,28,day?'#fff2bc':'#d6fff8');
 for(let i=0;i<3;i++){
  c.fillStyle=(day?['#aa5967','#6d435f','#20213c']:['#31768b','#104760','#061e31'])[i];
  c.beginPath();c.moveTo(0,137);
  for(let x=0;x<245;x+=4)c.lineTo(x,105+12*i-0.29*Math.abs(x-136)+10*Math.sin(x/21+i)+Math.sin(x*42)*3+5*Math.cos(x/8+i));
  c.lineTo(240,137);c.fill()
 }
 for(let i=0;i<130;i++){c.fillStyle=i%2?'#ffffff59':'#160f352a';c.fillRect(142+Math.sin(i*5)*i/3,138+i*.8,2+i%14,1)}
 c.fillStyle='#0c1020aa';c.beginPath();c.roundRect(52,188,136,24,12);c.fill();
 c.fillStyle='#ffffff';c.font='600 12px Arial';c.textAlign='center';c.fillText('Tony E-Badge',120,204);
 return a
}
function label(t,y,size=15,color='white'){ctx.fillStyle=color;ctx.font='600 '+size+'px Arial';ctx.textAlign='center';ctx.fillText(t,120,y,205)}
function render(){
 ctx.fillStyle='#080b13';ctx.fillRect(0,0,240,240);
 face.style.filter='brightness('+(page==='Flashlight'?1:bright)+')';
 let hint='Tap screen to return to menu';
 if(page==='view'||page==='Slideshow'){
  let item=gallery[current];
  ctx.drawImage(item.frames[Math.floor(Date.now()/125)%item.frames.length],0,0,240,240);
  hint=page==='view'?'Swipe left/right to browse gallery, or tap for menu':'Slideshow • tap to stop'
 }else if(page==='menu'){
  names.forEach((n,i)=>{
   let a=i*Math.PI/4,x=120+82*Math.sin(a),y=120-82*Math.cos(a);
   circle(ctx,x,y,21,colors[i]);
   ctx.save();ctx.translate(x,y);ctx.strokeStyle='white';ctx.lineWidth=2;ctx.lineJoin='round';ctx.stroke(new Path2D(paths[i]));ctx.restore()
  });
  label('Tony',112,15,'#ffffff');label('E-Badge',129,12,'#a9cfff');
  label(syncedClock||new Date().toLocaleTimeString('en-US',{hour:'numeric',minute:'2-digit',hour12:true}),148,11,'#7dd3fc');
  hint='Choose an icon or tap center for gallery'
 }else if(page==='off'){ctx.fillStyle='#000';ctx.fillRect(0,0,240,240);hint='Tap screen or press Screen to wake'}
 else if(page==='Flashlight'){ctx.fillStyle='#ffffff';ctx.fillRect(0,0,240,240);hint='Flashlight • tap to go back'}
 else if(page==='Light'){ctx.fillStyle=lamps[lampIdx];ctx.fillRect(0,0,240,240);hint='Tap right to change color, left to go back'}
 else if(page==='Settings'){label('Tony E-Badge',52,18,'#a9cfff');label('Brightness  '+Math.round(bright*100)+'%',96);label('BG02 · V35922',132,14);label('LJ733_MB_V1.5',156,13,'#94a3b8');label('‹ Back',198);hint='Tap brightness to cycle levels'}
 else if(page==='Delete'){label('Delete media?',94);label('Cancel     Delete',148,16,'#ff9898');hint='Removes current item from gallery'}
 else if(page==='Update'){label('BG02 UPDATE',92,18,'#38bdf8');label('RCSP BLE Ready',126,14,'#a9cfff');label('AE00 · chipkey 0xB165',152,12,'#94a3b8');label('‹ Back',196);hint='Wireless BLE OTA mode'}
 else if(page==='Power off'){label('Power off?',94,18);label('Cancel     Confirm',148,16,'#ff9898');hint='Tap Confirm to turn off screen'}
 else if(page==='Find equipment'){label('Find equipment',100,18,'#38bdf8');label('Tony E-Badge',136,15,'#ffffff');label('BG02',162,13,'#94a3b8')}
 $('hint').textContent=hint
}
function show(p){lastTouch=Date.now();clearInterval(timer);page=p==='Gallery'?'view':p;if(page==='Slideshow')timer=setInterval(()=>step(1),2400);render()}
function step(d){current=(current+d+gallery.length)%gallery.length;refresh()}
function refresh(){
 if(rx)rx.setSize(gallery[current].bytes||24576);
 $('list').replaceChildren();
 gallery.forEach((item,i)=>{let b=document.createElement('button');b.title=item.name;b.setAttribute('aria-label',item.name);b.style.backgroundImage='url('+item.thumb+')';b.className=i===current?'active':'';b.onclick=()=>{current=i;show('view');refresh()};$('list').append(b)});
 $('space').textContent=Math.floor(free()/1024)+' KiB available';render()
}
function free(){return cap-gallery.reduce((n,x)=>n+x.bytes,0)}
function add(frames,bytes,name){let a=document.createElement('canvas');a.width=a.height=64;a.getContext('2d').drawImage(frames[0],0,0,64,64);gallery.push({name,bytes,frames,thumb:a.toDataURL()})}
face.onpointerdown=e=>{startX=e.clientX;face.setPointerCapture(e.pointerId)};
face.onpointerup=e=>{
 const r=face.getBoundingClientRect(),x=240*(e.clientX-r.left)/r.width-120,y=240*(e.clientY-r.top)/r.height-120;
 if(page==='view'&&Math.abs(e.clientX-startX)>28)return step(e.clientX<startX?1:-1);
 if(page==='off'||page==='Slideshow')return show('view');
 if(page==='menu')return show(Math.hypot(x,y)<49?'view':names[(Math.round(Math.atan2(x,-y)*4/Math.PI)+8)%8]);
 if(page==='Light'){if(x>0){lampIdx=(lampIdx+1)%lamps.length;return render()}return show('menu')}
 if(page==='Settings'&&y<0&&y>-52){bright=bright<=.26?1:bright-.25;return render()}
 if(page==='Delete'&&x>0&&y>0&&y<53){if(gallery.length>1){gallery.splice(current,1);step(0)}return show('view')}
 if(page==='Power off'&&x>0&&y>0&&y<53)return show('off');
 show('menu')
};
$('power').onclick=()=>show(page==='off'?'view':'off');
$('back').onclick=()=>show(page==='menu'||page==='off'?'view':'menu');
$('home').onclick=()=>show('menu');
$('find').onclick=()=>{if(rx){exchange(legacy.buildFindDevice(true));show('Find equipment')}};
$('idle').onchange=()=>lastTouch=Date.now();
document.addEventListener('pointerdown',()=>lastTouch=Date.now());
setInterval(()=>{const w=Number($('idle').value)*1000;if(page!=='off'&&w&&Date.now()-lastTouch>=w&&!busy)show('off')},1000);
setInterval(()=>{if((page==='view'||page==='Slideshow')&&gallery[current].frames.length>1)render()},125);
function sync(){
 exchange(legacy.buildSyncTime());
 const v=rx.clockValue();syncedClock=((v>>>12)&31)+':'+String((v>>>6)&63).padStart(2,'0');
 $('status').textContent='Clock synced • '+syncedClock;render()
}
$('sync').onclick=()=>{if(rx)sync()};
$('pair').onclick=()=>{
 if(!rx||busy)return;
 rx.disconnect();
 const send=(m,k,p=[])=>exchange(fit.buildFitProFrame(m,k,Uint8Array.from(p)));
 send(18,10,[2]);send(26,28);send(21,6,[0]);sync();send(18,255,[1]);send(18,21,[1]);
 send(26,10);send(26,12);profile=fit.parseDialInfo(send(32,2));send(32,3);
 $('status').textContent='Handshake OK • '+profile.mchModel+' • '+profile.shortPkgLength+' B'
};
function hexHead(bytes,limit=12){return Array.from(bytes.slice(0,limit),b=>b.toString(16).padStart(2,'0')).join(' ')+(bytes.length>limit?' …':'')}
function logLine(text){$('log').textContent=(text+'\n'+$('log').textContent).slice(0,4000);if(window.BadgeLink&&BadgeLink.log)BadgeLink.log(text)}
function fragment(bytes){
 if(bytes.length>520)throw Error('Fragment too long');
 const mem=new Uint8Array(rx.memory.buffer);mem.set(bytes,rx.fragment());
 const n=rx.ingest(bytes.length,free(),Number($('charge').checked));
 if(n<0)throw Error('Invalid fragment');
 return mem.slice(rx.output(),rx.output()+n)
}
function exchange(frame,want){
 let result;
 for(let i=0;i<frame.length;i+=200)result=fragment(frame.slice(i,i+200));
 const out=result.slice(8);
 let code=fit.parseDialStatusCode(out);
 logLine(frame[3].toString(16)+'/'+frame[5]+'  '+frame.length+'B  →  '+(want===undefined?out.length+'B':code));
 if(want!==undefined&&code!==want)throw Error(code===4?'Unplug charging first':code===5?'Not enough space':'Transfer verification failed');
 return out
}
function push(bytes,type){
 if(!profile?.shortPkgLength)throw Error('Unable to determine packet size');
 let blob=fit.buildDialFileBlob(bytes);
 exchange(fit.buildFitProStorageRequest());
 exchange(fit.buildDialStart(fit.buildDialStartPayload({dialType:type,fileSize:blob.length})),1000);
 let i=0;
 for(let pos=0;pos<blob.length;pos+=profile.shortPkgLength)exchange(fit.buildDialDataChunk(++i,blob.slice(pos,pos+profile.shortPkgLength)),1000+i);
 exchange(fit.buildDialFinish(blob),2);
 return new Uint8Array(rx.memory.buffer).slice(rx.media(),rx.media()+rx.length())
}
function jpeg(source,q){
 let a=document.createElement('canvas');a.width=a.height=240;
 let c=a.getContext('2d'),w=source.videoWidth||source.width,h=source.videoHeight||source.height,k=Math.min(w,h);
 c.drawImage(source,(w-k)/2,(h-k)/2,k,k,0,0,240,240);
 return codec.encodeBaselineJpeg444(c.getImageData(0,0,240,240),{quality:q})
}
function decode(data){return createImageBitmap(new Blob([data],{type:'image/jpeg'}))}
async function unpack(data){
 const frames=[],v=new DataView(data.buffer,data.byteOffset,data.length);
 for(let i=12;i+8<data.length;i++){
  const id=v.getUint32(i);
  if(id!==0x30306463&&id!==0x30306264)continue;
  let len=v.getUint32(i+4,true);
  if(len<4||i+8+len>data.length||v.getUint16(i+8)!==0xffd8)continue;
  if(frames.length>=180)throw Error('Video too long');
  frames.push(await decode(data.slice(i+8,i+8+len)));i+=7+len
 }
 if(!frames.length)throw Error('Unable to display the video');return frames
}
function eventAt(v,name){return new Promise((resolve,reject)=>{const fail=()=>reject(Error('Video not supported'));v.onerror=fail;let id=setTimeout(fail,8000);v['on'+name]=()=>{clearTimeout(id);resolve()}})}
async function upload(file,movie){
 if(!file||busy||!rx)return;
 busy=true;let url=URL.createObjectURL(file),bar=$('bar'),status=$('status');
 try{
  bar.value=0;status.textContent='Preparing file locally…';let data;
  if(movie){
   let v=document.createElement('video');v.muted=true;v.playsInline=true;
   let ready=eventAt(v,'loadeddata');v.src=url;await ready;
   const frames=[];let count=Math.min(24,Math.ceil(v.duration*8));
   for(let i=0;i<count;i++){
    let seek=eventAt(v,'seeked');v.currentTime=Math.min(v.duration/2+i/16,(i+.25)/8);await seek;
    frames.push(jpeg(v,43));bar.value=(i+1)*90/count
   }
   data=avi.buildMjpgAvi(frames,{width:240,height:240,fps:8})
  }else{let img=await createImageBitmap(file);data=jpeg(img,70);img.close()}
  let received=push(data,movie?1:2);
  let frames=movie?await unpack(received):[await decode(received)];
  add(frames,Math.ceil((received.length+4)/8192)*8192,file.name);current=gallery.length-1;
  show('view');refresh();bar.value=100;status.textContent='Received locally • '+received.length+' B'
 }catch(e){status.textContent=e.message;bar.value=0}finally{busy=false;URL.revokeObjectURL(url)}
}
for(const id of ['photo','movie'])$(id).onchange=e=>{upload(e.target.files[0],id==='movie');e.target.value=''};
add([wallpaper(true)],0,'Sunset');add([wallpaper(false)],0,'Moonlight');refresh();
WebAssembly.instantiate(Uint8Array.from(atob(wasm),c=>c.charCodeAt(0))).then(({instance})=>{
 rx=instance.exports;profile=fit.parseDialInfo(exchange(fit.buildDialInfoRequest()));
 $('info').textContent=profile.mchModel+' · '+profile.width+' × '+profile.height+' · JPEG 4:4:4'
}).catch(e=>{$('status').textContent='Receiver error • '+e.message});
if(window.BadgeLink){
 $('radio').hidden=false;$('environment').textContent='Tony E-Badge • Android BLE simulator';
 $('ble').onclick=()=>{if(rx&&!busy)BadgeLink.toggle()};
 window.radioState=(label,on,resetRx=true)=>{
  $('bleState').textContent=label;$('ble').textContent=on?'Stop BLE':'Start BLE simulator';
  for(const id of ['pair','sync','photo','movie','find'])$(id).disabled=on;
  if(resetRx&&rx){rx.disconnect();$('bar').value=0}
  logLine('BLE STATE  '+label)
 };
 window.onPacket=async raw=>{
  const incoming=Uint8Array.from(atob(raw),c=>c.charCodeAt(0));
  try{
   let first=true;
   while(first||rx.remaining()>=3){
    const mem=new Uint8Array(rx.memory.buffer);
    const before=rx.remaining()+(first?incoming.length:0);
    let n;
    if(first){
     if(incoming.length>520)throw Error('Fragment too long');
     mem.set(incoming,rx.fragment());
     n=rx.ingest(incoming.length,free(),Number($('charge').checked));
     first=false;
    }else n=rx.ingest(0,free(),Number($('charge').checked));
    const after=rx.remaining();
    if(n<0){logLine('BLE ERR   '+incoming.length+'B  '+hexHead(incoming));throw Error('Invalid BLE frame')}
    if(!n){if(after===before)break;logLine('BLE RX    '+incoming.length+'B  '+hexHead(incoming)+'  → (no reply)');if(after<3)break;continue}
    const result=new Uint8Array(rx.memory.buffer).slice(rx.output(),rx.output()+n);
    BadgeLink.respond(btoa(String.fromCharCode(...result)));
    if(result[0]===220){
     logLine('BLE ACK   '+result[3].toString(16)+'/'+result[4]+'  →  '+n+'B');
     if(result[3]===18&&result[4]===1){
      const v=rx.clockValue();syncedClock=((v>>>12)&31)+':'+String((v>>>6)&63).padStart(2,'0');
      $('status').textContent='BLE clock synced • '+syncedClock;render()
     }else if(result[3]===18&&result[4]===11){if(rx.findActive())show('Find equipment');else show('view')}
    }else if(result[0]===205&&result[3]===32&&result[5]===1){
     const code=fit.parseDialStatusCode(result.slice(8));
     const bc=rx.badChunkCount();
     if(code===1000)window._seenBad=0;
     if(code>=1000&&bc>(window._seenBad||0)){window._seenBad=bc;logLine('BLE RETRY #'+(code-1000+1)+' retries='+bc)}
     if(code<1000||code===1000||(code-1000)%25===0)logLine('BLE DIAL  status='+code+'  ('+rx.receivedBytes()+'/'+rx.expectedBytes()+'B)');
     if(code>=1000){
      const exp=rx.expectedBytes(),got=rx.receivedBytes();
      $('bar').value=exp?Math.min(99,Math.round(got*100/exp)):0;
      $('status').textContent='Receiving via BLE • '+got+' / '+exp+' B'
     }else if(code===2&&rx.length()){
      const data=new Uint8Array(rx.memory.buffer).slice(rx.media(),rx.media()+rx.length());
      const fmt=rx.format();
      const frames=fmt===1?await unpack(data):[await decode(data)];
      if(!frames.length||frames.some(f=>f.width!==240||f.height!==240))throw Error('Invalid size');
      const size=Math.ceil((data.length+4)/8192)*8192;
      if(size>free())throw Error('Not enough space');
      add(frames,size,'SuperBand');current=gallery.length-1;show('view');refresh();
      $('bar').value=100;$('status').textContent='Received via BLE • '+data.length+' B'+(fmt===1?' (video)':' (image)')
     }else if(code>0&&code<10){$('bar').value=0;$('status').textContent='BLE transfer rejected • code '+code}
    }else logLine('BLE TX    '+result[3].toString(16)+'/'+result[5]+'  →  '+n+'B')
   }
  }catch(e){$('status').textContent='Unable to receive • '+e.message}
 }
}
