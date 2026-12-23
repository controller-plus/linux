import {proveStudio} from './studio-phone.mjs';
import {proveDeck} from './deck-proof.mjs';
import {usageReceiver,proveUsage,proveSilence} from './usage-proof.mjs';
// Real system input is permitted only on the disposable GitHub-hosted runners.
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import {spawn} from 'node:child_process';
import {WebSocket} from 'ws';
import {localIdentity} from '../../runtime/identity.mjs';
import {installXboxDriver, XBOX_DRIVER_FILE} from '../../runtime/windows-driver.mjs';

assert.equal(process.env.GITHUB_ACTIONS,'true','This test posts real input; run it only on GitHub hosted machines.');
assert(['linux','win32'].includes(process.platform));
const windows=process.platform==='win32', extension=windows?'.exe':'', target=process.env.CONTROLLER_PLUS_TEST_TARGET||(windows?'win-x64':'linux-'+process.arch);
const root=path.resolve('build/real-machine');await fs.mkdir(root,{recursive:true});
const summary={platform:process.platform,checks:[],defects:[]}, children=new Set(), sockets=new Set();
const pause=ms=>new Promise(r=>setTimeout(r,ms));
async function until(fn,label,timeout=10000){const end=Date.now()+timeout;while(Date.now()<end){if(await fn())return;await pause(20);}throw Error('Timed out: '+label);}
function pass(label){console.log('PASS '+label);summary.checks.push(label);}
function child(file,args=[],options={}){const c=spawn(file,args,{stdio:['pipe','pipe','pipe'],windowsHide:true,...options});children.add(c);c.on('error',e=>{c.failure=e.message;});c.on('close',()=>children.delete(c));return c;}
function lines(stream,handle){let buffer='';stream.on('data',chunk=>{buffer+=chunk;for(let i;(i=buffer.indexOf('\n'))>=0;){const line=buffer.slice(0,i).trim();buffer=buffer.slice(i+1);if(line)handle(line);}});}
function json(c,handle){lines(c.stdout,line=>{try{handle(JSON.parse(line));}catch(error){if(error instanceof SyntaxError)console.log('Non-JSON helper output');else throw error;}});}
async function stop(c){if(!c||c.exitCode!==null)return;c.stdin.end();await Promise.race([new Promise(r=>c.once('close',r)),pause(1200)]);if(c.exitCode===null)c.kill();}
const observer=child(path.resolve('build/native-observer'+extension)), observed=[];
json(observer,f=>{observed.push(f);void fs.appendFile(path.join(root,'native-events.jsonl'),JSON.stringify(f)+'\n');});
lines(observer.stderr,line=>console.log('Observer: '+line));
const keyEvent=(records,code,down,extended)=>records.some(f=>windows?f.type==='key'&&f.vk===code&&f.down===down&&(extended===undefined||f.extended===extended):f.type==='evdev'&&f.eventType===1&&f.code===code&&f.value===(down?1:0));
const keyHeld=(records,code)=>windows?records.some(f=>f.type==='async-key'&&f.vk===code&&f.down):keyEvent(records,code,true);
async function focus(){const start=observed.length;observer.stdin.write('clear\n');await until(()=>observed.slice(start).some(f=>f.type==='cleared'),'focused text receiver');await pause(100);}
async function helper(){const frames=[],c=child(path.resolve('build/package/'+target+'/controller-input-helper'+extension));json(c,f=>{frames.push(f);void fs.appendFile(path.join(root,'helper.jsonl'),JSON.stringify(f)+'\n');});lines(c.stderr,line=>console.log('Helper: '+line));await until(()=>frames.some(f=>f.type==='capabilities'),'helper probe');return {c,frames,send:f=>c.stdin.write(JSON.stringify(f)+'\n')};}
let usage;
const version=JSON.parse(await fs.readFile('package.json','utf8')).version;
const fakeBin=path.join(root,'fake-bin'),openLog=path.join(root,'xdg-open.log');
await fs.mkdir(fakeBin,{recursive:true});await fs.writeFile(path.join(fakeBin,'xdg-open'),'#!/bin/sh\nprintf \'%s\\n\' "$@" >> "$CONTROLLER_PLUS_TEST_OPEN_LOG"\n',{mode:0o755});
// x11:false starts the app as a Wayland-only or console session would: with no X display at all.
async function app(phase,{x11=true}={}){
 const state=await fs.mkdtemp(path.join(os.tmpdir(),'controller-real-'));
 // Usage data goes to this run's own receiver, never to controller.plus.
 const env={...usage.env(process.env),CONTROLLER_PLUS_STATE_DIR:state,CONTROLLER_PLUS_PORT:'49800',CONTROLLER_PLUS_TLS_PORT:'49801',CONTROLLER_PLUS_REMOTE:'0',CONTROLLER_PLUS_NO_PAIRINGS:'1'};
 if(!x11)for(const name of ['DISPLAY','XAUTHORITY','WAYLAND_DISPLAY'])delete env[name];
 // The runner has no file manager: this xdg-open only records what the deck asked it to open.
 env.PATH=fakeBin+path.delimiter+env.PATH;env.CONTROLLER_PLUS_TEST_OPEN_LOG=openLog;
 const c=child(path.resolve('dist/'+target+'/controller-plus'+extension),['--headless','--json'],{env});
 let ready;json(c,f=>{if(f.type==='ready')ready=f;else if(f.type==='error')console.log('App error: '+f.code);});
 lines(c.stderr,line=>{void fs.appendFile(path.join(root,'app-stderr.log'),line+'\n');});
 await until(()=>ready||c.failure||c.exitCode!==null,'packaged app start',20000);assert(ready,'Packaged app exited before ready: '+(c.failure||c.exitCode));
 const owner=new URL(ready.ownerURL),token=new URLSearchParams(owner.hash.slice(1)).get('token');assert(token,'owner token');
 const base='http://127.0.0.1:49800',headers={Authorization:'Bearer '+token,'Content-Type':'application/json'};
 const status=async()=>{const r=await fetch(base+'/api/status',{headers});assert.equal(r.status,200);return r.json();};
 const action=async body=>{const r=await fetch(base+'/api/action',{method:'POST',headers,body:JSON.stringify(body)});assert.equal(r.status,200,'Owner action '+body.action+' HTTP '+r.status);return r.json();};
 const page=await fetch(base+'/desktop');assert.equal(page.status,200);assert.match(await page.text(),/Controller\+/);pass(phase+': packaged app serves studio');
 await until(async()=>!!(await status()).backend.os,'packaged helper capabilities');const backend=(await status()).backend;
 console.log(phase+' probe '+JSON.stringify(backend));await fs.writeFile(path.join(root,phase+'-probe.json'),JSON.stringify(backend,null,2));
 const identity=await localIdentity(state);
 // An app-protocol phone on the encrypted local connection (the deck needs one). A phone the
 // computer stopped hearing from (it drops one after 5 s of silence) can be replaced by a new one.
 const a={c,state,status,action,frames:[],id:null,input:()=>{},event:()=>{},backend,ownerURL:ready.ownerURL.replace('localhost','127.0.0.1'),headers,base};
 let ws;
 a.connect=async(name='Hosted fixture phone')=>{
  const join=new URL((await status()).joinURL),params=new URLSearchParams(join.hash.slice(1)),frames=[];
  ws=new WebSocket('wss://127.0.0.1:49801/ws',{ca:identity.cert});sockets.add(ws);const socket=ws;
  ws.on('error',()=>{});ws.on('message',raw=>{let f;try{f=JSON.parse(raw);}catch{return;}frames.push(f);if(f.type==='ping')socket.send(JSON.stringify({v:1,type:'pong',at:f.at}));});
  await new Promise((r,j)=>{ws.once('open',r);ws.once('error',j);});
  ws.send(JSON.stringify({v:1,type:'hello',role:'player',room:params.get('room')||join.pathname.split('/').at(-1),token:params.get('token'),name,app:{platform:'ios',version:'1.11.0'},features:['surface-quick','surface-keyboard-live']}));
  await until(()=>frames.some(f=>f.type==='welcome'),'phone welcome');const id=frames.find(f=>f.type==='welcome').playerId;let seq=0;
  await action({action:'let-in',playerId:id});
  Object.assign(a,{frames,id,input:(ids=[],axes=[0,0,0,0])=>socket.send(JSON.stringify({v:1,type:'input',seq:++seq,axes,buttons:Array.from({length:16},(_,i)=>ids.includes(i)?1:0)})),event:(event,payload)=>socket.send(JSON.stringify({v:1,type:'event',event,payload}))});
  return a;
 };
 a.connected=async()=>ws?.readyState===1&&(await status()).room.players.some(p=>p.id===a.id&&p.connected!==false);
 a.close=async()=>{ws?.terminate();sockets.delete(ws);await stop(c);await fs.rm(state,{recursive:true,force:true});};
 await a.connect();
 return a;
}
async function controls(a,phase){
 if(windows&&!a.backend.gamepadAvailable){
  const player=(await a.status()).room.players.find(p=>p.id===a.id);assert.equal(player.profile.presetId,'gamepad');assert.equal(player.effectivePresetId,'arrows');
  let start=observed.length;a.input([0]);await until(()=>keyHeld(observed.slice(start),32),'automatic Arrows fallback Space');a.input();await pause(100);pass(phase+': missing driver automatically sends mapped Space');
 }
 await a.action({action:'mode',playerId:a.id,presetId:'arrows'});await until(async()=>(await a.status()).backend.systemEnabled,'system permission');await pause(300);
 let start=observed.length;a.input([0]);await until(()=>keyHeld(observed.slice(start),windows?32:57),'mapped Space press');a.input();await until(()=>keyEvent(observed.slice(start),windows?32:57,false),'mapped Space release');pass(phase+': phone Keys and mouse presses and releases Space');
 await a.action({action:'controller',playerId:a.id,kind:'trackpad'});await pause(150);start=observed.length;a.event('trackpad-touch',{fingers:1});a.event('pointer',{dx:37,dy:19});
 await until(()=>observed.slice(start).some(f=>windows?f.type==='pointer':f.type==='evdev'&&f.eventType===2&&f.code===0&&f.value===37),'trackpad pointer movement');a.event('trackpad-touch',{fingers:0});pass(phase+': phone trackpad moves native pointer');
 // 21 steps of 8 finger points, down and to the right: 4.2 notches, 40 points each. The page follows the finger.
 start=observed.length;a.event('trackpad-touch',{fingers:2});for(let i=0;i<21;i++){a.event('scroll',{dx:8*1.7/3,dy:8*1.7/3});await pause(8);}a.event('trackpad-touch',{fingers:0});
 const turned=sideways=>observed.slice(start).reduce((sum,f)=>sum+(windows?f.type==='wheel'&&f.horizontal===sideways?f.delta/120:0:f.type==='evdev'&&f.eventType===2&&f.code===(sideways?6:8)?f.value:0),0);
 const swiped=()=>Math.abs(turned(false)-4)<=.25&&Math.abs(turned(true)+4)<=.25;
 await until(swiped,'a swipe turns the wheel by its length');await pause(300);assert(swiped(),'the wheel turned '+turned(false)+' up and '+turned(true)+' sideways');pass(phase+': a two-finger swipe scrolls by its length, up and sideways');
 await a.action({action:'controller',playerId:a.id,kind:'keyboard'});await until(()=>a.frames.some(f=>f.type==='view'&&f.view?.surface?.id==='desktop/keyboard'),'keyboard surface');await focus();start=observed.length;
 a.event('keyboard-input',{deleteBefore:0,text:'real'});a.event('keyboard-input',{deleteBefore:0,text:' phone'});
 await until(()=>observed.slice(start).some(f=>f.type==='text'&&f.value==='real phone'),'two queued live typing edits arrive');pass(phase+': two queued live typing edits reach focused OS window');
 start=observed.length;a.event('keyboard-input',{deleteBefore:1,text:windows?'!':''});
 await until(()=>windows?observed.slice(start).some(f=>f.type==='text'&&f.value==='real phon!'):keyEvent(observed.slice(start),14,true),'atomic edit deletion');
 start=observed.length;a.event('trackpad-key',{key:'enter'});await until(()=>keyEvent(observed.slice(start),windows?13:28,true),'typing utility Enter after edit acknowledgement');pass(phase+': atomic deletion and acknowledged utility tap');
}
async function gamepad(a,phase){
 assert.equal(a.backend.gamepadAvailable,true,'Native gamepad backend is unavailable');
 await a.action({action:'controller',playerId:a.id,kind:'gamepad'});await a.action({action:'mode',playerId:a.id,presetId:'gamepad'});a.input();
 if(!windows){await until(()=>observed.some(f=>f.type==='device'&&f.name==='Controller+ Gamepad 1'),'uinput gamepad device');const caps=observed.filter(f=>f.type==='device'&&f.name==='Controller+ Gamepad 1').at(-1);assert.deepEqual(caps.keys,[304,305,307,308,310,311,312,313,314,315,317,318]);assert.deepEqual(caps.axes.map(x=>x.code),[0,1,2,3,4,5,16,17]);assert(caps.axes.some(x=>x.code===0&&x.min===-32767&&x.max===32767));}
 await pause(300);const start=observed.length;let alive=true;const timer=setInterval(()=>{if(alive)a.input([0],[.75,-.5,0,0]);},80);try{
  await until(()=>observed.slice(start).some(f=>windows?f.type==='xinput'&&(f.buttons&0x1000)&&f.lx>20000:f.type==='evdev'&&f.name==='Controller+ Gamepad 1'&&f.eventType===1&&f.code===304&&f.value===1),'native gamepad button');
  if(!windows)await until(()=>observed.slice(start).some(f=>f.type==='evdev'&&f.name==='Controller+ Gamepad 1'&&f.eventType===3&&f.code===0&&f.value>20000),'native gamepad stick');
 }finally{alive=false;clearInterval(timer);a.input();}
 pass(phase+': native gamepad enumerates with expected controls and reports button and stick');
}
async function extendedKeys(){
 const h=await helper();try{
  const caps=h.frames.find(f=>f.type==='capabilities');console.log('standalone probe '+JSON.stringify(caps));
  const names=['Delete','Home','End','PageUp','PageDown','MetaLeft','MetaRight','Backslash','CapsLock',...Array.from({length:10},(_,i)=>'Numpad'+i),'NumpadDecimal','NumpadMultiply','NumpadAdd','NumpadSubtract','NumpadDivide','NumpadEnter',...(windows?[]:['NumpadEqual']),'NumLock'];
  const linux=[111,102,107,104,109,125,126,43,58,82,79,80,81,75,76,77,71,72,73,83,55,78,74,98,96,117,69];
  const win=[46,36,35,33,34,91,92,220,20,96,97,98,99,100,101,102,103,104,105,110,106,107,109,111,13,144];
  for(const name of names)assert(caps.supportedKeys.includes(name),'probe key '+name);
  h.send({type:'system-permission',enabled:true});await until(()=>h.frames.some(f=>f.type==='system-permission'&&f.enabled),'standalone permission');await pause(500);
  for(let i=0;i<names.length;i++){
   const start=observed.length;h.send({type:'system',action:'key',key:names[i],down:true});await pause(55);h.send({type:'system',action:'key',key:names[i],down:false});
   const ext=windows&&['Delete','Home','End','PageUp','PageDown','MetaLeft','MetaRight','NumpadDivide','NumpadEnter','NumLock'].includes(names[i]);
   await until(()=>keyEvent(observed.slice(start),windows?win[i]:linux[i],true,windows?ext:undefined)&&keyEvent(observed.slice(start),windows?win[i]:linux[i],false,windows?ext:undefined),'native key '+names[i]);
  }
  pass('all advertised extra keys emit native press and release events');
  const hotkeyStart=observed.length;h.send({type:'system',action:'hotkey',keys:['MetaRight','KeyQ']});
  await until(()=>keyEvent(observed.slice(hotkeyStart),windows?92:126,true,windows?true:undefined)&&keyEvent(observed.slice(hotkeyStart),windows?81:16,true)&&keyEvent(observed.slice(hotkeyStart),windows?92:126,false,windows?true:undefined),'right Meta hotkey');pass('right Meta acts as a modifier in native hotkeys');
  let start=observed.length;h.send({type:'system',action:'key',key:'Enter',down:true});h.send({type:'system',action:'key',key:'NumpadEnter',down:true});h.send({type:'system',action:'key',key:'NumpadEnter',down:false});await pause(80);h.send({type:'system',action:'release'});
  await until(()=>keyEvent(observed.slice(start),windows?13:28,false,windows?false:undefined),'main Enter remains held until release');pass('main Enter and keypad Enter have independent native holds');
  h.send({type:'system',action:'edit',delete:0,text:'',typingId:7001});h.send({type:'system',action:'tap',key:'Tab',typingId:7002});
  await until(()=>h.frames.some(f=>f.type==='typing-ack'&&f.typingId===7002),'typing acknowledgement');assert.deepEqual(h.frames.filter(f=>f.type==='typing-ack').map(f=>f.typingId),[7001,7002]);pass('helper acknowledges edit and tap in execution order');
 }finally{await stop(h.c);}
}
async function driver(){
 const installer=path.resolve('third-party/vigembus',XBOX_DRIVER_FILE),log=path.join(root,'driver-install.log');
 // Use the app's extraction/integrity path and signed installer. Only its UI is
 // suppressed for CI; RunAs, waiting and accepted restart codes match the app.
 const script=`$ErrorActionPreference='Stop'; try { $s=Get-AuthenticodeSignature $env:CONTROLLER_PLUS_DRIVER_INSTALLER; Write-Output ('Authenticode='+$s.Status); if($s.Status -ne 'Valid'){exit 2}; $p=Start-Process -FilePath $env:CONTROLLER_PLUS_DRIVER_INSTALLER -Verb RunAs -ArgumentList @('/quiet','/norestart','/log', $env:CONTROLLER_PLUS_CI_DRIVER_LOG) -Wait -PassThru; Write-Output ('InstallerExitCode='+$p.ExitCode); exit $p.ExitCode } catch { Write-Output $_.Exception.Message; exit 1 }`;
 try{const result=await installXboxDriver({asset:()=>fs.readFile(installer),spawnProcess:(file,args,options)=>{const c=child(file,['-NoProfile','-NonInteractive','-EncodedCommand',Buffer.from(script,'utf16le').toString('base64')],{...options,stdio:['pipe','pipe','pipe'],env:{...options.env,CONTROLLER_PLUS_CI_DRIVER_LOG:log}});lines(c.stdout,line=>{console.log(line);void fs.appendFile(path.join(root,'driver-launch.log'),line+'\n');});lines(c.stderr,line=>{console.log(line);void fs.appendFile(path.join(root,'driver-launch.log'),line+'\n');});const timer=setTimeout(()=>c.kill(),180000);c.once('close',()=>clearTimeout(timer));return c;}});summary.driver={installed:true,...result};pass('official bundled ViGEmBus installer finishes');}
 catch(error){summary.driver={installed:false,error:error.message};summary.defects.push('ViGEmBus installer: '+error.message);console.log('DRIVER DEFECT '+error.message);}
}
try{
 await until(()=>observed.some(f=>f.type==='ready'),'native observer ready');
 usage=await usageReceiver(49890);
 const test=child(path.resolve('dist/'+target+'/controller-plus'+extension),['--self-test']);let self='';test.stdout.on('data',c=>self+=c);const code=await new Promise(r=>test.once('close',r));assert.equal(code,0);assert.equal(JSON.parse(self.trim()).ok,true);await fs.writeFile(path.join(root,'self-test.json'),self);pass('built app embedded assets and helper self-test');
 const a=await app(windows?'before-driver':'linux');try{
  await controls(a,windows?'before-driver':'linux');if(!windows||a.backend.gamepadAvailable)await gamepad(a,windows?'existing-driver':'linux');
  await proveSilence({a,receiver:usage,pass,label:'the app ran its controls, typing and gamepad'});
  await proveStudio({a,observed,root,pass,until,windows});
  await proveUsage({a,receiver:usage,root,pass,until,os:'linux',version,secrets:['SDK browser phone','Hosted fixture phone',a.headers.Authorization.slice(7),a.state]});
  // With X11: a window manager says which window is active (as every X11 desktop does), so the
  // Everyday deck's Browser page can follow a real Chrome window.
  const wm=child('openbox',['--sm-disable']);await new Promise(r=>setTimeout(r,1500));
  try{await proveDeck({a,observed,root,pass,until,windows,keyEvent,observer,focus,label:'deck-x11',keys:'all',follow:true,lock:true,x11:true,openLog});}finally{await stop(wm);wm.kill();}
 }finally{await a.close();}
 // Without X11: the same Home keys through uinput, and the studio saying what needs X11.
 const b=await app('linux-without-x11',{x11:false});try{
  assert.equal(b.backend.textInput,false,'no live typing without X11');
  await proveDeck({a:b,observed,root,pass,until,windows,keyEvent,observer,focus:null,label:'deck-without-x11',keys:'all',follow:true,lock:true,x11:false,openLog});
 }finally{await b.close();}
 if(windows){await driver();const b=await app('after-driver');try{if(b.backend.gamepadAvailable)await gamepad(b,'after-driver');else{summary.defects.push('ViGEmBus unavailable after installer: '+b.backend.vigemBus);await controls(b,'after-driver fallback');}}finally{await b.close();}}
 await extendedKeys();
 if(summary.defects.length)process.exitCode=1;
}catch(error){console.error(error.stack);summary.defects.push(error.message);process.exitCode=1;}
finally{for(const ws of sockets)ws.terminate();for(const c of [...children])await stop(c);await usage?.close();await fs.writeFile(path.join(root,'summary.json'),JSON.stringify(summary,null,2));console.log(JSON.stringify(summary,null,2));}
