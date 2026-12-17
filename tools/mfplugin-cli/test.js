'use strict';
const assert=require('node:assert/strict'),crypto=require('node:crypto'),fs=require('node:fs'),os=require('node:os'),p=require('node:path'),cp=require('node:child_process'),fmt=require('./format');
const temp=fs.mkdtempSync(p.join(os.tmpdir(),'mf-sdk6-test-')),cli=p.join(__dirname,'cli.js');
const command=(args,cwd=temp)=>{const r=cp.spawnSync(process.execPath,[cli,...args],{cwd,encoding:'utf8'});assert.equal(r.status,0,r.stderr);return r.stdout};
try{
 command(['create','AdvancedEditor','--language','cpp','--id','test.advanced']);const root=p.join(temp,'AdvancedEditor');
 assert(fs.existsSync(p.join(root,'binaries/modules')));assert(fs.existsSync(p.join(root,'ui/localization')));const m=JSON.parse(fs.readFileSync(p.join(root,'manifest.json')));
 // Non-executable synthetic PE header fixture tests the parser, NOT a Windows build.
 const pe=Buffer.alloc(256);pe.write('MZ');pe.writeUInt32LE(64,60);pe.writeUInt32LE(0x4550,64);pe.writeUInt16LE(0x8664,68);pe.writeUInt16LE(112,84);pe.writeUInt16LE(0x2002,86);pe.writeUInt16LE(0x20b,88);
 fs.writeFileSync(p.join(root,'binaries/plugin.dll'),pe);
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
 const invalid=new Map(f);invalid.set('binaries/plugin.dll',Buffer.from('not a PE'));fail(()=>fmt.zip(invalid));
 for(const key of ['manifest.json','signature.mf','binaries/plugin.dll','LICENSE','README.md']){const absent=new Map(f);absent.delete(key);fail(()=>fmt.zip(absent))}
 const both=new Map(f);const exe=Buffer.from(pe);exe.writeUInt16LE(2,86);both.set('binaries/plugin.exe',exe);fail(()=>fmt.zip(both));
 const mismatch=new Map(f),wrongEntry=structuredClone(m);wrongEntry.runtime={...wrongEntry.runtime,engine:'native-worker-v1',entry:'binaries/plugin.exe'};mismatch.set('manifest.json',Buffer.from(JSON.stringify(wrongEntry)));fail(()=>fmt.zip(mismatch));
 const legacy=new Map(f);legacy.delete('binaries/plugin.dll');legacy.set('binaries/plugin.exe',exe);legacy.set('manifest.json',Buffer.from(JSON.stringify(wrongEntry)));const sealed=fmt.seal(legacy,fs.readFileSync(p.join(root,'.mfkeys/publisher.pem')));assert.equal(fmt.verify(sealed).manifest.runtime.entry,'binaries/plugin.exe');
 const invalidM=structuredClone(m);invalidM.actions[0].target='render-output';fail(()=>fmt.manifest(invalidM));invalidM.actions[0].target='camera';fail(()=>fmt.manifest(invalidM));
 const badPlatform=structuredClone(m);badPlatform.platform.permissions.push('network.access');fail(()=>fmt.manifest(badPlatform));badPlatform.platform.permissions.pop();badPlatform.platform.dependencies.push({id:m.id,range:{min:'1.0.0',max:'2.0.0'},optional:false});fail(()=>fmt.manifest(badPlatform));badPlatform.platform.dependencies=[];badPlatform.platform.type='total-conversion';fail(()=>fmt.manifest(badPlatform));badPlatform.platform.type='system';fail(()=>fmt.manifest(badPlatform));
 const legacy5=structuredClone(m);legacy5.schema=legacy5.api_version=5;delete legacy5.platform;fail(()=>fmt.manifest(legacy5));
 // Optional signed workspace resource: strict layout validation and signature enforcement.
 command(['create','WorkspaceEditor','--language','cpp','--template','workspace']);const workspace=p.join(temp,'WorkspaceEditor');
 const wm=JSON.parse(fs.readFileSync(p.join(workspace,'manifest.json'))),layoutFile='ui/layouts/workspace.json';
 const layout=JSON.parse(fs.readFileSync(p.join(workspace,layoutFile))),wv=require('./workspace').validate;
 assert.equal(wv(layout,wm).buttons[0].action,'lens-studio');
 const corrupt=(change)=>{const copy=structuredClone(layout);change(copy);fail(()=>wv(copy,wm))};
 corrupt(x=>x.buttons[0].action='missing');corrupt(x=>x.buttons[0].placement='global');
 corrupt(x=>x.buttons[0].html='<script>');corrupt(x=>x.buttons.push(structuredClone(x.buttons[0])));
 corrupt(x=>x.buttons[0].modal.columns=3);corrupt(x=>x.buttons[0].modal.controls[1].default=4);
 corrupt(x=>x.buttons[0].modal.controls[2].default=1000);corrupt(x=>x.buttons[0].modal.controls[2].step=0);
 corrupt(x=>x.buttons[0].modal.controls[2].step=0.0001);corrupt(x=>x.buttons[0].modal.controls[2].id='preset');
 corrupt(x=>x.buttons[0].modal.controls[1].options.push('Custom'));corrupt(x=>x.buttons[0].modal.controls[2].type='html');
 corrupt(x=>x.buttons[0].modal.controls[6].default=1);
 corrupt(x=>x.buttons[0].modal.controls=Array.from({length:17},()=>({type:'separator'})));
 const oldWorkspace=structuredClone(wm);oldWorkspace.api_version=5;fail(()=>wv(layout,oldWorkspace));
 fs.writeFileSync(p.join(workspace,'binaries/plugin.dll'),pe);command(['keygen'],workspace);command(['validate'],workspace);command(['package'],workspace);
 const wf=fmt.unzip(fs.readFileSync(p.join(workspace,'motionforge-plugin.mfplugin')));
 assert(wf.has(layoutFile));const validChange=structuredClone(layout);validChange.buttons[0].label='Different label';
 wf.set(layoutFile,Buffer.from(JSON.stringify(validChange)));fail(()=>fmt.verify(fmt.zip(wf)));
 const staticFile=p.join(root,'a.mfsettings');fs.copyFileSync(p.join(__dirname,'../../docs/sdk/examples/basic-settings.mfsettings'),staticFile);assert.equal(JSON.parse(command(['validate',staticFile])).manifest.api_version,6);
 const rejected=JSON.parse(fs.readFileSync(staticFile));for(let old=1;old<6;old++){rejected.api_version=rejected.schema=old;fail(()=>require('./sdk/sdk-validator').validate(JSON.stringify(rejected),require('./sdk/channels.json')));}

 if(process.platform==='linux'){
  fs.mkdirSync(p.join(root,'build'),{recursive:true});let build=cp.spawnSync('g++',['-std=c++17','-O2','-shared','-fPIC','-Isdk','src/plugin.cpp','-o','build/plugin-dev.so'],{cwd:root,encoding:'utf8'});assert.equal(build.status,0,build.stderr);
  const host=p.join(root,'build/test-host');const cc=cp.spawnSync('g++',['-std=c++17','-O2','-DMOTIONFORGE_PLUGIN_DEV_TEST',p.join(__dirname,'../plugin-host/PluginHost.cpp'),'-ldl','-o',host],{encoding:'utf8'});assert.equal(cc.status,0,cc.stderr);
  const r=cp.spawnSync(host,[p.join(root,'build/plugin-dev.so')],{input:'MFW1\naction inspect-frame\ncontext project.frame 42\nend\n',encoding:'utf8'});assert.equal(r.status,0,r.stderr);assert.equal(r.stdout,'MFW1\nreport 42\nend\n');
  const bad=cp.spawnSync(host,[p.join(root,'build/plugin-dev.so')],{input:'MFW1\naction wrong\nend\n',encoding:'utf8'});assert.notEqual(bad.status,0);assert.equal(bad.stdout,'');
  for (const [template,action,expected] of [['camera','camera-dolly','frame 24 40'],['render-provider','warm-output','field r.r'],['particle-provider','embers','field rate 50'],['audio','audio-level','field volume']]){
   const name='Template'+template.replace(/-/g,'');command(['create',name,'--language','cpp','--template',template]);const example=p.join(temp,name);const manifest=JSON.parse(fs.readFileSync(p.join(example,'manifest.json')));fmt.manifest(manifest);
   const library=p.join(example,'plugin.so');const res=cp.spawnSync('g++',['-std=c++17','-O2','-shared','-fPIC','-Isdk','src/plugin.cpp','-o',library],{cwd:example,encoding:'utf8'});assert.equal(res.status,0,res.stderr);
   const actual=cp.spawnSync(host,[library],{input:'MFW1\naction '+action+'\ncontext project.frame 42\nend\n',encoding:'utf8'});assert.equal(actual.status,0,actual.stderr);assert(actual.stdout.includes(expected),actual.stdout);
  }
  const lib=p.join(workspace,'workspace.so');
  const wc=cp.spawnSync('g++',['-std=c++17','-O2','-shared','-fPIC','-Isdk','src/plugin.cpp','-o',lib],{cwd:workspace,encoding:'utf8'});assert.equal(wc.status,0,wc.stderr);
  for(const [input,expected] of [
   ['context selected.camera.fov 68\ncontext ui.preset 2\ncontext ui.duration 36\ncontext ui.keep-current 1\n','MFW1\nframe 0 68\nframe 36 85\nend\n'],
   ['context selected.camera.fov 89\ncontext ui.preset 0\ncontext ui.fov 51\ncontext ui.duration 12\ncontext ui.keep-current 0\n','MFW1\nframe 0 60\nframe 12 51\nend\n']
  ]){
   const out=cp.spawnSync(host,[lib],{input:'MFW1\naction lens-studio\n'+input+'end\n',encoding:'utf8'});assert.equal(out.status,0,out.stderr);assert.equal(out.stdout,expected);
  }
  command(['create','LegacyExe','--language','cpp','--entry','exe']);const oldRoot=p.join(temp,'LegacyExe');fs.mkdirSync(p.join(oldRoot,'build'));build=cp.spawnSync('g++',['-std=c++17','-O2','-Isdk','src/plugin.cpp','-o','build/plugin-dev'],{cwd:oldRoot,encoding:'utf8'});assert.equal(build.status,0,build.stderr);const old=cp.spawnSync(p.join(oldRoot,'build/plugin-dev'),[],{input:'MFW1\naction inspect-frame\ncontext project.frame 7\nend\n',encoding:'utf8'});assert.equal(old.status,0,old.stderr);assert.equal(old.stdout,'MFW1\nreport 7\nend\n');
 }
 if(process.env.MF_TEST_ARCHIVE){fs.copyFileSync(file,process.env.MF_TEST_ARCHIVE)}
 console.log('SDK 6 DLL CLI: scaffold, signature, archive, tampering, paths, PE header, static pack, registry entry and signed workspace validation, tamper protection, modal input C++ IPC and legacy development C++ IPC passed.');
}finally{fs.rmSync(temp,{recursive:true,force:true})}
