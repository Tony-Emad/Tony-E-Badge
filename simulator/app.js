const $=id=>document.getElementById(id), face=$('display'), ctx=face.getContext('2d');
const gallery=[], cap=204800, lamps=['#ffffff','#ff5e7e','#38bdf8','#4ade80','#facc15','#a855f7'];
let rx, profile, current=0, page='view', bright=1, lampIdx=0, busy=false, startX=0, startY=0, timer, lastTouch=Date.now(), syncedClock='', poweredOff=false, bootTimer=null;
const names=['Games','Slideshow','Flashlight','Light','Delete','Settings','Update','Power off'];
const colors=['#ec4899','#fa9448','#16b6bc','#e9ad35','#ef5664','#7365ed','#38ae82','#64748b'];
const paths=[
'M-11 -2C-11 -7 -7 -9 -3 -7H3C7 -9 11 -7 11 -2L12 5C12 9 8 10 6 7L4 4H-4L-6 7C-8 10 -12 9 -12 5ZM-7 -1H-3M-5 -3V1M5 -2H5.1M7 0H7.1',
'M-8 -10H10V7H-8ZM-12 -6V11H6M-2 -5L4 -1L-2 3Z',
'M-10 -11H10V-6L5 0V11H-5V0L-10 -6ZM-9 -6H9M0 1V4',
'M0 -7A7 7 0 1 0 .01 -7M0 -13V-10M0 10V13M-13 0H-10M10 0H13M-9 -9L-7 -7M7 7L9 9M-9 9L-7 7M7 -7L9 -9',
'M-11 -7H11M-4 -8V-11H4V-8M-8 -7L-6 11H6L8 -7M-3 -3V6M3 -3V6',
'M0 -6A6 6 0 1 0 .01 -6M0 -11A11 11 0 1 0 .01 -11M0 -14V-10M0 10V14M-14 0H-10M10 0H14',
'M0 -11V5M-6 -1L0 5L6 -1M-10 9H10',
'M0 -11V-1M-7 -6A9 9 0 1 0 7 -6'];

// --- 8 Built-in Touch Games (2 pages x 4) ---
const gameList=[
 {id:'g_balloon',name:'Balloon Pop',col:'#38bdf8'},
 {id:'g_tower',name:'Tower Stack',col:'#f59e0b'},
 {id:'g_flappy',name:'Flappy Dot',col:'#22c55e'},
 {id:'g_stars',name:'Catch Stars',col:'#a855f7'},
 {id:'g_memory',name:'Color Ring',col:'#ec4899'},
 {id:'g_bricks',name:'Brick Breaker',col:'#f97316'},
 {id:'g_mole',name:'Whack-a-Mole',col:'#84cc16'},
 {id:'g_dodge',name:'Space Dodge',col:'#06b6d4'}
];
let G={}, gLoop=null, gPage=0;
function stopGame(){if(gLoop){cancelAnimationFrame(gLoop);gLoop=null}}
function startGame(id){
 stopGame();page=id;lastTouch=Date.now();
 if(id==='g_balloon'){
  G={score:0,time:60,last:performance.now(),spawn:0,balloons:[],pops:[],over:false};
 }else if(id==='g_tower'){
  G={score:0,ang:0,dir:1,speed:0.032,state:'swing',cx:120,cy:72,vy:0,stack:[{x:120,y:218,w:44}],camY:0,over:false};
 }else if(id==='g_flappy'){
  G={score:0,y:120,vy:0,pipes:[{x:250,gap:115},{x:375,gap:100}],over:false,started:false};
 }else if(id==='g_stars'){
  G={score:0,lives:3,px:120,tx:120,items:[],spawn:0,over:false};
 }else if(id==='g_memory'){
  G={score:0,seq:[],step:0,showIdx:-1,lit:-1,litUntil:0,showing:true,over:false,nextAt:performance.now()+400};
  G.seq.push(Math.floor(Math.random()*4));
 }else if(id==='g_bricks'){
  const bricks=[],bCols=['#ef4444','#f97316','#facc15','#22c55e'];
  for(let r=0;r<4;r++)for(let c=0;c<5;c++)bricks.push({x:48+c*29,y:44+r*15,w:25,h:11,col:bCols[r],alive:true});
  G={score:0,px:120,tx:120,bx:120,by:165,vx:2.1,vy:-2.3,bricks,over:false,won:false};
 }else if(id==='g_mole'){
  G={score:0,time:30,last:performance.now(),active:-1,until:0,nextAt:performance.now()+350,gold:false,over:false};
 }else if(id==='g_dodge'){
  G={score:0,px:120,py:155,tx:120,ty:155,rocks:[],spawn:0,t0:performance.now(),over:false};
 }
 const tick=()=>{if(!page.startsWith('g_'))return;updateGame();render();gLoop=requestAnimationFrame(tick)};
 gLoop=requestAnimationFrame(tick);
}
function updateGame(){
 const now=performance.now();
 if(page==='g_balloon'&&!G.over){
  const dt=Math.min(0.05,(now-G.last)/1000);G.last=now;
  G.time=Math.max(0,G.time-dt);if(G.time<=0){G.over=true;return}
  G.spawn-=dt;
  if(G.spawn<=0&&G.balloons.length<7){
   const cols=['#ff4d6d','#38bdf8','#facc15','#4ade80','#e879f9','#fb923c'];
   G.balloons.push({x:48+Math.random()*144,y:255,r:16+Math.random()*5,vy:48+Math.random()*38,col:cols[Math.floor(Math.random()*cols.length)],wob:Math.random()*6});
   G.spawn=0.45+Math.random()*0.35;
  }
  G.balloons.forEach(b=>{b.y-=b.vy*dt;b.x+=Math.sin(now/300+b.wob)*16*dt});
  G.balloons=G.balloons.filter(b=>b.y>-30);
  G.pops=G.pops.filter(p=>now-p.t<260);
 }else if(page==='g_tower'&&!G.over){
  if(G.state==='swing'){
   G.ang+=G.dir*G.speed;if(Math.abs(G.ang)>0.85)G.dir*=-1;
   G.cx=120+Math.sin(G.ang)*62;G.cy=52+Math.cos(G.ang)*26;
  }else if(G.state==='drop'){
   G.vy+=0.42;G.cy+=G.vy;
   const top=G.stack[G.stack.length-1];
   const targetY=top.y-26;
   if(G.cy>=targetY){
    const dx=Math.abs(G.cx-top.x);
    if(dx>top.w*0.72){G.over=true;return}
    G.stack.push({x:G.cx,y:targetY,w:top.w});
    G.score++;G.speed=Math.min(0.068,0.032+G.score*0.0025);
    if(G.stack.length>4)G.camY+=26;
    G.state='swing';G.vy=0;
   }
  }
 }else if(page==='g_flappy'&&!G.over&&G.started){
  G.vy+=0.26;G.y+=G.vy;
  if(G.y<18||G.y>222){G.over=true;return}
  G.pipes.forEach(p=>{
   p.x-=1.9;
   if(!p.pass&&p.x<76){p.pass=true;G.score++}
   if(Math.abs(p.x-82)<20&&(G.y<p.gap-30||G.y>p.gap+30))G.over=true;
  });
  if(G.pipes[0].x<-24){G.pipes.shift();G.pipes.push({x:G.pipes[G.pipes.length-1].x+125,gap:78+Math.random()*84,pass:false})}
 }else if(page==='g_stars'&&!G.over){
  G.px+=(G.tx-G.px)*0.22;
  G.spawn--;
  if(G.spawn<=0){
   G.items.push({x:48+Math.random()*144,y:16,vy:1.9+Math.min(2.2,G.score*0.08),bomb:Math.random()<0.25});
   G.spawn=Math.max(18,36-G.score);
  }
  G.items=G.items.filter(it=>{
   it.y+=it.vy;
   if(Math.abs(it.y-184)<16&&Math.abs(it.x-G.px)<24){
    if(it.bomb){if(--G.lives<=0)G.over=true}else G.score++;
    return false;
   }
   return it.y<245;
  });
 }else if(page==='g_memory'&&!G.over&&G.showing){
  if(now>=G.nextAt){
   G.showIdx++;
   if(G.showIdx>=G.seq.length){G.showing=false;G.lit=-1;G.step=0}
   else{G.lit=G.seq[G.showIdx];G.litUntil=now+420;G.nextAt=now+620}
  }else if(now>G.litUntil)G.lit=-1;
 }else if(page==='g_bricks'&&!G.over){
  G.px+=(G.tx-G.px)*0.24;
  G.bx+=G.vx;G.by+=G.vy;
  if(G.bx<24||G.bx>216)G.vx*=-1;
  if(G.by<24)G.vy=Math.abs(G.vy);
  if(G.by>180&&G.by<196&&Math.abs(G.bx-G.px)<28&&G.vy>0){G.vy=-Math.abs(G.vy);G.vx=(G.bx-G.px)*0.11}
  if(G.by>232){G.over=true;return}
  let left=0;
  G.bricks.forEach(b=>{
   if(!b.alive)return;
   if(G.bx>b.x-5&&G.bx<b.x+b.w+5&&G.by>b.y-5&&G.by<b.y+b.h+5){b.alive=false;G.vy*=-1;G.score+=10}
   else left++;
  });
  if(!left){G.won=true;G.over=true}
 }else if(page==='g_mole'&&!G.over){
  const dt=Math.min(0.05,(now-G.last)/1000);G.last=now;
  G.time=Math.max(0,G.time-dt);if(G.time<=0){G.over=true;return}
  if(G.active>=0&&now>G.until)G.active=-1;
  if(G.active<0&&now>=G.nextAt){
   G.active=Math.floor(Math.random()*6);G.gold=Math.random()<0.2;
   G.until=now+Math.max(520,980-G.score*15);G.nextAt=G.until+220;
  }
 }else if(page==='g_dodge'&&!G.over){
  G.px+=(G.tx-G.px)*0.22;G.py+=(G.ty-G.py)*0.22;
  G.score=Math.floor((now-G.t0)/250);
  G.spawn--;
  if(G.spawn<=0){
   const a=Math.random()*Math.PI*2,sp=1.8+Math.min(2.4,G.score*0.025);
   const sx=120+Math.cos(a)*126,sy=120+Math.sin(a)*126;
   const ta=Math.atan2(G.py-sy,G.px-sx)+(Math.random()-0.5)*0.45;
   G.rocks.push({x:sx,y:sy,vx:Math.cos(ta)*sp,vy:Math.sin(ta)*sp,r:6+Math.random()*5});
   G.spawn=Math.max(14,32-Math.floor(G.score/4));
  }
  G.rocks=G.rocks.filter(r=>{
   r.x+=r.vx;r.y+=r.vy;
   if(Math.hypot(r.x-G.px,r.y-G.py)<r.r+8)G.over=true;
   return Math.hypot(r.x-120,r.y-120)<140;
  });
 }
}
function molePos(i){const a=i*Math.PI/3-Math.PI/2;return [120+58*Math.cos(a),126+58*Math.sin(a)]}
function tapGame(x,y){
 const px=x+120,py=y+120;
 if(G.over){startGame(page);return}
 if(page==='g_balloon'){
  for(let i=G.balloons.length-1;i>=0;i--){
   const b=G.balloons[i];
   if(Math.hypot(px-b.x,py-b.y)<=b.r+10){
    G.balloons.splice(i,1);G.score++;G.pops.push({x:b.x,y:b.y,col:b.col,t:performance.now()});return;
   }
  }
 }else if(page==='g_tower'){
  if(G.state==='swing'){G.state='drop';G.vy=1.5}
 }else if(page==='g_flappy'){
  G.started=true;G.vy=-4.3;
 }else if(page==='g_stars'){
  G.tx=Math.max(46,Math.min(194,px));
 }else if(page==='g_memory'&&!G.showing){
  const q=(x>=0?1:0)+(y>=0?2:0);
  G.lit=q;G.litUntil=performance.now()+220;
  if(q===G.seq[G.step]){
   G.step++;
   if(G.step>=G.seq.length){G.score++;G.seq.push(Math.floor(Math.random()*4));G.showing=true;G.showIdx=-1;G.nextAt=performance.now()+550}
  }else G.over=true;
 }else if(page==='g_bricks'){
  G.tx=Math.max(48,Math.min(192,px));
 }else if(page==='g_mole'&&G.active>=0){
  const [mx,my]=molePos(G.active);
  if(Math.hypot(px-mx,py-my)<=26){G.score+=G.gold?3:1;G.active=-1;G.nextAt=performance.now()+180}
 }else if(page==='g_dodge'){
  const d=Math.hypot(x,y),k=d>88?88/d:1;
  G.tx=120+x*k;G.ty=120+y*k;
 }
}
function pill(x,y,w,h,bg,txt,col='#fff',sz=12){
 ctx.save();
 ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(x,y,w,h,h/2);ctx.fill();
 ctx.strokeStyle='rgba(255,255,255,0.18)';ctx.lineWidth=1;ctx.stroke();
 ctx.fillStyle=col;ctx.font='700 '+sz+'px Arial';ctx.textAlign='center';ctx.textBaseline='middle';
 ctx.fillText(txt,x+w/2,y+h/2+0.5);
 ctx.restore();
}
function drawGame(){
 if(page==='g_balloon'){
  const g=ctx.createRadialGradient(120,120,10,120,120,125);g.addColorStop(0,'#0f3494');g.addColorStop(1,'#071447');
  ctx.fillStyle=g;ctx.fillRect(0,0,240,240);
  G.balloons.forEach(b=>{
   const bg=ctx.createRadialGradient(b.x-5,b.y-6,2,b.x,b.y,b.r);bg.addColorStop(0,'#ffffff');bg.addColorStop(0.55,b.col);bg.addColorStop(1,'#00000044');
   ctx.fillStyle=bg;ctx.beginPath();ctx.ellipse(b.x,b.y,b.r*0.86,b.r,0,0,Math.PI*2);ctx.fill();
   ctx.strokeStyle='#ffffff77';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(b.x,b.y+b.r);ctx.lineTo(b.x,b.y+b.r+10);ctx.stroke();
  });
  G.pops.forEach(p=>{ctx.strokeStyle=p.col;ctx.lineWidth=2;ctx.beginPath();ctx.arc(p.x,p.y,14,0,Math.PI*2);ctx.stroke()});
  pill(62,18,52,20,'#2563eb','★ '+G.score);pill(124,18,52,20,'#1d4ed8',Math.ceil(G.time)+'s');
 }else if(page==='g_tower'){
  for(let y=0;y<240;y+=20)for(let x=0;x<240;x+=20){ctx.fillStyle=((x/20+y/20)%2)?'#1d3b9e':'#173085';ctx.fillRect(x,y,20,20)}
  ctx.fillStyle='#3b82f6';ctx.fillRect(0,0,240,34);
  pill(90,10,60,20,'#ea580c','★ '+G.score);
  ctx.save();ctx.translate(0,G.camY);
  const drawCrate=(cx,cy,w)=>{
   ctx.fillStyle='#d97706';ctx.fillRect(cx-w/2,cy-13,w,26);
   ctx.strokeStyle='#fde68a';ctx.lineWidth=2;ctx.strokeRect(cx-w/2+3,cy-10,w-6,20);
   ctx.beginPath();ctx.moveTo(cx-w/2+3,cy-10);ctx.lineTo(cx+w/2-3,cy+10);ctx.stroke();
  };
  G.stack.forEach(s=>drawCrate(s.x,s.y,s.w));
  ctx.restore();
  if(G.state==='swing'){ctx.strokeStyle='#93c5fd';ctx.lineWidth=2;ctx.beginPath();ctx.moveTo(120,34);ctx.lineTo(G.cx,G.cy-13);ctx.stroke()}
  ctx.fillStyle='#d97706';ctx.fillRect(G.cx-22,G.cy-13,44,26);ctx.strokeStyle='#fde68a';ctx.lineWidth=2;ctx.strokeRect(G.cx-19,G.cy-10,38,20);
 }else if(page==='g_flappy'){
  ctx.fillStyle='#0c1b33';ctx.fillRect(0,0,240,240);
  ctx.fillStyle='#22c55e';
  G.pipes.forEach(p=>{ctx.fillRect(p.x-14,0,28,p.gap-30);ctx.fillRect(p.x-14,p.gap+30,28,240-p.gap-30)});
  circle(ctx,82,G.y,10,'#facc15');circle(ctx,86,G.y-3,2.5,'#111');
  pill(92,16,56,20,'#0f172acc','★ '+G.score);
  if(!G.started)label('Tap to fly',165,14,'#bae6fd');
 }else if(page==='g_stars'){
  ctx.fillStyle='#130f2e';ctx.fillRect(0,0,240,240);
  G.items.forEach(it=>circle(ctx,it.x,it.y,it.bomb?9:8,it.bomb?'#ef4444':'#facc15'));
  ctx.fillStyle='#38bdf8';ctx.beginPath();ctx.roundRect(G.px-22,182,44,12,6);ctx.fill();
  pill(58,18,54,20,'#4c1d95','★ '+G.score);pill(126,18,54,20,'#7f1d1d','♥ '+G.lives);
 }else if(page==='g_memory'){
  ctx.fillStyle='#0b1120';ctx.fillRect(0,0,240,240);
  const qCols=['#ef4444','#3b82f6','#22c55e','#eab308'];
  const lit=performance.now()<=G.litUntil?G.lit:-1;
  [[0,0,118,118],[122,0,118,118],[0,122,118,118],[122,122,118,118]].forEach((r,i)=>{
   ctx.fillStyle=qCols[i];ctx.globalAlpha=lit===i?1:0.35;ctx.fillRect(...r);
  });
  ctx.globalAlpha=1;circle(ctx,120,120,38,'#0b1120');
  label(G.showing?'WATCH':'TAP',116,13,'#94a3b8');label(String(G.score),138,18,'#fff');
 }else if(page==='g_bricks'){
  ctx.fillStyle='#090d1f';ctx.fillRect(0,0,240,240);
  G.bricks.forEach(b=>{if(b.alive){ctx.fillStyle=b.col;ctx.beginPath();ctx.roundRect(b.x,b.y,b.w,b.h,3);ctx.fill()}});
  ctx.fillStyle='#38bdf8';ctx.beginPath();ctx.roundRect(G.px-24,186,48,10,5);ctx.fill();
  circle(ctx,G.bx,G.by,5,'#fff');
  pill(92,14,56,18,'#1e293b','★ '+G.score);
 }else if(page==='g_mole'){
  ctx.fillStyle='#102418';ctx.fillRect(0,0,240,240);
  for(let i=0;i<6;i++){
   const [mx,my]=molePos(i);
   circle(ctx,mx,my,20,'#06120b');
   if(G.active===i){
    circle(ctx,mx,my,16,G.gold?'#facc15':'#c27849');
    circle(ctx,mx-5,my-4,2.5,'#111');circle(ctx,mx+5,my-4,2.5,'#111');
   }
  }
  pill(60,18,54,20,'#166534','★ '+G.score);pill(126,18,54,20,'#14532d',Math.ceil(G.time)+'s');
 }else if(page==='g_dodge'){
  ctx.fillStyle='#060918';ctx.fillRect(0,0,240,240);
  G.rocks.forEach(r=>circle(ctx,r.x,r.y,r.r,'#f97316'));
  circle(ctx,G.px,G.py,8,'#38bdf8');circle(ctx,G.px,G.py,3.5,'#fff');
  pill(90,16,60,20,'#0f172acc','★ '+G.score);
 }
 if(G.over){
  ctx.fillStyle='#000000aa';ctx.fillRect(0,0,240,240);
  label(G.won?'You Win!':'Game Over',102,20,G.won?'#86efac':'#fca5a5');label('Score: '+G.score,134,17,'#fff');label('Tap to replay',166,13,'#7dd3fc');
 }
}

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
 return a
}
function label(t,y,size=15,color='white'){ctx.fillStyle=color;ctx.font='600 '+size+'px Arial';ctx.textAlign='center';ctx.fillText(t,120,y,205)}
function drawBackdrop(){
 const item=gallery[current];
 if(!item||!item.frames.length)return;
 ctx.save();
 ctx.filter='blur(12px) saturate(1.35) brightness(0.58)';
 ctx.drawImage(item.frames[0],-14,-14,268,268);
 ctx.restore();
 const vg=ctx.createRadialGradient(120,120,28,120,120,124);
 vg.addColorStop(0,'rgba(8,11,22,0.28)');
 vg.addColorStop(1,'rgba(6,8,18,0.68)');
 ctx.fillStyle=vg;ctx.fillRect(0,0,240,240);
}
function render(){
 ctx.fillStyle='#080b13';ctx.fillRect(0,0,240,240);
 face.style.filter='brightness('+(page==='Flashlight'?1:bright)+')';
 let hint='Tap screen to return to menu';
 if(page.startsWith('g_')){drawGame();hint='Playing • press Back or Menu to exit';$('hint').textContent=hint;return}
 if(page==='Games'){
  drawBackdrop();
  label('Games  '+(gPage+1)+'/2',36,16,'#f472b6');
  const slice=gameList.slice(gPage*4,gPage*4+4);
  slice.forEach((gm,i)=>{
   const y=50+i*34;
   ctx.fillStyle='rgba(15,23,42,0.72)';ctx.strokeStyle='rgba(255,255,255,0.14)';ctx.lineWidth=1;
   ctx.beginPath();ctx.roundRect(38,y,164,28,14);ctx.fill();ctx.stroke();
   circle(ctx,54,y+14,6,gm.col);
   ctx.fillStyle='#fff';ctx.font='600 13px Arial';ctx.textAlign='left';ctx.fillText(gm.name,68,y+18);
  });
  pill(72,190,96,24,'rgba(30,41,59,0.85)',gPage===0?'More games ›':'‹ Back games','#e2e8f0');
  hint='Tap any game to play • tap bottom button for more games';
 }else if(page==='view'||page==='Slideshow'){
  let item=gallery[current];
  ctx.drawImage(item.frames[Math.floor(Date.now()/125)%item.frames.length],0,0,240,240);
  hint=page==='view'?'Swipe down for status shade • swipe L/R for gallery • tap for menu':'Slideshow • tap to stop'
 }else if(page==='shade'){
  drawBackdrop();
  ctx.fillStyle='rgba(255,255,255,0.28)';ctx.beginPath();ctx.roundRect(102,14,36,4,2);ctx.fill();
  const clk=syncedClock||new Date().toLocaleTimeString('en-US',{hour:'numeric',minute:'2-digit',hour12:true});
  label(clk,52,24,'#ffffff');
  const chg=$('charge').checked;
  const batTxt=chg?'⚡ 100% Charging':'🔋 96%';
  const bleTxt=$('bleState')&&$('bleState').textContent!=='Off'?$('bleState').textContent:'SuperBand Ready';
  ctx.fillStyle='rgba(15,23,42,0.72)';ctx.strokeStyle='rgba(255,255,255,0.14)';ctx.lineWidth=1;
  ctx.beginPath();ctx.roundRect(26,66,188,68,14);ctx.fill();ctx.stroke();
  label(batTxt+'  ·  '+Math.floor(free()/1024)+' KiB free',90,12,'#7dd3fc');
  label('BLE: '+bleTxt,110,12,'#e2e8f0');
  label('Media: '+gallery.length+' item'+(gallery.length===1?'':'s')+'  ·  BG02',126,11,'#94a3b8');
  pill(38,146,78,30,'#7365ed','Settings','#fff',12);
  pill(124,146,78,30,'#38ae82','Update','#fff',12);
  pill(76,186,88,26,'rgba(30,41,59,0.88)','▲ Close','#e2e8f0',12);
  hint='Status shade • swipe up or tap Close to return'
 }else if(page==='menu'){
  drawBackdrop();
  ctx.save();
  ctx.fillStyle='rgba(10,14,28,0.42)';ctx.strokeStyle='rgba(255,255,255,0.16)';ctx.lineWidth=1;
  ctx.beginPath();ctx.arc(120,120,46,0,Math.PI*2);ctx.fill();ctx.stroke();
  ctx.restore();
  names.forEach((n,i)=>{
   let a=i*Math.PI/4,x=120+82*Math.sin(a),y=120-82*Math.cos(a);
   ctx.save();ctx.shadowColor='rgba(0,0,0,0.45)';ctx.shadowBlur=10;ctx.shadowOffsetY=3;
   circle(ctx,x,y,21,colors[i]);
   ctx.restore();
   ctx.strokeStyle='rgba(255,255,255,0.28)';ctx.lineWidth=1;ctx.beginPath();ctx.arc(x,y,21,0,Math.PI*2);ctx.stroke();
   ctx.save();ctx.translate(x,y);ctx.strokeStyle='white';ctx.lineWidth=2;ctx.lineJoin='round';ctx.stroke(new Path2D(paths[i]));ctx.restore()
  });
  label('Tony',112,15,'#ffffff');label('E-Badge',129,12,'#cbd5e1');
  label(syncedClock||new Date().toLocaleTimeString('en-US',{hour:'numeric',minute:'2-digit',hour12:true}),148,11,'#7dd3fc');
  hint='Choose an icon (top = Games) or tap center for gallery'
 }else if(page==='off'){ctx.fillStyle='#000';ctx.fillRect(0,0,240,240);hint=poweredOff?'Powered off • hold Power (1.5s) to turn on':'Screen asleep • tap or press Power to wake'}
 else if(page==='boot'){
  ctx.fillStyle='#050814';ctx.fillRect(0,0,240,240);
  const g=ctx.createRadialGradient(120,115,6,120,115,74);g.addColorStop(0,'rgba(79,70,229,0.55)');g.addColorStop(1,'rgba(5,8,20,0)');
  ctx.fillStyle=g;ctx.fillRect(0,0,240,240);
  label('Tony',112,24,'#ffffff');label('E-Badge',140,18,'#7dd3fc');label('Starting…',176,12,'#94a3b8');
  hint='Booting Tony E-Badge…'
 }
 else if(page==='Flashlight'){ctx.fillStyle='#ffffff';ctx.fillRect(0,0,240,240);hint='Flashlight • tap to go back'}
 else if(page==='Light'){ctx.fillStyle=lamps[lampIdx];ctx.fillRect(0,0,240,240);hint='Tap right to change color, left to go back'}
 else if(page==='Settings'){drawBackdrop();label('Tony E-Badge',52,18,'#a9cfff');label('Brightness  '+Math.round(bright*100)+'%',96);label('BG02 · V35922',132,14);label('LJ733_MB_V1.5',156,13,'#cbd5e1');label('‹ Back',198);hint='Tap brightness to cycle levels'}
 else if(page==='Delete'){drawBackdrop();label('Delete media?',94);label('Cancel     Delete',148,16,'#ff9898');hint='Removes current item from gallery'}
 else if(page==='Update'){drawBackdrop();label('BG02 UPDATE',92,18,'#38bdf8');label('RCSP BLE Ready',126,14,'#e2e8f0');label('AE00 · chipkey 0xB165',152,12,'#cbd5e1');label('‹ Back',196);hint='Wireless BLE OTA mode'}
 else if(page==='Power off'){
  drawBackdrop();
  label('Power',52,18,'#e2e8f0');
  pill(48,78,144,36,'#f59e0b','↻  Restart','#fff',14);
  pill(48,126,144,36,'#ef4444','⏻  Power Off','#fff',14);
  label('‹ Cancel',196,14,'#cbd5e1');
  hint='Choose Restart or Power Off (hold Power 5s for force off)'
 }
 else if(page==='Find equipment'){drawBackdrop();label('Find equipment',100,18,'#38bdf8');label('Tony E-Badge',136,15,'#ffffff');label('BG02',162,13,'#cbd5e1')}
 $('hint').textContent=hint
}
function show(p){stopGame();lastTouch=Date.now();clearInterval(timer);page=p==='Gallery'?'view':p;if(page==='Slideshow')timer=setInterval(()=>step(1),2400);render()}
function step(d){current=(current+d+gallery.length)%gallery.length;refresh()}
function refresh(){
 if(rx)rx.setSize(gallery[current].bytes||24576);
 $('list').replaceChildren();
 gallery.forEach((item,i)=>{let b=document.createElement('button');b.title=item.name;b.setAttribute('aria-label',item.name);b.style.backgroundImage='url('+item.thumb+')';b.className=i===current?'active':'';b.onclick=()=>{current=i;show('view');refresh()};$('list').append(b)});
 $('space').textContent=Math.floor(free()/1024)+' KiB available';render()
}
function free(){return cap-gallery.reduce((n,x)=>n+x.bytes,0)}
function add(frames,bytes,name){let a=document.createElement('canvas');a.width=a.height=64;a.getContext('2d').drawImage(frames[0],0,0,64,64);gallery.push({name,bytes,frames,thumb:a.toDataURL()})}
face.onpointerdown=e=>{
 startX=e.clientX;startY=e.clientY;face.setPointerCapture(e.pointerId);
 if(page.startsWith('g_')){
  const r=face.getBoundingClientRect(),x=240*(e.clientX-r.left)/r.width-120,y=240*(e.clientY-r.top)/r.height-120;
  tapGame(x,y);
 }
};
function bootUp(){
 clearTimeout(bootTimer);poweredOff=false;show('boot');
 bootTimer=setTimeout(()=>show('view'),1100);
}
function powerShutdown(){
 clearTimeout(bootTimer);poweredOff=true;show('off');
}
face.onpointerup=e=>{
 if(page.startsWith('g_')||page==='boot')return;
 if(poweredOff)return;
 const r=face.getBoundingClientRect(),x=240*(e.clientX-r.left)/r.width-120,y=240*(e.clientY-r.top)/r.height-120;
 const dx=e.clientX-startX,dy=e.clientY-startY;
 if(page==='view'&&dy>28&&Math.abs(dy)>Math.abs(dx))return show('shade');
 if(page==='view'&&Math.abs(dx)>28)return step(dx<0?1:-1);
 if(page==='shade'){
  if(dy<-24)return show('view');
  const py=y+120,px=x+120;
  if(py>=144&&py<=178){if(px<120)return show('Settings');return show('Update')}
  return show('view');
 }
 if(page==='off'||page==='Slideshow')return show('view');
 if(page==='menu')return show(Math.hypot(x,y)<49?'view':names[(Math.round(Math.atan2(x,-y)*4/Math.PI)+8)%8]);
 if(page==='Games'){
  const py=y+120;
  if(py>=186){gPage=gPage?0:1;return render()}
  const idx=Math.floor((py-50)/34);
  if(idx>=0&&idx<4&&gameList[gPage*4+idx])return startGame(gameList[gPage*4+idx].id);
  return show('menu');
 }
 if(page==='Light'){if(x>0){lampIdx=(lampIdx+1)%lamps.length;return render()}return show('menu')}
 if(page==='Settings'&&y<0&&y>-52){bright=bright<=.26?1:bright-.25;return render()}
 if(page==='Delete'&&x>0&&y>0&&y<53){if(gallery.length>1){gallery.splice(current,1);step(0)}return show('view')}
 if(page==='Power off'){
  const py=y+120;
  if(py>=78&&py<=116)return bootUp();
  if(py>=124&&py<=162)return powerShutdown();
  return show('menu');
 }
 show('menu')
};
let pwrDown=0, pwrMenuT=null, pwrForceT=null, pwrHandled=false;
const pwrBtn=$('power');
function clearPwr(){clearTimeout(pwrMenuT);clearTimeout(pwrForceT);pwrMenuT=pwrForceT=null}
pwrBtn.onpointerdown=e=>{
 pwrBtn.setPointerCapture(e.pointerId);
 pwrDown=Date.now();pwrHandled=false;clearPwr();
 if(poweredOff){
  pwrMenuT=setTimeout(()=>{pwrHandled=true;bootUp()},1400);
 }else{
  pwrMenuT=setTimeout(()=>{pwrHandled=true;show('Power off')},1300);
  pwrForceT=setTimeout(()=>{pwrHandled=true;powerShutdown()},4800);
 }
};
pwrBtn.onpointerup=()=>{
 clearPwr();
 if(pwrHandled||poweredOff)return;
 show(page==='off'?'view':'off');
};
pwrBtn.onpointercancel=clearPwr;
$('back').onclick=()=>{if(!poweredOff)show(page.startsWith('g_')?'Games':page==='menu'||page==='off'?'view':'menu')};
$('home').onclick=()=>{if(!poweredOff)show('menu')};
$('find').onclick=()=>{if(rx){exchange(legacy.buildFindDevice(true));show('Find equipment')}};
$('idle').onchange=()=>lastTouch=Date.now();
document.addEventListener('pointerdown',()=>lastTouch=Date.now());
setInterval(()=>{const w=Number($('idle').value)*1000;if(page!=='off'&&!page.startsWith('g_')&&w&&Date.now()-lastTouch>=w&&!busy)show('off')},1000);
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
