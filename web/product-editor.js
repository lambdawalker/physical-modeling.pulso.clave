// SPDX-License-Identifier: MIT
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './instrument-workbench.js';
export default function mountMadera(plugin,root,options){
 return mountInstrument(plugin,root,options,{
  product:'Madera',noun:'wood instrument',plural:'wood instruments',defaultNote:60,
  tabs:['All','Play','Body','Mallet','Mount','Texture','Execution','Mix','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Groove','Arrange','Library','Steps','MIDI'],
  styles:['execution-editor.css'],surfaces:[{id:1,label:'Wood surface',round:false}],actions:{hands:null,surface:null},
  mountExecution:mountExecutionEditor,mountWorkbench:(host,options)=>mountWorkbench(host,options,{product:'madera',storageDir:'.madera',stepsPerSlot:16,stepsPerBar:16,timingMin:-40,timingMax:40,factoryKits:[{id:5,label:'Salsa kit'},{id:6,label:'Reset slots'}],extraImports:[{label:'Import fitted modes',fileName:d=>`fit${d.slot}.txt`,value:3,success:'Measured modes loaded'}],libraryActions:[{id:4,label:'Use factory modes'}]}),workPages:['Library','Steps','MIDI'],
 });
}
