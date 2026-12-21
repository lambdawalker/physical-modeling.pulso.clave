// SPDX-License-Identifier: MIT
// Real browser coverage for the native-backed Madera panel and profile workflows.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{const page=await browser.newPage({viewport:{width:1280,height:1000},hasTouch:true}),errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{window.audioPeak=0;const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);for(const v of samples)window.audioPeak=Math.max(window.audioPeak,Math.abs(v));},10);}};});
 await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 // Slot-card labels follow native presets, including automation on another slot.
 const card=n=>page.locator(`.slot-strip .slot-card[data-slot="${n}"]`),preset=page.locator('.drum-preset');
 await card(0).waitFor();const initialPreset=await preset.inputValue(),initialName=await preset.locator('option:checked').textContent();
 assert.equal(await card(0).getAttribute('title'),initialName);assert.equal(await card(0).locator('.slot-name').textContent(),'261 GRN');
 const secondProfile=await page.evaluate(async()=>Number((await window.testNode.editorRequest('snapshot'))[46]));
 await page.evaluate(()=>window.testNode.setParameterValues({'46':{id:'46',value:12,normalized:false}}));
 await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="1"] .slot-name')?.textContent==='TMP BAS');assert.equal(await card(0).getAttribute('aria-pressed'),'true');
 await page.evaluate(value=>window.testNode.setParameterValues({'46':{id:'46',value,normalized:false}}),secondProfile);
 await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="1"] .slot-name')?.textContent==='211 LG');
 await preset.selectOption('12');await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="0"] .slot-name')?.textContent==='TMP BAS');
 assert((await card(0).getAttribute('aria-label')).includes(await preset.locator('option:checked').textContent()));
 await preset.selectOption(initialPreset);await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="0"] .slot-name')?.textContent==='261 GRN');
 const vibration=page.locator('[data-command="vibration"]'),wasVibrating=await vibration.getAttribute('aria-pressed');assert(['true','false'].includes(wasVibrating));
 await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),String(wasVibrating!=='true'));await vibration.click();assert.equal(await vibration.getAttribute('aria-pressed'),wasVibrating);
 const metadata=await page.evaluate(async()=>({pairs:(await import('./knob-pairs.js')).default,visible:await window.testNode.editorRequest('presentation')}));for(const [base,depth]of Object.entries(metadata.pairs)){assert(metadata.visible[base]&&!metadata.visible[base].hidden&&!metadata.visible[base].readOnly);assert(metadata.visible[depth]&&!metadata.visible[depth].hidden&&!metadata.visible[depth].readOnly);}
 const tab=name=>page.locator('.instrument-tabs').getByRole('button',{name,exact:true});
 for(const name of ['Body','Mallet','Texture','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect','Library','Steps','MIDI']){await tab(name).click();assert.equal(await page.locator('.controls-heading h2').textContent(),name);assert(await page.locator('.controls-scroll').textContent());}
 await tab('Steps').click();assert(await page.locator('[aria-label="Step sequencer"] button').count()>=16);await page.locator('[data-cell="0"]').click();const timing=page.locator('[data-step-value="ms"]');await timing.fill('-6');await timing.press('Tab');assert.equal(await timing.inputValue(),'-6');
 await tab('Library').click();assert(await page.getByRole('button',{name:'Import fitted modes',exact:true}).isVisible());
 await tab('All').click();const search=page.getByRole('searchbox',{name:'Find a parameter'});await search.fill('physical_execution');assert.equal(await page.locator('.knobs .knob').count(),0);await search.fill('tuning');assert(await page.locator('.knobs .knob').count()>0);await page.locator('.search-scope').click();assert(await page.locator('.knob-slot').count()>1);await search.fill('');
 const key=page.locator('.piano [data-midi="60"]'),dialog=page.getByRole('dialog',{name:'Execution profile'});await key.scrollIntoViewIfNeeded();await key.click({modifiers:['Control']});await dialog.waitFor();
 assert.equal(await dialog.locator('fieldset').count(),5);assert(await dialog.locator('.envelope-line').getAttribute('d'));
 const saved=await page.evaluate(()=>window.testNode.getState());const curve=await dialog.locator('.envelope-line').getAttribute('d');const pressure=dialog.locator('[data-field="18"] input[data-parameter="18"]');await pressure.fill('73');await pressure.press('Enter');assert.notEqual(await dialog.locator('.envelope-line').getAttribute('d'),curve);await dialog.getByRole('combobox',{name:'Velocity source'}).selectOption('1');assert(await dialog.locator('[data-field="7"] input[data-parameter="7"]').isEnabled());const angle=dialog.locator('[data-field="10"] input[data-parameter="10"]');await angle.fill('43');await angle.press('Enter');await dialog.getByRole('combobox',{name:'Assigned instrument'}).selectOption('1');assert.equal(await angle.inputValue(),'43');
 const surface=dialog.getByRole('button',{name:'Surface 1: Wood surface',exact:true});assert.equal(await surface.textContent(),'S1');assert.equal(await surface.getAttribute('aria-pressed'),'true');assert.equal(await dialog.locator('[data-field="6"]').count(),0);
 const outline=dialog.locator('.surface-outline'),physical=dialog.getByRole('button',{name:'Show actual hitting surface',exact:true}),pathBefore=await outline.getAttribute('d');
 const variation=await dialog.locator('.surface-variation').getAttribute('d'),areaShape=await dialog.locator('[data-field="5"] input[data-parameter="5"]').inputValue();
 await physical.click();assert.notEqual(await outline.getAttribute('d'),pathBefore);assert.equal(await dialog.locator('.surface-variation').getAttribute('d'),variation);assert.equal(await dialog.locator('[data-field="5"] input[data-parameter="5"]').inputValue(),areaShape);assert.equal(await angle.inputValue(),'43');
 await physical.click();assert.equal(await outline.getAttribute('d'),pathBefore);assert.deepEqual(await page.evaluate(()=>window.testNode.getState()),saved);

 // The same toolbar and surface selector are shared with the main map.
 assert.deepEqual(await dialog.locator('.surface-tools button').evaluateAll(a=>a.map(b=>b.getAttribute('aria-label'))),await page.locator('.aim-panel .surface-tools button').evaluateAll(a=>a.map(b=>b.getAttribute('aria-label'))));
 await dialog.getByRole('button',{name:'Edit on 3D instrument',exact:true}).click();await dialog.waitFor({state:'hidden'});
 const focus=page.locator('.focus-drum');if(await focus.getAttribute('aria-pressed')==='false')await focus.click();
 const canvas=page.locator('canvas');await canvas.scrollIntoViewIfNeeded();await page.waitForTimeout(150);
 await page.evaluate(()=>{window.draftPreviews=[];const node=window.testNode,request=node.editorRequest.bind(node);node.editorRequest=(kind,data)=>{if(kind==='state'&&data?.key==='executionPreview')window.draftPreviews.push(data.value);return request(kind,data);};for(let c=0;c<16;c++)node.scheduleEvents({type:'wam-midi',data:{bytes:[0xb0|c,120,0]}});});
 await page.waitForTimeout(150);await page.evaluate(()=>window.audioPeak=0);
 if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'madera-draft-scene.png'),fullPage:true});}
 // Thin rods occupy a small fraction of the stage. Search the visible canvas
 // in display pixels, accepting only a depth-tested native draft hit.
 const visible=await page.locator('.stage-canvas').boundingBox();let hit=false;
 for(let y=visible.y+45;y<visible.y+visible.height-10&&!hit;y+=12)for(let x=visible.x+10;x<visible.x+visible.width-10&&!hit;x+=12){
  await page.mouse.click(x,y);hit=await page.evaluate(()=>window.draftPreviews.length>0);
 }
 assert(hit,'A visible execution 3D wood surface emits the edited draft');
 await page.waitForFunction(()=>window.audioPeak>1e-6,null,{timeout:3000});
 const played=(await page.evaluate(()=>window.draftPreviews.at(-1))).split(' ').map(Number);assert.equal(played[0],1);assert.equal(played[2+10],43);
 assert.deepEqual(await page.evaluate(()=>window.testNode.getState()),saved);
 await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await dialog.waitFor();assert.equal(await angle.inputValue(),'43');
 await dialog.getByRole('button',{name:'Audition draft',exact:true}).click();assert.deepEqual(await page.evaluate(()=>window.testNode.getState()),saved);
 await dialog.getByRole('button',{name:'Cancel',exact:true}).click();await key.click({modifiers:['Control']});assert.notEqual(await angle.inputValue(),'43');
 await angle.fill('43');await angle.press('Enter');await dialog.getByRole('button',{name:'Save shared profile',exact:true}).click();await dialog.waitFor({state:'hidden'});await key.click({modifiers:['Control']});assert.equal(await angle.inputValue(),'43');await dialog.getByRole('button',{name:'Cancel',exact:true}).click();const committed=await page.evaluate(()=>window.testNode.getState());await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.evaluate(s=>window.testNode.setState(s),committed);await key.scrollIntoViewIfNeeded();await key.click({modifiers:['Control']});assert.equal(await angle.inputValue(),'43');await dialog.getByRole('button',{name:'Cancel',exact:true}).click();
 // Hold a real touch on a piano key and keep the dialog usable in both orientations.
 await page.setViewportSize({width:390,height:844});await key.scrollIntoViewIfNeeded();const box=await key.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:box.x+box.width/2,y:box.y+box.height*.75,id:1}]});await page.waitForTimeout(650);await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await dialog.waitFor();
 for(const size of [{width:390,height:844},{width:844,height:390}]){await page.setViewportSize(size);await page.waitForTimeout(120);assert(await dialog.evaluate(el=>el.scrollWidth<=el.clientWidth+1));const d=await dialog.boundingBox();assert(d.x>=-1&&d.x+d.width<=size.width+1&&d.y>=-1&&d.y+d.height<=size.height+1);assert(await dialog.getByRole('button',{name:'Cancel',exact:true}).isVisible());if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`madera-execution-${size.width}.png`)});}}
 await dialog.getByRole('button',{name:'Cancel',exact:true}).click();assert.deepEqual(errors,[]);console.log('Madera panels, graphs, search, draft/save/cancel and touch portrait/landscape passed');
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});

