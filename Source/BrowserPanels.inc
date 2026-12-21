// SPDX-License-Identifier: MIT
// Native panel data and actions are the authority for the browser interface.
int browserCatalogSlot=-1,browserVisiblePanel=0;
void browserPanels(bool catalog){
 namespace fx=pm::dsp::studio;auto& p=wk.studioPanel;auto mic=wk.micStrip();
 bool rebuild=catalog||browserCatalogSlot!=wk.bell;browserCatalogSlot=wk.bell;
 pm::ui::browser::studio(p,rebuild);pm::ui::browser::recording(p,mic,rebuild,browserVisiblePanel==1,part(wk.bell,invertId),part(wk.bell,delayId));
 if(rebuild){
  EM_ASM({Module.maderaCatalog=({groups:{},owners:{},categories:{},choices:{},profiles:[],work:{arrange:[],strokes:[]}});});
  for(int b=0;b<maxSlots;b++)for(int f=0;f<stride;f++){
   int id=baseFor(b)+f;if(canonical::retired(id)||meter(id)||f==6)continue;
   EM_ASM({Module.maderaCatalog.owners[$0]=({slot:$1,mic:$2?'A':''});},id,b,f==32||f==33);
  }
  static constexpr const char* groups[]={"Play","Body","Mallet","Player","Mix","Groove","Library","Mount","Texture","Microphones","Room","Arrange"};
  int savedPage=wk.page,savedBell=wk.bell;
  for(int page=0;page<12;page++)if(page!=6){wk.page=page;for(int b=0;b<maxSlots;b++){wk.bell=b;
   for(int j=0;j<7;j++){int id=page?wk.id(j):baseFor(b)+Workshop::playFields[j];if(canonical::retired(id)||meter(id))continue;
    EM_ASM({(Module.maderaCatalog.categories[$0]||=[]).push(UTF8ToString($1));},id,groups[page]);
    if(b==savedBell)EM_ASM({(Module.maderaCatalog.groups[UTF8ToString($0)]||=[]).push(String($1));},groups[page],id);
    if((id>=extension&&id<standId)||(id>=extraParts&&id<extraGrid))EM_ASM({Module.maderaCatalog.owners[$0]=({slot:$1,mic:''});},id,b);
   }
  }}wk.page=savedPage;wk.bell=savedBell;
  auto choices=[&](int id,const char*const* labels,int count){EM_ASM({Module.maderaCatalog.choices[$0]=[];},id);for(int v=0;v<count;v++)EM_ASM({Module.maderaCatalog.choices[$0].push(UTF8ToString($1));},id,labels[v]);};
  static constexpr const char* clocks[]={"Stopped","Internal","Host"};choices(162,clocks,3);
  for(int b=0;b<maxSlots;b++){
   for(int f:{18,23}){int id=baseFor(b)+f;EM_ASM({Module.maderaCatalog.choices[$0]=[];},id);for(int v=0;v<int(spec(id).high)+1;v++)EM_ASM({Module.maderaCatalog.choices[$0].push(UTF8ToString($1));},id,f==18?strikers[v].name:materials[v].name);}
   for(int f:{mountId,micId,invertId}){int id=part(b,f);EM_ASM({Module.maderaCatalog.choices[$0]=[];},id);for(int v=0;v<=spec(id).high;v++)EM_ASM({Module.maderaCatalog.choices[$0].push(UTF8ToString($1));},id,studioOption(partAlias(id),v));}
   for(int f=0;f<fx::localCount;f++){auto m=mic;m.slot=b;EM_ASM({Module.maderaCatalog.owners[$0]=({slot:$1,mic:UTF8ToString($2)});Module.maderaCatalog.categories[$0]=(['Mics','Microphones','Recording']);},p.local(m,f),b,f<=fx::backA||f==fx::levelA||f==fx::muteA?"A":f==fx::alignTime?"A/B":"B");}
  }
  for(int f=0;f<fx::microphone;f++)EM_ASM({Module.maderaCatalog.categories[$0]=(['FX','Strip','Recording']);},p.base+f);
  for(int f=0;f<fx::globalCount;f++)EM_ASM({Module.maderaCatalog.categories[$0]=[$1?'Room Space FX Recording':'Shape FX Recording'];},p.global(f),f>=fx::syncNote&&f<=fx::impulse);
  for(int f=0;f<pm::model::fields;f++)if(p.options.exposes(f))EM_ASM({(Module.maderaCatalog.categories[$0]||=[]).push('Model','Studio','Outputs');},p.options.base+f);
  for(int i:bellOrder)EM_ASM({Module.maderaCatalog.profiles.push({id:$0,name:UTF8ToString($1)});},i,bells[i].name);
  for(int id:{160,161,162,int(claveId),int(fillId),int(sequenceMode),int(chainLength)})EM_ASM({Module.maderaCatalog.work.arrange.push(String($0));},id);
  for(auto name:Workshop::strokes)EM_ASM({Module.maderaCatalog.work.strokes.push(UTF8ToString($0));},name);
  EM_ASM({Object.assign(Module.maderaCatalog.work,{transport:'162',tempo:'161',pattern:'160',edited:String($0),stepMeter:$1,stepsPerSlot:16});},sequenceMode,stepMeter);
 }
 EM_ASM({Module.maderaLayout=({slot:$0,count:$1,max:$2,profile:$3,profileNote:$4,catalog:Module.maderaCatalog,studio:Module.pulsoStudio,recording:Module.pulsoRecording,work:{...Module.maderaCatalog.work,slot:$5,step:$6,bar:0,learn:$7,message:UTF8ToString($8),cells:[]}});},wk.bell,slots(wk.a),maxSlots,int(wk.values()[6]),noteForAction(wk.a,wk.bell*5),wk.slot,wk.cell%16,wk.learn,wk.message);
 EM_ASM({Module.maderaLayout.slots=[];});
 for(int b=0;b<slots(wk.a);b++){
  int profile=int(wk.a[baseFor(b)+6]);
  EM_ASM({Module.maderaLayout.slots.push({name:UTF8ToString($0),code:UTF8ToString($1)});},bells[profile].name,ui::codes[profile]);
 }
 EM_ASM({Module.maderaLayout.camera=({yaw:$0,pitch:$1,zoom:$2,x:$3,y:$4,focus:!!$5,vibration:!!$9});Module.maderaLayout.aim=({x:$6,y:$7,face:1,velocity:$8,round:false});},pose.yaw,pose.pitch,pose.zoom,pose.pan.x,pose.pan.y,!wk.rack,wk.targets[wk.bell].aim.point.x,wk.targets[wk.bell].aim.point.y,wk.targets[wk.bell].velocity,pose.vibrate);
 auto variance=wk.mapVariation(wk.bell);
 EM_ASM({Object.assign(Module.maderaLayout.aim,{spreadX:$0,spreadY:$1,rotation:$2,variationShape:$3});},variance.x,variance.y,variance.rotation,variance.shape);
 pm::ui::browser::surface(wk.book().surface(wk.bell,0));
 EM_ASM({Module.maderaLayout.aim.surfaces=([{id:1,label:'Wood surface',...Module.pulsoSurface}]);});
 if(browserVisiblePanel==2)for(int b=0;b<slots(wk.a);b++)for(int j=0;j<16;j++){auto s=Stroke::decode(int(wk.a[grid(b*16+j)]));EM_ASM({Module.maderaLayout.work.cells.push({art:$0,velocity:$1,ms:$2});},s.art,s.velocity,s.ms);}
}
void browserLayout(bool catalog)override{
 browserPanels(catalog);pm::ui::browser::execution(wk.keyEditor,wk.book());
 EM_ASM({Module.maderaLayout.key=Module.pulsoExecution;Module.onLayout(Module.maderaLayout);});
}
void browserAction(int action,float value,float other)override{
 if(!std::isfinite(value)||!std::isfinite(other))return;
 auto put=[&](int id,float v){write(id,v);};
 if(pm::ui::browser::executionAction(wk.keyEditor,wk.book(),action,value,other,put,wk.bell)){flushContact();dirty=true;repaint();return;}
 if(pm::ui::browser::recordingAction(wk.studioPanel,wk.micStrip(),action,value,put)){dirty=true;repaint();return;}
 switch(action){
 case 0:if(value>=0&&value<float(maxSlots)){if(value>=slots(wk.a))write(slotsId,int(value)+1);wk.bell=int(value);wk.clampSelection();values=wk.values();}break;
 case 1:write(slotsId,std::clamp(int(value),1,int(maxSlots)));wk.clampSelection();values=wk.values();break;
 case 2:write(wk.base()+6,value);break;
 case 3:write(wk.base()+6,stepProfile(int(wk.values()[6]),value<0?-1:1));break;
 case 4:wk.targets[wk.bell].set(0,value);wk.targets[wk.bell].set(1,other);break;
 case 5:wk.targets[wk.bell].velocity=std::clamp(int(value),1,127);break;
 case 7:wk.strikePoint(0);flushContact();break;
 case 8:wk.rack=!wk.rack;break;
 case 9:pose.resetView();break;
 case 10:pose.vibrate=!pose.vibrate;break;
 case 12:pose.yaw=value;pose.pitch=std::clamp(other,-1.45f,1.45f);break;
 case 13:pose.zoom=std::clamp(value,.55f,1.65f);wk.rack=!other;break;
 case 14:pose.pan.x=value;pose.pan.y=other;break;
 case 15:case 16:case 17:wk.editMapVariation(action,value,other);break;
 case 50:{int cell=int(value);if(cell<0||cell>=slots(wk.a)*16)break;wk.cell=cell;wk.bell=cell/16;values=wk.values();auto h=Stroke::decode(int(wk.a[grid(cell)]));if(other)h={};else if(!h.velocity)h={0,100,0};write(grid(cell),h.pack());break;}
 case 51:case 52:case 53:{auto h=Stroke::decode(int(wk.a[grid(wk.cell)]));if(action==51)h.art=std::clamp(int(value),0,4);else if(action==52)h.velocity=std::clamp(int(value),1,127);else h.ms=std::clamp(int(value),-40,40);if(!h.velocity&&action==51)h.velocity=100;write(grid(wk.cell),h.pack());break;}
 case 54:for(int b=0;b<slots(wk.a);b++)for(int j=0;j<16;j++)write(grid(b*16+j),score(wk.a,j,b,sectionFor(wk.a,j),false).pack());write(sequenceMode,1);break;
 case 60:wk.slot=std::clamp(int(value),1,8);break;
 case 61:if(value>=1&&value<=6)wk.library(int(value),put);break;
 case 62:wk.saveMidi(false);EM_ASM({try{Module.pulsoDownload=FS.readFile(UTF8ToString($0));}catch{Module.pulsoDownload=null;}},wk.midiPath);break;
 case 70:if(value==0){wk.learn=-2;wk.message="Choose a control, then move a MIDI controller";}else if(value==1){for(int i=mapStart;i<cpuMeter;i++)write(i,0);wk.learn=-1;}break;
 case 71:if(wk.learn==-2&&value>=0&&value<Executions::first&&!meter(int(value))&&!canonical::retired(int(value)))wk.learn=int(value);break;
 case 90:browserVisiblePanel=std::clamp(int(value),0,2);break;
 default:return;
 }
 dirty=true;repaint();
}

