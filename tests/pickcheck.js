// node pick.js <readings.json> <stage>: pickups in an original video against the port's numbers
const fs=require('fs'),R=require('path').join(__dirname,'..')+'/',KSim=require(R+'sim.js');
const [,,file,st]=process.argv,rd=JSON.parse(fs.readFileSync(file)),play=JSON.parse(fs.readFileSync(R+'data/'+st+'/play.json')),nm=JSON.parse(fs.readFileSync(R+'data/'+st+'/names_en.json'));
const parse=s=>{const m=/^(?:(\d+)m)?(?:(\d+)cm)?(?:(\d+)mm)?$/.exec(s.replace(/\s/g,''));return m&&(m[1]||m[2]||m[3])?(+(m[1]||0))*1000+(+(m[2]||0))*10+(+(m[3]||0)):null;};
const norm=s=>s.toLowerCase().replace(/[^a-z0-9]/g,''),by={};for(const k in play.info){const l=norm(nm[k]||'');if(l)(by[l]=by[l]||[]).push(k);}
const lev=(a,b)=>{const d=[...Array(b.length+1).keys()];for(let i=1;i<=a.length;i++){let p=d[0];d[0]=i;for(let j=1;j<=b.length;j++){const t=d[j];d[j]=Math.min(d[j]+1,d[j-1]+1,p+(a[i-1]!==b[j-1]));p=t;}}return d[b.length];};
const find=n=>{const q=norm(n);if(by[q])return by[q];let bs=null,bd=99;for(const k in by){const d=lev(q,k);if(d<bd){bd=d;bs=k;}}return bd<=Math.max(1,Math.floor(q.length*0.2))?by[bs]:null;};
const S0=KSim.create(play,{set:'T',noTarget:true}),rat=d=>1e6*(S0.addRows&&S0.addRows.length?KSim.interpRows(S0.addRows,d,1):1);const F=Object.keys(rd).sort().map(k=>{const [a,b]=rd[k].split('|');return{k,mm:parse(a||''),n:(b||'').trim()};}),unk={},viol={},seen={},big=[];let prev=null,mx=0;
// a size counts only when the neighbours agree that it lies between them
const good=F.filter((f,i)=>f.mm!==null);const ok=good.filter((f,i)=>{const a=good[i-1],b=good[i+1];return (!b||f.mm<=b.mm*1.001)&&(!a||f.mm>=a.mm*0.95||f.mm>=0);});
const catchMm=q=>KSim.engineCatchMm?KSim.engineCatchMm(q):Math.floor(2000*Math.cbrt(3*q.boxvol*q.vol_ratio/0.1/(4*Math.PI)));
let pk=0;for(let i=1;i<ok.length;i++){const a=ok[i-1],b=ok[i];if(!b.n||b.n==='-'||b.n==='?')continue;const changed=b.n!==a.n,grew=b.mm>a.mm;if(!grew)continue;const ks=find(b.n);if(!ks){unk[b.n]=(unk[b.n]||0)+1;continue;}pk++;
 const need=Math.min(...ks.map(k=>catchMm(play.info[k])));(seen[b.n]=seen[b.n]||[]).push(a.mm);if(b.mm<need-1)(viol[b.n]=viol[b.n]||[]).push([b.k,a.mm,b.mm,need]);
 const V=d=>Math.PI/6*d*d*d,dv=V(b.mm/10)-V(a.mm/10),cf=(play.mis.vol_ratio_table?1:1);if(changed)big.push({n:b.n,k:b.k,a:a.mm,b:b.mm,dv,add:Math.max(...ks.map(k=>play.info[k].boxvol*play.info[k].add_ratio))*rat(a.mm/10)});}
console.log(st,'frames',F.length,'usable',ok.length,'pickups',pk,'kinds',Object.keys(seen).length);console.log('unknown names',JSON.stringify(unk));
console.log('rolled up below the size the port asks for:');for(const k in viol)console.log(' ',k,JSON.stringify(viol[k].slice(0,4)),viol[k].length);
const r=big.map(x=>x.dv/x.add).filter(x=>isFinite(x)&&x>0).sort((a,b)=>a-b);console.log('growth over one item, observed / port base volume: low',r[Math.floor(r.length*.05)],'q25',r[Math.floor(r.length*.25)],'median',r[r.length>>1],'q75',r[Math.floor(r.length*.75)]);

