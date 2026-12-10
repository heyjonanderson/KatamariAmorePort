// Galaga ship facing (R2-11, A177): the model's front (+z) with rot = eulerView(0, -a) has to point along the ship's world motion (world z = -z of the path)
const fs=require('fs'),K=require('../galaga.js'),KS=require('../sim.js'),D=JSON.parse(fs.readFileSync(__dirname+'/../data/S021/galaga.json','utf8'));
const pos={},prev={},rows=[];
const ctx={show:()=>{},place:(i,x,z,a)=>{pos[i]=[x,z,a];},att:()=>false,beamPlace:()=>{},beamOff:()=>{},tractor:()=>{},cap:()=>{},attCount:()=>0,attached:()=>[],takeOff:()=>{},release:()=>{},rescue:()=>{},noise:()=>{}};
const G=K.create(D,new Proxy(ctx,{get:(t,k)=>t[k]||(()=>false)}),5); const ball={x:0,z:K.PLAYER_Z,diam:10};
const wrap=a=>{while(a>Math.PI)a-=2*Math.PI;while(a<-Math.PI)a+=2*Math.PI;return a};
for(let f=0;f<30*120&&G.stage<2;f++){K.step(G,ball);G.events.length=0;
 for(const i in pos){const p=pos[i],q=prev[i]; if(q&&(p[0]!==q[0]||p[1]!==q[1])){const dx=p[0]-q[0],dz=-(p[1]-q[1]); if(Math.hypot(dx,dz)>0.3){const R=KS.eulerView(0,-p[2]*180/Math.PI,0);rows.push({phi:Math.atan2(dx,dz),a:p[2],fw:[R[2],R[8]],mv:[dx/Math.hypot(dx,dz),dz/Math.hypot(dx,dz)]});}} prev[i]=p.slice();}}
let ok=0;for(const r of rows)if(r.fw[0]*r.mv[0]+r.fw[1]*r.mv[1]>0.9)ok++;
console.log('moving samples',rows.length,'facing within 25 degrees of the motion',ok,'('+(100*ok/rows.length).toFixed(0)+'%)');
process.exit(ok/rows.length>0.8?0:1);
