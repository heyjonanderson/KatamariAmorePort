const fs=require('fs'),K=require(__dirname+'/../ipa.js'),M=require(__dirname+'/../imp_intro.js');
const ipa=process.argv[2]; const app=K.appFromZip(new Uint8Array(fs.readFileSync(ipa)));
M.build(app).then(o=>{const a=JSON.parse(o['data/intro.json']),b=JSON.parse(fs.readFileSync(__dirname+'/../data/intro.json'));
 const eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y); console.log('equal',eq(a,b)); if(!eq(a,b)) for(const p in b) for(const k in b[p]) if(!eq(a[p][k],b[p][k])) {console.log(p,k); if(Array.isArray(b[p][k])) for(let i=0;i<b[p][k].length;i++) if(!eq(a[p][k][i],b[p][k][i])){console.log(i,JSON.stringify(a[p][k][i]),JSON.stringify(b[p][k][i]));break}}
}).catch(e=>console.log('ERR',e.message));
