// SPDX-License-Identifier: MIT
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let state,writes=[],states=[];
const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>state=x,onParameter:(...x)=>writes.push(x),onPiano(){},onMidi(){},onState:(...x)=>states.push(x)});
const act=(id,value=0,other=0)=>{editor._pulso_ui_action(id,value,other);editor._pulso_ui_layout(0);};
editor._pulso_ui_init(1120,800,48000);editor._pulso_ui_layout(1);
assert(state.count>0&&state.catalog.groups.Play.includes('0'));
assert(!Object.values(state.catalog.groups).flat().includes('3'));
assert.equal(state.studio.modeMesh.rows.length,19);assert(state.recording.fields.model_a);
// Slot cards are native model metadata, including off-screen/automated slots.
const initialSlots=structuredClone(state.slots),initialCount=state.count;
assert.equal(initialSlots.length,initialCount);assert(initialSlots.every(s=>s.name&&s.code));
assert.equal(initialSlots[0].name,state.catalog.profiles.find(p=>p.id===state.profile).name);
const originalSecond=state.catalog.profiles.find(p=>p.name===initialSlots[1].name).id;
editor._pulso_ui_parameter(46,12);editor._pulso_ui_layout(0);
assert.equal(state.slot,0);assert.equal(state.slots[1].name,state.catalog.profiles.find(p=>p.id===12).name);assert.equal(state.slots[1].code,'TMP BAS');
editor._pulso_ui_parameter(46,originalSecond);editor._pulso_ui_layout(0);
act(1,initialCount+1);assert.equal(state.slots.length,initialCount+1);assert(state.slots.every(s=>s.name&&s.code));
act(0,initialCount);act(2,19);assert.equal(state.slots.at(-1).code,'LOG LO');assert.equal(state.slots.at(-1).name,state.catalog.profiles.find(p=>p.id===19).name);
act(1,initialCount);assert.equal(state.slots.length,initialCount);assert(state.slot<initialCount);
act(0,0);assert.deepEqual(state.slots,initialSlots);
const vibration=state.camera.vibration,cameraWrites=writes.length;assert.equal(typeof vibration,'boolean');
act(10);assert.equal(state.camera.vibration,!vibration);act(10);assert.equal(state.camera.vibration,vibration);assert.equal(writes.length,cameraWrites);
act(90,1);assert.equal(state.recording.polar.points.length,97);
// Entering the profile's 3D workflow must also work from the native flat view.
editor._pulso_ui_mouse(49,105,1,1,0);editor._pulso_ui_mouse(49,105,1,0,0);
act(20,60);assert.equal(state.key.specs.length,33);assert.equal(state.key.preview.points.length,101);
assert.equal(state.key.specs[7].selector,9);assert.equal(state.key.position.xVariation,2);
assert.equal(state.key.position.face,6);assert.deepEqual(state.key.specs[6].choices,['Wood surface']);assert.equal(state.key.position.surfaces[0].shape,0);assert.equal(state.aim.surfaces[0].shape,0);
const baseline=writes.length;
act(24,10,43);act(21,1,state.key.profile);assert.equal(state.key.values[10],43);assert.equal(state.key.position.surfaces[0].shape,4);assert.equal(state.key.position.surfaces[0].exponent,2/.17);assert.equal(writes.length,baseline);
act(30);assert.equal(writes.length,baseline);assert(states.some(s=>s.includes('executionPreview')));
act(37,18,101);assert.equal(state.key.values[0],18);assert.equal(state.key.values[1],101);
// Drive the real editor event path: a 3D hit places and auditions this draft.
act(13,1,1);act(31,1);editor._pulso_ui_scene_mode(1);editor._pulso_ui_frame();
const previews=()=>states.filter(s=>s.includes('executionPreview'));
let hit=null;const beforePreview=previews().length;
for(let y=155;y<515&&!hit;y+=16)for(let x=44;x<620&&!hit;x+=16){
 editor._pulso_ui_mouse(x,y,1,1,0);editor._pulso_ui_mouse(x,y,1,0,0);
 if(previews().length>beforePreview)hit=[x,y];
}
assert(hit,'3D scene has an audible draft hit');editor._pulso_ui_layout(0);
let preview=previews().at(-1).at(-1).split(' ').map(Number);
assert.equal(preview[2+10],43);assert.equal(preview[2],state.key.values[0]);assert.equal(preview[3],state.key.values[1]);assert.equal(writes.length,baseline);
let count=previews().length;editor._pulso_ui_mouse(...hit,2,1,0);editor._pulso_ui_mouse(...hit,2,0,0);assert.equal(previews().length,count+1);
const camera={...state.camera};count=previews().length;
editor._pulso_ui_mouse(...hit,3,1,0);editor._pulso_ui_motion(hit[0]+32,hit[1]+12,0);editor._pulso_ui_mouse(hit[0]+32,hit[1]+12,3,0,0);editor._pulso_ui_layout(0);
assert.notEqual(state.camera.yaw,camera.yaw);assert.equal(previews().length,count);
const zoom=state.camera.zoom;editor._pulso_ui_scroll(...hit,0,1,0);editor._pulso_ui_layout(0);assert.notEqual(state.camera.zoom,zoom);assert.equal(writes.length,baseline);
act(31,0);act(20,-1);act(20,60);assert.notEqual(state.key.values[10],43);
act(24,10,43);act(29);assert.equal(state.key,null);assert(writes.length>baseline);
act(20,60);assert.equal(state.key.values[10],43);act(20,-1);
act(90,2);assert.equal(state.work.cells.length,state.count*16);
act(50,0);act(53,-6);assert.equal(state.work.cells[0].ms,-6);
act(20,60);const storedVariation=state.key.values.slice(2,6);act(20,-1);
const beforeMapWrites=writes.length;act(15,23,45);act(16,61);act(17,1);act(4,31,92);act(7);
assert.equal(state.aim.spreadX,23);assert.equal(state.aim.spreadY,45);assert.equal(state.aim.rotation,61);assert.equal(state.aim.variationShape,1);assert.equal(writes.length,beforeMapWrites);
preview=previews().at(-1).at(-1).split(' ').map(Number);assert.deepEqual(preview.slice(2,8),[31,92,23,45,61,1]);
act(20,60);assert.deepEqual(state.key.values.slice(2,6),storedVariation);act(20,-1);
// The native main dock edits the same transient override as HTML.
editor._pulso_ui_scene_mode(0);editor._pulso_ui_frame();
const dockWrites=writes.length,dockPreviews=previews().length;
editor._pulso_ui_mouse(875,659,1,1,0);editor._pulso_ui_mouse(875,659,1,0,0);editor._pulso_ui_layout(0);
assert.equal(state.aim.variationShape,0);
editor._pulso_ui_mouse(984,711,1,1,1);editor._pulso_ui_motion(1004,696,1);editor._pulso_ui_mouse(1004,696,1,0,1);editor._pulso_ui_layout(0);
assert(state.aim.spreadX>23&&state.aim.spreadY>45);assert.equal(state.aim.x,31);assert.equal(state.aim.y,92);
editor._pulso_ui_mouse(984,711,2,1,0);editor._pulso_ui_mouse(984,711,2,0,0);
assert.equal(previews().length,dockPreviews+1);assert.equal(writes.length,dockWrites);
preview=previews().at(-1).at(-1).split(' ').map(Number);assert.deepEqual(preview.slice(2,8),[31,92,state.aim.spreadX,state.aim.spreadY,61,0]);
editor._pulso_ui_destroy();console.log('Madera native schema, graphs, isolated audition, assignment, save/cancel and sequencer actions passed');
