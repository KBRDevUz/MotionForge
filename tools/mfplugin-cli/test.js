'use strict';
const assert=require('node:assert/strict'),crypto=require('node:crypto'),fs=require('node:fs'),os=require('node:os'),p=require('node:path'),cp=require('node:child_process'),fmt=require('./format');
const temp=fs.mkdtempSync(p.join(os.tmpdir(),'mf-sdk5-test-')),cli=p.join(__dirname,'cli.js');
const command=(args,cwd=temp)=>{const r=cp.spawnSync(process.execPath,[cli,...args],{cwd,encoding:'utf8'});assert.equal(r.status,0,r.stderr);return r.stdout};
try{
 command(['create','AdvancedEditor','--language','cpp','--id','test.advanced']);const root=p.join(temp,'AdvancedEditor');
 assert(fs.existsSync(p.join(root,'binaries/modules')));assert(fs.existsSync(p.join(root,'ui/localization')));const m=JSON.parse(fs.readFileSync(p.join(root,'manifest.json')));
 // Non-executable synthetic PE header fixture tests the parser, NOT a Windows build.
 const pe=Buffer.alloc(256);pe.write('MZ');pe.writeUInt32LE(64,60);pe.writeUInt32LE(0x4550,64);pe.writeUInt16LE(0x8664,68);pe.writeUInt16LE(112,84);pe.writeUInt16LE(2,86);pe.writeUInt16LE(0x20b,88);
 fs.writeFileSync(p.join(root,'binaries/plugin.exe'),pe);
 command(['keygen'],root);command(['validate'],root);const result=JSON.parse(command(['package'],root));
 const file=p.join(root,'motionforge-plugin.mfplugin'),b=fs.readFileSync(file);assert.equal(fmt.verify(b).manifest.id,m.id);assert.equal(JSON.parse(command(['validate',file])).sha256,result.sha256);
 assert.equal(JSON.parse(command(['registry-entry',file,'--repository','test/advanced','--keywords','editor,render'])).publisher_key_sha256,result.publisher_key_sha256);
 const f=fmt.unzip(b);assert(f.has('signature.mf'));assert(!f.has('.mfkeys/publisher.pem'));assert(!f.has('src/plugin.cpp'));
 const fail=(fn)=>assert.throws(fn);
 const wrong=Buffer.from(b);wrong[35]^=1;fail(()=>fmt.verify(wrong));fail(()=>fmt.verify(Buffer.concat([b,Buffer.from('x')])));
 const mutated=new Map(f);mutated.set('README.md',Buffer.from('changed'));fail(()=>fmt.verify(fmt.zip(mutated)));
 const badSig=new Map(f),s=JSON.parse(f.get('signature.mf'));s.signature='00'.repeat(64);badSig.set('signature.mf',Buffer.from(JSON.stringify(s)));fail(()=>fmt.verify(fmt.zip(badSig)));
 const wrongKey=new Map(f),sig=JSON.parse(f.get('signature.mf'));sig.public_key='00'.repeat(64);wrongKey.set('signature.mf',Buffer.from(JSON.stringify(sig)));fail(()=>fmt.verify(fmt.zip(wrongKey)));
 for(const name of ['../escape','resources/../escape','resources/CON.txt','resources/a.exe','resources/a.dll','resources/a.ps1','resources/x\\a','resources/foo.','resources//a','C:/a'])fail(()=>fmt.path(name));
 const dup=new Map(f);dup.set('resources/a',Buffer.from('1'));dup.set('resources/A',Buffer.from('2'));fail(()=>fmt.zip(dup));
 const conflict=new Map(f);conflict.set('resources/a',Buffer.from('1'));conflict.set('resources/a/b',Buffer.from('2'));fail(()=>fmt.zip(conflict));
 const invalid=new Map(f);invalid.set('binaries/plugin.exe',Buffer.from('not a PE'));fail(()=>fmt.zip(invalid));
 for(const key of ['manifest.json','signature.mf','binaries/plugin.exe','LICENSE','README.md']){const absent=new Map(f);absent.delete(key);fail(()=>fmt.zip(absent))}
 const invalidM=structuredClone(m);invalidM.actions[0].target='render-output';fail(()=>fmt.manifest(invalidM));invalidM.actions[0].target='camera';fail(()=>fmt.manifest(invalidM));
 const staticFile=p.join(root,'a.mfsettings');fs.copyFileSync(p.join(__dirname,'../../docs/sdk/examples/basic-settings.mfsettings'),staticFile);assert.equal(JSON.parse(command(['validate',staticFile])).manifest.api_version,5);
 if(process.platform==='linux'){
  command(['build','--platform','linux-dev'],root);
  const r=cp.spawnSync(p.join(root,'build/plugin-dev'),[],{input:'MFW1\naction inspect-frame\ncontext project.frame 42\nend\n',encoding:'utf8'});assert.equal(r.status,0,r.stderr);assert.equal(r.stdout,'MFW1\nreport 42\nend\n');
 }
 if(process.env.MF_TEST_ARCHIVE){fs.copyFileSync(file,process.env.MF_TEST_ARCHIVE)}
 console.log('SDK 5 CLI: scaffold, signature, archive, tampering, paths, PE header, static pack, registry entry and development C++ IPC passed.');
}finally{fs.rmSync(temp,{recursive:true,force:true})}
