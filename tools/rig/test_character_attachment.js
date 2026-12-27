'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
const root=path.resolve(__dirname,'../..');
const read=n=>fs.readFileSync(path.join(root,'GmProject/scripts',n,n+'.gml'),'utf8');
const matrix=read('tl_update_matrix');
const start=matrix.indexOf('function character_copy_position(');
assert(start>=0);
const src=matrix.slice(start).replace('group = null ||','group === null ||');
const pos=m=>m.slice(12,15);
const mul=(p,m)=>[0,1,2].map(i=>p[0]*m[i]+p[1]*m[4+i]+p[2]*m[8+i]+m[12+i]);
function inverse(m){
    const a=m[0], b=m[4],c=m[8],d=m[1],e=m[5],f=m[9],g=m[2],h=m[6],i=m[10];
    const det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    const v=[(e*i-f*h)/det,(f*g-d*i)/det,(d*h-e*g)/det,0,(c*h-b*i)/det,(a*i-c*g)/det,(b*g-a*h)/det,0,(b*f-c*e)/det,(c*d-a*f)/det,(a*e-b*d)/det,0,0,0,0,1];
    const t=mul(pos(m),v);for(let axis=0;axis<3;++axis)v[12+axis]=-t[axis];return v;
}
const base=(angle,sx,sy,sz,t)=>{const c=Math.cos(angle),s=Math.sin(angle);return [sx*c,sx*s,0,0,-sy*s,sy*c,0,0,0,0,sz,0,...t,1];};
const at=p=>base(0,1,1,1,p);
const e={POS_TARGET:0,COPY_POS_X:1,COPY_POS_CHILD:4,POS_X:5,COPY_POS_OFFSET_X:8,COPY_POS_BLEND:11};
const env={X:0,Y:1,Z:2,e_value:e,abs:Math.abs,character_rig_for:t=>t&&t.group||null,
    matrix_position:pos,matrix_inverse_ext:inverse,point3D_mul_matrix:mul,lerp:(a,b,t)=>a+(b-a)*t};
vm.createContext(env);vm.runInContext(src,env);
const cp=(group,point,target,mask,blend,child=false)=>{
    const t={group,matrix:at(mul(point,group.matrix)),value:[{group},...mask,child,1,2,3,.1,.2,.3,blend]};
    return Array.from(env.character_copy_position(t,at(mul(target,group.matrix))));
};
let count=0;
const p=[3,-4,5],target=[10,4,7],offset=[1.1,2.2,3.3];
for(const angle of [0,.4,Math.PI/2,Math.PI,-.3]){
    for(const scale of [[1,1,1],[.5,1.2,3],[2,3,4],[-1,1,1]]){
        const group={character_preset_id:'face-feminine',matrix:base(angle,...scale,[100,-30,50])};
        for(let bits=0;bits<8;++bits)for(const blend of [0,.25,1])for(const child of [false,true]){
            const mask=[bits&1,bits&2,bits&4];
            const result=cp(group,p,target,mask,blend,child);
            const expected=mul(p.map((n,i)=>mask[i]?n+blend*(target[i]+(child?0:offset[i])-n):n),group.matrix);
            result.forEach((v,i)=>assert(Math.abs(v-expected[i])<1e-8));
            ++count;
        }
    }
}
const group={character_preset_id:'face-feminine',matrix:base(0,0,1,1,[10,20,30])};
assert.deepEqual(cp(group,p,target,[1,1,1],1),mul(p,group.matrix));
assert.equal(env.character_copy_position({group:{character_preset_id:'cat-ears'}},at(target)),null);
assert(matrix.includes('if (is_array(rigcopy))')&&matrix.includes('return [world[X],world[Y],world[Z]]'));
const editor=read('app_update_keyboard'),asset=read('asset_load');
assert(editor.includes('tl_set_parent(group,-1,false,null,false)')&&editor.includes('character_preset_id = preset'));
assert(editor.includes('action_cinematic_gait_commit(ids,allpos,allrows,before,animated)')&&editor.includes('if (at > first)'));
assert(asset.indexOf('character_group_loaded(')<asset.indexOf('history_save_loaded()',asset.indexOf('character_group_loaded(')));
assert(read('project_save_timeline').includes('character_preset_id')&&read('project_load_timeline').includes('character_preset_id'));
assert(editor.includes('if (attach && target = null) return 0'));
assert(editor.includes('character_preset_import(preset,attach ? save_id_get(target) : ""'));
console.log('PASS: '+count+' transformed face constraint cases, singular/foreign rig guards, history/persistence and selected-target source contracts.');

