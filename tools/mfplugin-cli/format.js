'use strict';
const crypto=require('node:crypto'),platform=require('./platform');
const MAX=64*1024*1024, FILE=32*1024*1024;
const need=(x,m)=>{if(!x)throw Error(m)};
const sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const json=b=>JSON.parse(b.toString('utf8'));
function path(s){
 need(typeof s==='string'&&/^[A-Za-z0-9_.\/-]{1,200}$/.test(s),'Invalid path');
 for(const c of s.split('/'))need(c&&c!=='.'&&c!=='..'&&!c.endsWith('.')&&!/^(con|prn|aux|nul|com[0-9]|lpt[0-9])(?:\.|$)/i.test(c),'Unsafe Windows path');
 need(/^(manifest\.json|signature\.mf|LICENSE|README\.md)$/.test(s)||/^(binaries|dependencies|resources|ui|schemas|migrations|presets|locales)\//.test(s),'Unknown package path');
 need(!/\.exe$/i.test(s)||s==='binaries/plugin.exe','Unexpected EXE');
 need(!/\.dll$/i.test(s)||s==='binaries/plugin.dll'||/^(binaries\/modules|dependencies)\//.test(s),'Unexpected DLL');
 need(!/\.(bat|cmd|ps1|msi|com|scr|lnk|vbs|js|hta|sys|reg)$/i.test(s),'Unsupported executable resource');
}
function pe(b,dll){
 need(b.length>=64&&b.subarray(0,2).toString()==='MZ','Expected PE');const p=b.readUInt32LE(60);
 need(p<=b.length-26&&b.readUInt32LE(p)===0x4550&&b.readUInt16LE(p+4)===0x8664&&b.readUInt16LE(p+20)>=112&&b.readUInt16LE(p+24)===0x20b,'Expected Windows x64 PE32+');
 const c=b.readUInt16LE(p+22);need((c&2)&&!!(c&0x2000)===dll,'Wrong PE binary kind');
}
const table=Array.from({length:256},(_,i)=>{for(let n=0;n<8;n++)i=(i>>>1)^((i&1)?0xedb88320:0);return i>>>0});
function crc(b){let c=0xffffffff;for(const x of b)c=(c>>>8)^table[(c^x)&255];return (c^0xffffffff)>>>0}
function filesCheck(files,signature=true){
 need(files.size>0&&files.size<=512,'File count limit');const names=new Set(),dirs=new Set();
 for(const [s,b] of files){path(s);const l=s.toLowerCase();need(!names.has(l)&&!dirs.has(l),'Duplicate path');names.add(l);const parts=l.split('/');parts.pop();while(parts.length){const d=parts.join('/');need(!names.has(d),'File/directory conflict');dirs.add(d);parts.pop()}
 need(Buffer.isBuffer(b)&&b.length<=FILE,'File size limit');if(/\.(exe|dll)$/i.test(s))pe(b,/\.dll$/i.test(s));}
 for(const s of ['manifest.json','LICENSE','README.md',...(signature?['signature.mf']:[])])need(files.has(s),'Missing '+s);
 need(Number(files.has('binaries/plugin.exe'))+Number(files.has('binaries/plugin.dll'))===1,'Exactly one entry binary required');need(files.get('manifest.json').length<=65536&&(!signature||files.get('signature.mf').length<=262144),'Manifest/signature limit');const m=manifest(json(files.get('manifest.json')));need(files.has(m.runtime.entry),'Manifest runtime entry is missing');
 const layout=files.get('ui/layouts/workspace.json');if(layout){need(layout.length<=32768,'Workspace layout size limit');require('./workspace').validate(json(layout),m);}
}
function zip(files){filesCheck(files);let offset=0;const local=[],central=[];
 for(const [s,b] of [...files].sort(([a],[c])=>a<c?-1:a>c?1:0)){const name=Buffer.from(s),c=crc(b),l=Buffer.alloc(30),h=Buffer.alloc(46);l.writeUInt32LE(0x04034b50);l.writeUInt16LE(20,4);l.writeUInt32LE(c,14);l.writeUInt32LE(b.length,18);l.writeUInt32LE(b.length,22);l.writeUInt16LE(name.length,26);
 h.writeUInt32LE(0x02014b50);h.writeUInt16LE(20,4);h.writeUInt16LE(20,6);h.writeUInt32LE(c,16);h.writeUInt32LE(b.length,20);h.writeUInt32LE(b.length,24);h.writeUInt16LE(name.length,28);h.writeUInt32LE(offset,42);local.push(l,name,b);central.push(h,name);offset+=l.length+name.length+b.length;need(offset<=MAX,'Archive size limit')}
 const c=Buffer.concat(central),e=Buffer.alloc(22);e.writeUInt32LE(0x06054b50);e.writeUInt16LE(files.size,8);e.writeUInt16LE(files.size,10);e.writeUInt32LE(c.length,12);e.writeUInt32LE(offset,16);need(offset+c.length+22<=MAX,'Archive size limit');return Buffer.concat([...local,c,e]);
}
function unzip(b){need(b.length>=22&&b.length<=MAX,'Archive size limit');const e=b.length-22,n=b.readUInt16LE(e+10),cd=b.readUInt32LE(e+16);
 need(b.readUInt32LE(e)===0x06054b50&&b.readUInt32LE(e+4)===0&&b.readUInt16LE(e+20)===0&&n>0&&n<=512&&b.readUInt16LE(e+8)===n&&cd<=e&&b.readUInt32LE(e+12)===e-cd,'Invalid ZIP end');
 let p=cd,l=0;const files=new Map();
 for(let i=0;i<n;i++){need(e-p>=46&&b.readUInt32LE(p)===0x02014b50,'Invalid ZIP directory');const size=b.readUInt32LE(p+24),nl=b.readUInt16LE(p+28),c=b.readUInt32LE(p+16);
 need(b.readUInt32LE(p+8)===0&&b.readUInt32LE(p+20)===size&&size<=FILE&&nl>0&&nl<=200&&e-p-46>=nl&&b.readUInt16LE(p+30)===0&&b.readUInt16LE(p+32)===0&&b.readUInt16LE(p+34)===0&&b.readUInt32LE(p+38)===0&&b.readUInt32LE(p+42)===l,'Unsupported ZIP feature');
 const name=b.subarray(p+46,p+46+nl),s=name.toString('latin1');path(s);need(!files.has(s),'Duplicate ZIP path');
 need(cd-l>=30&&b.readUInt32LE(l)===0x04034b50&&b.readUInt32LE(l+6)===0&&b.readUInt32LE(l+14)===c&&b.readUInt32LE(l+18)===size&&b.readUInt32LE(l+22)===size&&b.readUInt16LE(l+26)===nl&&b.readUInt16LE(l+28)===0&&cd-l-30>=nl&&b.subarray(l+30,l+30+nl).equals(name),'ZIP local mismatch');
 const start=l+30+nl;need(size<=cd-start,'Overlapping ZIP data');const data=b.subarray(start,start+size);need(crc(data)===c,'CRC mismatch');files.set(s,data);l=start+size;p+=46+nl;
 }need(p===e&&l===cd,'ZIP trailing data');filesCheck(files);return files;
}
const contract=require('./sdk/channels.json');
const targets=['camera','timeline','camera-effect','material','light','environment','physics','render','audio','ui','particle','tool','render-output'];
function manifest(m){
 const exact=(o,keys)=>need(o&&typeof o==='object'&&!Array.isArray(o)&&Object.keys(o).every(k=>keys.includes(k)),'Unknown manifest field');
 exact(m,['schema','api_version','kind','id','version','name','author','description','capabilities','runtime','actions',...(m?.api_version===6?['platform']:[])]);
 need(m&&[5,6].includes(m.api_version)&&m.schema===m.api_version&&m.kind==='native-plugin'&&platform.id(m.id)&&/^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$/.test(m.version),'Invalid native manifest identity');
 for(const [k,max] of [['name',96],['author',96],['description',1024]])need(typeof m[k]==='string'&&m[k].length>0&&m[k].length<=max&&!m[k].includes('\0'),'Invalid '+k);
 const r=m.runtime;exact(r,['engine','entry','platform','protocol']);need(r&&((r.engine==='native-worker-v1'&&r.entry==='binaries/plugin.exe')||(r.engine==='native-dll-v1'&&r.entry==='binaries/plugin.dll'))&&r.platform==='windows-x64'&&r.protocol===1,'Unsupported runtime');
 need(Array.isArray(m.actions)&&m.actions.length>0&&m.actions.length<=32&&Array.isArray(m.capabilities),'Invalid actions');
 const ids=new Set(),used=new Set();for(const a of m.actions){need(a&&/^[a-z][a-z0-9-]{1,47}$/.test(a.id)&&!ids.has(a.id)&&targets.includes(a.target)&&(m.api_version===6||a.target!=='render-output')&&typeof a.name==='string'&&!a.name.includes('\0')&&a.name.length>0&&a.name.length<=80&&typeof a.description==='string'&&!a.description.includes('\0')&&a.description.length>0&&a.description.length<=512&&!('module' in a),'Invalid action');ids.add(a.id);used.add(a.target);const common=['id','name','description','target'];
 if(['camera','timeline','camera-effect','material','light','environment'].includes(a.target)){
 exact(a,[...common,'effect','channels','transition']);need(a.target==='camera-effect'?typeof a.effect==='string'&&!a.effect.includes('\0')&&a.effect.length>0&&a.effect.length<=32:!('effect' in a),'Invalid effect');
 need(contract.transitions.includes(a.transition)&&Array.isArray(a.channels)&&a.channels.length>=1&&a.channels.length<=16&&new Set(a.channels).size===a.channels.length&&a.channels.every(k=>contract.channels.some(r=>r.name===k&&r.target===a.target&&(r.effect||'')===(a.effect||''))),'Unknown native clip channel/transition');
 }else if(a.target==='ui'){exact(a,[...common,'ui']);exact(a.ui,['base','density','shortcuts']);need(contract.ui.bases.includes(a.ui.base)&&contract.ui.densities.includes(a.ui.density),'Invalid UI metadata');const rows=a.ui.shortcuts??[];need(Array.isArray(rows)&&rows.length<=6&&new Set(rows.map(r=>r.action)).size===rows.length,'Invalid shortcuts');for(const row of rows){exact(row,['label','action']);need(typeof row.label==='string'&&row.label.length>0&&row.label.length<=40&&contract.ui.shortcut_actions.includes(row.action),'Invalid UI shortcut')}}
 else if(a.target==='particle'){exact(a,[...common,'particle_mode']);need(['plume','falling','rising','circle','random'].includes(a.particle_mode),'Invalid particle mode')}
 else exact(a,common);
 }
 need(m.capabilities.length===used.size&&new Set(m.capabilities).size===used.size&&m.capabilities.every(x=>used.has(x)),'Capabilities mismatch');if(m.api_version===6)platform.validate(m);return m;
}
function payload(files,m){return {schema:1,id:m.id,version:m.version,files:[...files].filter(([s])=>s!=='signature.mf').sort(([a],[b])=>a<b?-1:a>b?1:0).map(([path,b])=>({path,size:b.length,sha256:sha(b)}))}}
function seal(files,key){filesCheck(files,false);const m=manifest(json(files.get('manifest.json'))),priv=crypto.createPrivateKey(key);need(priv.asymmetricKeyType==='ec'&&priv.asymmetricKeyDetails.namedCurve==='prime256v1','P-256 private key required');const jwk=crypto.createPublicKey(priv).export({format:'jwk'}),pub=Buffer.concat([Buffer.from(jwk.x,'base64url'),Buffer.from(jwk.y,'base64url')]);const raw=Buffer.from(JSON.stringify(payload(files,m))),sig=crypto.sign('sha256',raw,{key:priv,dsaEncoding:'ieee-p1363'});files.set('signature.mf',Buffer.from(JSON.stringify({schema:1,algorithm:'ECDSA-P256-SHA256',public_key:pub.toString('hex'),payload:raw.toString('base64'),signature:sig.toString('hex')})));return zip(files)}
function verify(b){const f=unzip(b),m=manifest(json(f.get('manifest.json'))),s=json(f.get('signature.mf'));need(s&&Object.keys(s).sort().join(',')==='algorithm,payload,public_key,schema,signature','Unknown signature field');need(s.schema===1&&s.algorithm==='ECDSA-P256-SHA256'&&/^[a-f0-9]{128}$/.test(s.public_key)&&/^[a-f0-9]{128}$/.test(s.signature)&&typeof s.payload==='string','Invalid signature envelope');const raw=Buffer.from(s.payload,'base64');need(raw.toString('base64')===s.payload,'Invalid signature payload encoding');const parsed=json(raw),expected=payload(f,m);
 need(parsed.schema===1&&parsed.id===m.id&&parsed.version===m.version&&Array.isArray(parsed.files)&&parsed.files.length===expected.files.length&&parsed.files.every((x,i)=>x.path===expected.files[i].path&&x.size===expected.files[i].size&&x.sha256===expected.files[i].sha256),'Signed file list mismatch');const pub=Buffer.from(s.public_key,'hex'),key=crypto.createPublicKey({format:'jwk',key:{kty:'EC',crv:'P-256',x:pub.subarray(0,32).toString('base64url'),y:pub.subarray(32).toString('base64url')}});
 need(crypto.verify('sha256',raw,{key,dsaEncoding:'ieee-p1363'},Buffer.from(s.signature,'hex')),'Signature verification failed');return {manifest:m,sha256:sha(b),publisher_key_sha256:sha(pub)};
}
module.exports={MAX,FILE,need,sha,json,path,pe,manifest,filesCheck,zip,unzip,seal,verify};
