'use strict';
const siteAssetBase=new URL('.',document.currentScript.src);
const $=s=>document.querySelector(s), $$=s=>[...document.querySelectorAll(s)];
const escapeText=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
function pluginName(p){const parts=p.nameParts||[p.name,''];return '<span class="plugin-name-base">'+escapeText(parts[0])+'</span><em class="plugin-name-accent">'+escapeText(parts[1])+'</em>';}
// Re-align a cold deep link after the asynchronous catalogue and fonts settle.
const initialSectionHash=location.hash;let initialAnchorInterrupted=false;
for(const eventName of ['wheel','touchstart','pointerdown','keydown'])addEventListener(eventName,()=>{initialAnchorInterrupted=true;},{once:true,passive:true});
function alignInitialSection(){if(!initialSectionHash||initialSectionHash==='#'||initialAnchorInterrupted||location.hash!==initialSectionHash)return;let target;try{target=document.getElementById(decodeURIComponent(initialSectionHash.slice(1)));}catch{return;}if(target)target.scrollIntoView({behavior:'instant',block:'start'});}
function settleInitialSection(){Promise.resolve(document.fonts?.ready).then(()=>requestAnimationFrame(alignInitialSection));}
let plugins=[],filter='All',activeAudio=null,activeButton=null,showAll=false;
const DEFAULT_TRACK_PLUGINS={kick:'Kickass',bass:'Subich',acid:'Skacid',space:'Tahini',fx:'Salat'};
const trackPlugins={...DEFAULT_TRACK_PLUGINS};
const dialog=$('#plugin-dialog');
const mediaIcon=playing=>'<svg class="media-icon" viewBox="0 0 24 24" aria-hidden="true">'+(playing?'<rect x="6" y="6" width="12" height="12" rx="1.7"/>':'<path d="m8 5 11 7-11 7z"/>')+'</svg>';
const expandIcon='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M9 4H4v5M15 4h5v5M9 20H4v-5M15 20h5v-5"/></svg>';
function setPreviewButton(button,playing){button.setAttribute('aria-pressed',String(playing));if(button.id==='detail-play')button.innerHTML=mediaIcon(playing)+'<span>'+(playing?'Stop':'Play')+' concept preview</span>';else{const icon=button.querySelector('.listen-bottom b');if(icon)icon.innerHTML=mediaIcon(playing);button.setAttribute('aria-label',(playing?'Stop':'Play')+' '+button.querySelector('.listen-bottom')?.textContent.trim());}}

function stopPreview(){if(activeAudio){activeAudio.pause();activeAudio.currentTime=0;}if(activeButton){setPreviewButton(activeButton,false);}activeAudio=null;activeButton=null;}
function playPreview(name,button){if(activeButton===button){stopPreview();return;}stopPreview();stopLoop();stopCompare();const audio=new Audio(new URL('../audio/'+name+'.wav',siteAssetBase).href);audio.volume=.65;activeAudio=audio;activeButton=button;audio.play().then(()=>{if(activeAudio!==audio){audio.pause();return;}setPreviewButton(button,true);$('#audio-status').textContent='Playing concept preview: '+name;}).catch(()=>{if(activeAudio!==audio)return;$('#audio-status').textContent='Audio could not play. Please try again.';stopPreview();});audio.onended=()=>{if(activeAudio===audio)stopPreview();};}
$$('[data-audio]').forEach(b=>{b.querySelector('.listen-bottom b').innerHTML=mediaIcon(false);setPreviewButton(b,false);b.onclick=()=>playPreview(b.dataset.audio,b);});
$$('.wave').forEach(w=>{w.innerHTML=Array.from({length:48},(_,i)=>`<i style="--h:${8+Math.abs(Math.sin(i*1.7)*25)}px;--d:${-i*.03}s"></i>`).join('');});
function render(){
 const groups={Bass:['Subich','SKAZI-Synth','Bully','TBON303','Skacid'],Acid:['Skacid','TBON303','SKAZI-Synth','STB33'],Space:['Skverb','Tahini','Skwide'],Movement:['Salat','Shaksuka','PitaPump','FilterFish','Skilter','MidiGod','Bamba','Skrazy']};
 const query=($('#search').value||'').toLowerCase().trim();
 const cards=$$('#catalog .tool');
 const matches=cards.filter(card=>{
  const folder=card.dataset.plugin, category=card.dataset.category;
  const categoryMatch=filter==='All'||filter==='New'&&card.dataset.new==='true'||category===filter||groups[filter]?.includes(folder);
  return categoryMatch&&(!query||card.dataset.search.includes(query));
 });
 const compact=matchMedia('(max-width: 900px)').matches;
 const limit=compact?6:8;
 const shown=!showAll&&filter==='All'&&!query?matches.slice(0,limit):matches;
 cards.forEach(card=>{card.hidden=true;});
 shown.forEach(card=>{card.hidden=false;});
 const more=$('#catalog-more');
 more.hidden=filter!=='All'||Boolean(query)||matches.length<=limit;
 more.setAttribute('aria-expanded',String(showAll));
 more.innerHTML=showAll?'Show fewer plugins <span aria-hidden="true">&uarr;</span>':'Show all '+cards.length+' plugins <span aria-hidden="true">&darr;</span>';
 $('#result-count').textContent=shown.length+' OF '+matches.length+' TOOLS / '+filter.toUpperCase();
 const empty=$('#catalog-empty');
 if(empty)empty.hidden=matches.length>0;
 const clear=$('#clear-filters');
 if(clear)clear.hidden=filter==='All'&&!query;
}
let lastPluginTrigger=null;
function formatDate(value){if(!value)return '';const date=new Date(value+'T00:00:00Z');return Number.isNaN(date.valueOf())?value:date.toLocaleDateString('en-GB',{day:'numeric',month:'short',year:'numeric',timeZone:'UTC'});}
function openPlugin(folder,trigger){
 const p=plugins.find(p=>p.folder===folder);if(!p)return;
 dialog.setAttribute('aria-label',p.name+' details');
 stopPreview();stopLoop();stopCompare();lastPluginTrigger=trigger||document.activeElement;
 const index=plugins.indexOf(p),prev=plugins[(index-1+plugins.length)%plugins.length],next=plugins[(index+1)%plugins.length];
 const image960=p.image.replace('-480','-960'),image480=p.image.replace('-960','-480');
 const version=p.version?'<span class="dialog-flag">v'+escapeText(p.version)+'</span>':'';
 const updated=''; const newFlag=p.isNew?'<span class="dialog-flag is-new">New</span>':'';
 const whatsNew=p.whatsNew?'<div class="dialog-whats-new"><p class="micro">WHAT\u2019S NEW</p><p>'+escapeText(p.whatsNew)+'</p><a class="text-link" href="whats-new/">See the full changelog \u2192</a></div>':'';
 $('#plugin-details').innerHTML='<img class="detail-image" src="'+image960+'" srcset="'+image480+' 480w, '+image960+' 960w" sizes="(max-width: 700px) 88vw, 760px" width="960" height="'+Math.round((p.imageHeight||345)*2)+'" alt="'+escapeText(p.name)+' interface" decoding="async"><span class="micro">'+escapeText(p.category)+' / '+escapeText(p.presets)+'</span><div class="dialog-flags">'+newFlag+version+updated+'</div><h2 id="plugin-title">'+pluginName(p)+'</h2><p>'+escapeText(p.description)+'</p>'+whatsNew+'<div class="tags">'+p.tags.map(t=>'<span>'+escapeText(t)+'</span>').join('')+'</div><div class="dialog-actions">'+(p.preview?'<button class="button media-action" id="detail-play" aria-pressed="false"><svg class="media-icon" viewBox="0 0 24 24" aria-hidden="true"><path d="m8 5 11 7-11 7z"/></svg><span>Play concept preview</span></button>':'')+'<a class="text-link" id="detail-download" href="#download">Included in the free bundle \u2193</a><a class="text-link" id="detail-page" href="plugins/'+p.folder.toLowerCase()+'/">Full plugin page \u2192</a></div><p class="note">Concept audio demonstrates the website experience; it is not recorded plugin output.</p><div class="dialog-nav"><button type="button" id="detail-prev" data-goto="'+prev.folder+'">\u2190 '+escapeText(prev.name)+'</button><button type="button" id="detail-next" data-goto="'+next.folder+'">'+escapeText(next.name)+' \u2192</button></div>';
 if(p.preview)$('#detail-play').onclick=()=>playPreview(p.preview,$('#detail-play'));
 $('#detail-download').onclick=()=>{stopPreview();dialog.close();};
 $('#detail-prev').onclick=()=>openPlugin(prev.folder,$('#detail-prev'));
 $('#detail-next').onclick=()=>openPlugin(next.folder,$('#detail-next'));
 dialog.showModal();
}
$('#close-dialog').onclick=()=>dialog.close();dialog.addEventListener('close',()=>{stopPreview();lastPluginTrigger?.focus({preventScroll:true});});dialog.addEventListener('click',e=>{if(e.target===dialog){const r=dialog.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)dialog.close();}});dialog.addEventListener('keydown',e=>{if(!dialog.open)return;const map={ArrowRight:'#detail-next',ArrowLeft:'#detail-prev'};if(!map[e.key]||e.target.matches('input,textarea,select'))return;e.preventDefault();$(map[e.key]).click();});
$$('[data-filter]').forEach(b=>b.onclick=()=>{filter=b.dataset.filter;showAll=false;$$('[data-filter]').forEach(x=>x.setAttribute('aria-pressed',String(x===b)));render();});
const clearFilters=$('#clear-filters');if(clearFilters)clearFilters.onclick=()=>{filter='All';showAll=false;$('#search').value='';$('#search-hint').hidden=true;$$('[data-filter]').forEach(x=>x.setAttribute('aria-pressed',String(x.dataset.filter==='All')));render();};const search=$('#search'),searchHint=$('#search-hint');
const englishSearch=/[^A-Za-z0-9 .&'’+_\-/]/g;
function cleanSearch(){const before=search.value,caret=search.selectionStart??before.length,clean=before.replace(englishSearch,''),nextCaret=before.slice(0,caret).replace(englishSearch,'').length;if(clean!==before){search.value=clean;search.setSelectionRange(nextCaret,nextCaret);searchHint.hidden=false;}else searchHint.hidden=true;render();}
search.addEventListener('compositionend',cleanSearch);
search.addEventListener('input',event=>{if(!event.isComposing)cleanSearch();});
search.addEventListener('paste',e=>{const pasted=e.clipboardData?.getData('text')||'';const clean=pasted.replace(englishSearch,'');if(clean===pasted)return;e.preventDefault();search.setRangeText(clean,search.selectionStart,search.selectionEnd,'end');searchHint.hidden=false;render();});
$$('#catalog .tool').forEach(button=>button.onclick=()=>openPlugin(button.dataset.plugin,button));
render();
fetch(new URL('plugins.json',siteAssetBase)).then(r=>{if(!r.ok)throw Error('catalog');return r.json();}).then(data=>{plugins=data.map(p=>({...p,image:new URL(p.image,siteAssetBase).href}));initTrackPluginControls();renderStudioRack(plugins);const featured=[['Subich','01 / FEEL THE LOW END','A focused foundation for your next bassline.'],['Skacid','02 / FOLLOW THE ACID','Accent, slide, and a sequence that keeps moving.'],['Tahini','03 / OPEN UP THE SPACE','Give a simple idea somewhere to go.']];$('#featured').innerHTML=featured.map(([folder,label,line])=>{const p=plugins.find(x=>x.folder===folder);return `<article class="feature"><button class="feature-image feature-open" data-plugin="${folder}" aria-haspopup="dialog" aria-controls="plugin-dialog"><img src="${p.image.replace('-480','-960')}" alt="${escapeText(p.name)} interface" loading="lazy"><span class="tool-open-icon" aria-hidden="true">${expandIcon}</span></button><div class="micro">${label}</div><h3>${pluginName(p)}</h3><p>${line}</p></article>`;}).join('');$$('#featured [data-plugin]').forEach(b=>b.onclick=()=>openPlugin(b.dataset.plugin));render();settleInitialSection();const deepPlugin=new URLSearchParams(location.search).get('plugin');if(deepPlugin&&plugins.some(p=>p.folder===deepPlugin))requestAnimationFrame(()=>openPlugin(deepPlugin));}).catch(()=>{const status=$('#result-count');if(status)status.textContent='The plugin details could not load. The full list is still available below.';const rack=$('#studio-plugin-rack');if(rack)rack.textContent='The plugin rack could not load. Refresh to try again.';render();});
// A synchronized, original browser synthesizer sketch. No plugin output claims.
const channelPanners={},trackSettings={},presetDrafts=new Map();
const channelGains={},channelAnalysers={},channelMeterBuffers={},meterSmoothing={};let playStart=0;let analyser=null;let ctx=null,master=null,timer=null,nextTime=0,step=0,running=false,starting=false,paused=false,pausing=false,runGeneration=0;const activeVoices=new Set();const layers={kick:true,bass:true,acid:false,space:false,fx:false};let beat=60/138;
const cells=Array.from({length:16},()=>{const x=document.createElement('i');$('.sequencer').append(x);return x;});
let studioEngine=null,currentSession='roll',pendingSession=null,pendingTempo=null,scheduledLayerTime=0;
const studioControls={drive:28,tone:54,space:32,master:65};
function setupAudio(){
 if(!ctx){ctx=new AudioContext();master=ctx.createGain();master.gain.value=studioControls.master/100;analyser=SkaziStudio.mastering(ctx,master,ctx.destination);
  for(const key of Object.keys(layers)){const gain=ctx.createGain();gain.gain.value=layers[key]?channelLevels[key]**2:0;const meter=ctx.createAnalyser();meter.fftSize=256;const pan=ctx.createStereoPanner();pan.pan.value=(trackSettings[key]?.pan??0)/100;gain.connect(meter).connect(pan).connect(master);channelPanners[key]=pan;channelGains[key]=gain;channelAnalysers[key]=meter;channelMeterBuffers[key]=new Float32Array(256);meterSmoothing[key]=0;}
  studioEngine=SkaziStudio.create(ctx,channelGains,activeVoices,studioControls,trackSettings,trackPlugins);$('#engine-rate').textContent=(ctx.sampleRate/1000).toFixed(1)+' kHz';
 }return Promise.all([ctx.resume(),SkaziStudio.loadVoices(ctx)]);
}
function schedule(){
 while(nextTime<ctx.currentTime+.1){
  const s=step,t=nextTime,generation=runGeneration;
  if(s===0){if(pendingSession){const name=pendingSession;pendingSession=null;applySession(name,t);}if(pendingTempo!==null){applyTempo(pendingTempo,t);pendingTempo=null;}if(buildBusy)advanceBuild(t);}
  const bar=Math.floor(Math.max(0,(t-playStart)/(beat*4))+.00001)%(SkaziStudio.barsFor?.(currentSession)??4);
  for(const event of SkaziStudio.plan(currentSession,bar,s,patterns,layers,noteEdits))studioEngine.play(event,t,beat,s);
  const delay=Math.max(0,(t-ctx.currentTime)*1000);setTimeout(()=>{if(running&&generation===runGeneration){cells.forEach((c,i)=>c.classList.toggle('active',i===s));updateDAWStep(s);setDAWPosition(bar+1,s+1);}},delay);
  step=(step+1)%16;nextTime+=beat/4;
 }
}
function setDAWPosition(bar,positionStep){const a=String(bar).padStart(2,'0'),b=String(positionStep).padStart(2,'0'),value=a+' : '+b;if($('#daw-position').textContent===value)return;$('#daw-position').textContent=value;$('#daw-bar').textContent=a;$('#daw-step').textContent=b;}
function setTransport(mode){
 const button=$('#transport'),label=mode==='pause'?'Pause':mode==='resume'?'Resume':mode==='retry'?'Retry audio':'Play';
 const icon=mode==='pause'?'<rect x="6" y="5" width="4" height="14" rx="1.2"/><rect x="14" y="5" width="4" height="14" rx="1.2"/>':'<path d="m8 5 11 7-11 7z"/>';
 button.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true">'+icon+'</svg><span class="control-label">'+label+'</span>';
 button.setAttribute('aria-label',label);button.setAttribute('aria-pressed',String(mode==='pause'));
 const idle=mode==='play'||mode==='retry',stop=$('#reset-session');
 $('.transport-actions').setAttribute('data-transport-state',idle?'ready':mode==='pause'?'playing':'paused');
 stop.hidden=idle;stop.inert=idle;stop.disabled=idle;stop.tabIndex=idle?-1:0;stop.setAttribute('aria-hidden',String(idle));
}
async function startLoop(){
 if(running||starting||pausing)return false;
 const resume=paused;starting=true;const generation=++runGeneration;
 stopPreview();stopCompare();$('#transport').setAttribute('aria-busy','true');if(!globalThis.SkaziNativeVoices?.ready()){$('#drop-status').textContent='Loading original plugin voices…';$('#transport .control-label').textContent='Loading…';}
 try{
  await setupAudio();if(generation!==runGeneration||document.hidden)return false;
  master.gain.cancelScheduledValues(ctx.currentTime);master.gain.setValueAtTime(studioControls.master/100,ctx.currentTime);
  running=true;paused=false;$('#engine-state').textContent='ENGINE RUNNING';
  if(!resume){playStart=ctx.currentTime+.05;step=0;nextTime=playStart;}
  document.dispatchEvent(new Event('studio-audio-started'));
  schedule();timer=setInterval(schedule,25);$('#session-state').textContent='PLAYING';$('#lab').classList.add('is-playing');$('#lab').classList.remove('is-paused');
  setTransport('pause');$('#drop-status').textContent=resume?'Resumed. Keep shaping your sound.':'Native KICKASS · SUBICH · SKACID voices ready.';return true;
 }catch{if(generation===runGeneration){setTransport('retry');$('#drop-status').textContent='Audio could not start. Press Retry audio to try again.';}return false;}
 finally{if(generation===runGeneration){starting=false;$('#transport').removeAttribute('aria-busy');}}
}
async function pauseLoop(){
 if(!running||pausing)return false;
 const generation=++runGeneration;running=false;paused=true;pausing=true;clearInterval(timer);timer=null;cancelBuild();
 $('#transport').disabled=true;$('#transport').setAttribute('aria-busy','true');
 try{
  await ctx.suspend();if(generation!==runGeneration)return false;
  $('#engine-state').textContent='ENGINE PAUSED';$('#session-state').textContent='PAUSED';$('#lab').classList.remove('is-playing');$('#lab').classList.add('is-paused');
  setTransport('resume');$('#drop-status').textContent='Paused. Resume continues here; Stop returns to the beginning.';
  document.dispatchEvent(new Event('studio-audio-paused'));return true;
 }catch{stopLoop();return false;}
 finally{if(generation===runGeneration){pausing=false;$('#transport').disabled=false;$('#transport').removeAttribute('aria-busy');}}
}
function stopLoop(){
 ++runGeneration;starting=false;paused=false;pausing=false;$('#transport').disabled=false;$('#transport').removeAttribute('aria-busy');
 running=false;clearInterval(timer);timer=null;$('#engine-state').textContent='ENGINE STANDBY';cancelBuild();
 for(const voice of activeVoices){try{voice.stop();}catch{}}activeVoices.clear();studioEngine?.reset();pendingSession=null;pendingTempo=null;$$('[data-session]').forEach(b=>b.classList.remove('is-queued'));
 $('#session-state').textContent='READY TO PLAY';setDAWPosition(1,1);
 $$('.step-button').forEach(b=>b.classList.remove('current-step'));$$('[data-meter]').forEach(m=>m.style.setProperty('--meter-level','0%'));
 $('#lab').classList.remove('is-playing','is-paused');$('.rack-playhead').style.setProperty('--playhead','0');
 if(master){master.gain.cancelScheduledValues(ctx.currentTime);master.gain.setValueAtTime(.0001,ctx.currentTime);}
 cells.forEach(c=>c.classList.remove('active'));if(document.activeElement===$('#reset-session'))$('#transport').focus({preventScroll:true});setTransport('play');document.dispatchEvent(new Event('studio-audio-stopped'));
}
$('#transport').onclick=()=>running?pauseLoop():starting?stopLoop():startLoop();$$('[data-layer]').forEach(b=>b.onclick=()=>{const key=b.dataset.layer;layers[key]=!layers[key];b.setAttribute('aria-pressed',String(layers[key]));b.title=(layers[key]?'Mute ':'Enable ')+key;updateLayers();});
// A/B effect demonstration using the same source and a browser delay.
function stopCompare(){}
const dawHelp={'Ableton Live':'Open Settings → Plug-ins, enable VST3, and rescan. Find SKAZI in the browser under Plug-ins.','FL Studio':'Open Options → Manage plugins and run Find installed plugins. Add a SKAZI instrument or effect from the plugin list.','Logic Pro':'Find instruments under AU Instruments and effects under Audio FX. Use Plug-in Manager to check their status.','Cubase':'Open Studio → VST Plug-in Manager. Rescan if needed, then search for SKAZI in your instruments or effects.','Reaper':'Open Preferences → Plug-ins → VST and rescan. Search for SKAZI in the FX browser.','Bitwig Studio':'Check Settings → Locations → Plug-in Locations, then search for SKAZI in the browser.','Studio One':'Open the browser’s Instruments or Effects tab and search for SKAZI. Restart or rescan if newly installed plugins are missing.'};function selectDaw(name){$('#daw-help').textContent=dawHelp[name];$('#selected-daw').textContent='in '+name;$$('[data-daw]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.daw===name)));}$$('[data-daw]').forEach(b=>b.onclick=()=>selectDaw(b.dataset.daw));selectDaw('Ableton Live');
document.addEventListener('visibilitychange',()=>{if(document.hidden){stopPreview();stopLoop();stopCompare();}});

// Audio-driven visual stage and one-bar-at-a-time arrangement.
let buildTimers=[],buildBusy=false;
function updateLayers(){if(ctx){for(const key of Object.keys(layers)){channelGains[key]?.gain.setTargetAtTime(layers[key]?channelLevels[key]**2:0,Math.max(ctx.currentTime,scheduledLayerTime),.015);}} $('#session-layers').textContent=Object.keys(layers).filter(k=>layers[k]).join(' + ').toUpperCase()||'ALL CHANNELS MUTED';$$('[data-track]').forEach(row=>row.classList.toggle('track-muted',!layers[row.dataset.track])); }
function setBuildLabel(label){const button=$('#build-drop');button.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true"><path d="m12 3 2.6 6.4L21 12l-6.4 2.6L12 21l-2.6-6.4L3 12l6.4-2.6z"/></svg>';button.setAttribute('aria-label',label);button.title=label;if(label==='Building…')button.setAttribute('aria-busy','true');else button.removeAttribute('aria-busy');}
function cancelBuild(){buildTimers.forEach(clearTimeout);buildTimers=[];buildBusy=false;$('#build-drop').disabled=false;setBuildLabel('Build the drop');$('#drop-status').textContent='Add layers yourself, or let the energy build.';}
function setLayer(key,on){layers[key]=on;const b=document.querySelector('[data-layer="'+key+'"]');b.setAttribute('aria-pressed',String(on));b.title=(on?'Mute ':'Enable ')+key;updateLayers();}
let buildStage=-1;
function advanceBuild(time){
 scheduledLayerTime=time;buildStage++;const keys=['kick','bass','acid','space','fx'];keys.forEach((key,i)=>setLayer(key,i<=buildStage));
 $('#drop-status').textContent=['Kick first. Feel the pulse.','Bring in the rolling low end.','Let the acid through.','Open up the space.','Full groove. Make it yours.'][buildStage];
 scheduledLayerTime=0;if(buildStage===4){buildBusy=false;$('#build-drop').disabled=false;setBuildLabel('Build again');$('#session-state').textContent='FULL MIX';}
}
$('#build-drop').onclick=async()=>{if(buildBusy)return;cancelBuild();if(!running)await startLoop();if(!running)return;buildBusy=true;buildStage=-1;$('#build-drop').disabled=true;setBuildLabel('Building…');$('#drop-status').textContent='Build queued for the next bar.';};
const canvas=$('#sound-canvas'),paint=canvas.getContext('2d');let visualFrame=0,scopeVisible=false,lastVisualTime=0;
const scopeBins=new Uint8Array(1024),masterSamples=new Float32Array(2048);
const reducedMotion=matchMedia('(prefers-reduced-motion: reduce)');
const spectrumSmooth=new Float32Array(96),spectrumHold=new Float32Array(96);
function drawSpectrum(w,h,dpr){
 const left=34*dpr,right=w-10*dpr,top=12*dpr,bottom=h-23*dpr,plotW=right-left,plotH=bottom-top;
 paint.clearRect(0,0,w,h);if(plotW<=0||plotH<=0)return;
 paint.lineWidth=dpr;paint.strokeStyle='#ffffff12';paint.setLineDash([2*dpr,5*dpr]);
 for(let row=0;row<5;row++){const y=top+plotH*row/4;paint.beginPath();paint.moveTo(left,y);paint.lineTo(right,y);paint.stroke();}
 for(const hz of [30,250,2000,16000]){const x=left+Math.log(hz/30)/Math.log(16000/30)*plotW;paint.beginPath();paint.moveTo(x,top);paint.lineTo(x,bottom);paint.stroke();}paint.setLineDash([]);
 if(running&&analyser)analyser.getByteFrequencyData(scopeBins);else if(!paused){scopeBins.fill(0);spectrumSmooth.fill(0);spectrumHold.fill(0);}
 const points=[],held=[];
 for(let i=0;i<96;i++){
  const frequency=30*Math.pow(16000/30,i/95),index=ctx?Math.min(1022,Math.max(1,Math.round(frequency/(ctx.sampleRate/2048)))):1;
  const value=(scopeBins[index-1]+scopeBins[index]+scopeBins[index+1])/(3*255);
  if(!paused){spectrumSmooth[i]+=(value-spectrumSmooth[i])*(value > spectrumSmooth[i] ? .45 : .18);spectrumHold[i]=Math.max(spectrumSmooth[i],spectrumHold[i]-.008);}
  const x=left+i/95*plotW;points.push([x,bottom-spectrumSmooth[i]*plotH]);held.push([x,bottom-spectrumHold[i]*plotH]);
 }
 function curve(data){paint.moveTo(...data[0]);for(let i=1;i<data.length-1;i++){const next=data[i+1];paint.quadraticCurveTo(data[i][0],data[i][1],(data[i][0]+next[0])/2,(data[i][1]+next[1])/2);}paint.lineTo(...data[data.length-1]);}
 paint.beginPath();curve(points);paint.lineTo(right,bottom);paint.lineTo(left,bottom);paint.closePath();
 const gradient=paint.createLinearGradient(0,top,0,bottom);gradient.addColorStop(0,'#e5091490');gradient.addColorStop(.6,'#e5091438');gradient.addColorStop(1,'#e5091405');paint.fillStyle=gradient;paint.fill();
 if(running||paused){paint.beginPath();curve(held);paint.strokeStyle='#ffffff50';paint.lineWidth=dpr;paint.stroke();}
 paint.beginPath();curve(points);paint.strokeStyle=running||paused?'#e50914':'#ffffff20';paint.lineWidth=1.8*dpr;paint.lineJoin='round';paint.stroke();
}
function drawStage(timestamp=0){
 visualFrame=0;if(!scopeVisible||document.hidden)return;
 const interval=reducedMotion.matches||document.body.classList.contains('motion-paused')?140:32;
 if(timestamp-lastVisualTime<interval){visualFrame=requestAnimationFrame(drawStage);return;}lastVisualTime=timestamp;
 const rect=canvas.getBoundingClientRect(),dpr=Math.min(devicePixelRatio||1,2),w=Math.round(rect.width*dpr),h=Math.round(rect.height*dpr);
 if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;}drawSpectrum(w,h,dpr);
for(const key of Object.keys(layers)){let peak=0;if(running&&channelAnalysers[key]){const buf=channelMeterBuffers[key];channelAnalysers[key].getFloatTimeDomainData(buf);for(const sample of buf)peak=Math.max(peak,Math.abs(sample));}const target=peak>0?Math.max(0,(20*Math.log10(peak)+48)/48):0;meterSmoothing[key]=running?Math.max(target,(meterSmoothing[key]||0)*.83):0;document.querySelector('[data-meter="'+key+'"]').style.setProperty('--meter-level',Math.min(100,meterSmoothing[key]*100)+'%');}
if(running&&analyser){analyser.getFloatTimeDomainData(masterSamples);let peak=0;for(const sample of masterSamples)peak=Math.max(peak,Math.abs(sample));$('#master-peak').textContent='PEAK '+(peak>.0001?(20*Math.log10(peak)).toFixed(1):'−∞')+' dB';const elapsedBeats=Math.max(0,(ctx.currentTime-playStart)/beat);const phase=(elapsedBeats/16)%1;$('.rack-playhead').style.setProperty('--playhead',Math.max(0,phase));}else if(!paused){$('#master-peak').textContent='PEAK −∞ dB';}if(running&&!document.body.classList.contains('motion-paused'))visualFrame=requestAnimationFrame(drawStage);}
function requestStageDraw(){if(scopeVisible&&!visualFrame)visualFrame=requestAnimationFrame(drawStage);}
document.addEventListener('studio-audio-started',requestStageDraw);document.addEventListener('studio-audio-stopped',requestStageDraw);document.addEventListener('studio-audio-paused',requestStageDraw);document.addEventListener('visual-motion-change',requestStageDraw);addEventListener('resize',requestStageDraw);
const stageObserver=new IntersectionObserver(entries=>{scopeVisible=entries[0].isIntersecting;$('#lab').classList.toggle('studio-in-view',scopeVisible);if(scopeVisible&&!visualFrame)visualFrame=requestAnimationFrame(drawStage);else if(!scopeVisible){cancelAnimationFrame(visualFrame);visualFrame=0;}});stageObserver.observe($('#lab'));
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&scopeVisible&&!visualFrame)visualFrame=requestAnimationFrame(drawStage);});

$('#catalog-more').onclick=()=>{showAll=!showAll;render();if(!showAll)$('#catalog-more').scrollIntoView({block:'center',behavior:matchMedia('(prefers-reduced-motion: reduce)').matches?'instant':'smooth'});};
$('#mobile-menu').onclick=()=>{const open=$('#mobile-menu').getAttribute('aria-expanded')!=='true';$('#mobile-menu').setAttribute('aria-expanded',String(open));$('header').classList.toggle('menu-open',open);};
$$('#main-navigation a').forEach(a=>a.addEventListener('click',()=>{$('#mobile-menu').setAttribute('aria-expanded','false');$('header').classList.remove('menu-open');}));
document.addEventListener('keydown',e=>{if(e.key==='Escape'){if($('header').classList.contains('menu-open'))$('#mobile-menu').focus();$('#mobile-menu').setAttribute('aria-expanded','false');$('header').classList.remove('menu-open');}});

// A familiar channel rack with editable steps and real gain controls.
const barsOf=value=>Array.from({length:4},()=>value.slice());
let noteEdits=Object.fromEntries(Object.keys(layers).map(key=>[key,Array.from({length:4},()=>Array(16).fill(null))]));let sessionPatternDefaults={};let selectedBar=0;let applyingState=false;let draftTimer=null;let savedDraft=null;
const channelLevels={kick:.8,bass:.8,acid:.8,space:.8,fx:.8};
let patterns={kick:barsOf(Array.from({length:16},(_,s)=>s%4===0)),bass:barsOf(Array.from({length:16},(_,s)=>s%4!==0)),acid:barsOf(Array.from({length:16},(_,s)=>s%2===0)),space:barsOf(Array.from({length:16},(_,s)=>s%4===0)),fx:barsOf(Array.from({length:16},(_,s)=>s%2===1))};
$$('[data-pattern]').forEach(row=>{const key=row.dataset.pattern;patterns[key][0].forEach((on,i)=>{const b=document.createElement('button');b.className='step-button';b.type='button';b.dataset.step=String(i);b.setAttribute('aria-label',key+' step '+(i+1));b.setAttribute('aria-pressed',String(on));b.onclick=()=>{patterns[key][selectedBar][i]=!patterns[key][selectedBar][i];b.setAttribute('aria-pressed',String(patterns[key][selectedBar][i]));};row.append(b);});});
$$('[data-level]').forEach(input=>input.oninput=()=>{const key=input.dataset.level,value=Number(input.value)/100;channelLevels[key]=value;if(channelGains[key])channelGains[key].gain.setTargetAtTime(layers[key]?value**2:0,ctx.currentTime,.015);document.querySelector('[data-level-output="'+key+'"]').textContent=value>0?(40*Math.log10(value)).toFixed(1)+' dB':'−∞ dB';});
function updateDAWStep(s){$$('[data-pattern]').forEach(row=>{const key=row.dataset.pattern;[...row.children].forEach((b,i)=>b.classList.toggle('current-step',i===s));});}
$('#reset-session').onclick=()=>{stopLoop();step=0;$('#transport').focus({preventScroll:true});};
updateLayers();
function applySession(name,atTime){
  if(Object.keys(sessionPatternDefaults).length){
  presetDrafts.set(currentSession,structuredClone({patterns,noteEdits,layers,tempo:Math.round(60/beat)}));
 }
 scheduledLayerTime=atTime||0;cancelBuild();currentSession=name;
 const profile=SkaziStudio.profiles[name],draft=presetDrafts.get(name);
 const presets={roll:{active:['kick','bass','acid','space','fx'],steps:{kick:[0,4,8,12],bass:[1,2,3,5,6,7,9,10,11,13,14,15],acid:[0,3,6,8,10,11,14,15],space:[0,8],fx:[2,4,6,10,12,14,15]}},acid:{active:['kick','bass','acid','space','fx'],steps:{kick:[0,4,8,12],bass:[2,3,6,7,10,11,14,15],acid:[0,1,3,6,8,10,11,14],space:[0,8],fx:[2,4,6,10,12,14,15]}},minimal:{active:['kick','bass','space','fx'],steps:{kick:[0,4,8,12],bass:[3,6,10,14],acid:[2,6,10,14],space:[0,8],fx:[2,4,6,10,12,14]}}};
 const p=presets[name];$$('[data-session]').forEach(b=>{b.setAttribute('aria-pressed',String(b.dataset.session===name));b.classList.remove('is-queued');});
 sessionPatternDefaults=Object.fromEntries(Object.keys(layers).map(key=>[key,barsOf(Array.from({length:16},(_,i)=>p.steps[key].includes(i)))]));
 for(const key of Object.keys(layers)){
  setLayer(key,draft?.layers[key]??p.active.includes(key));
  patterns[key]=structuredClone(draft?.patterns[key]??sessionPatternDefaults[key]);
  noteEdits[key]=draft?structuredClone(draft.noteEdits[key]):Array.from({length:4},()=>Array(16).fill(null));
  const row=document.querySelector('[data-pattern="'+key+'"]');
  [...row.children].forEach((button,i)=>button.setAttribute('aria-pressed',String(patterns[key][selectedBar][i])));
 }
 const when=atTime??ctx?.currentTime??0;
 applyTempo(draft?.tempo??profile.tempo,when);
 const barCount=SkaziStudio.barsFor(name);
 $('#arrangement-length').textContent=barCount+' BARS / LOOP';
 $('#export-loop').title='Save '+barCount+' bars as stereo WAV';$('#export-midi').title='Save '+barCount+' bars as MIDI';
 $('#session-key').textContent=profile.key;
 $('#drop-status').textContent=profile.title+' loaded. Make it yours.';document.dispatchEvent(new Event('studio-session-changed'));scheduledLayerTime=0;
 updateHistoryUI();
}
function applyTempo(value,atTime=ctx?.currentTime||0){const elapsed=ctx?(atTime-playStart)/beat:0;beat=60/value;if(ctx&&(running||paused))playStart=atTime-elapsed*beat;studioEngine?.setBeat(beat,atTime);$('#studio-tempo').value=String(value);}
function queueStudioTempo(value){if(running||paused){pendingTempo=value;$('#drop-status').textContent=value+' BPM queued for the next bar.';}else applyTempo(value);}
function selectSession(name){if(name===currentSession){pendingSession=null;$$('[data-session]').forEach(b=>b.classList.remove('is-queued'));return;}if(running||paused){pendingSession=name;$$('[data-session]').forEach(b=>b.classList.toggle('is-queued',b.dataset.session===name));$('#drop-status').textContent=SkaziStudio.profiles[name].title+' queued for the next bar.';}else{pendingSession=null;applySession(name);}}
$$('[data-session]').forEach(b=>b.onclick=()=>selectSession(b.dataset.session));
$$('[data-shape]').forEach(input=>input.oninput=()=>{const key=input.dataset.shape,value=Number(input.value);studioControls[key]=value;input.nextElementSibling.value=value+'%';if(key==='master'&&master)master.gain.setTargetAtTime(value/100,ctx.currentTime,.025);else studioEngine?.set(key,value);});
$('#export-loop').onclick=async()=>{
 const button=$('#export-loop'),solo=$$('[data-solo][aria-pressed="true"]').map(b=>b.dataset.solo);button.disabled=true;button.setAttribute('aria-busy','true');$('#drop-status').textContent='Rendering '+SkaziStudio.barsFor(currentSession)+' bars…';
 try{const snapshot={session:currentSession,tempo:Math.round(60/beat),noteEdits:structuredClone(noteEdits),layers:Object.fromEntries(Object.entries(layers).map(([key,on])=>[key,on&&(!solo.length||solo.includes(key))])),patterns:structuredClone(patterns),levels:{...channelLevels},controls:{...studioControls},trackSettings:structuredClone(trackSettings)};
 const buffer=await SkaziStudio.renderLoop(snapshot),url=URL.createObjectURL(new Blob([SkaziStudio.wav(buffer)],{type:'audio/wav'})),link=document.createElement('a');link.href=url;link.download='skazi-studio-'+snapshot.session+'-'+snapshot.tempo+'bpm.wav';link.click();setTimeout(()=>URL.revokeObjectURL(url),60000);$('#drop-status').textContent='Loop saved · stereo WAV · 44.1 kHz · effects tail included.';
 }catch{ $('#drop-status').textContent='Loop could not be saved in this browser. Try again in a current browser.';}finally{button.disabled=false;button.removeAttribute('aria-busy');}
};
$('#export-midi').onclick=()=>{
 const solo=$$('[data-solo][aria-pressed="true"]').map(b=>b.dataset.solo);
 try{
  const snapshot={session:currentSession,tempo:Math.round(60/beat),noteEdits:structuredClone(noteEdits),layers:Object.fromEntries(Object.entries(layers).map(([key,on])=>[key,on&&(!solo.length||solo.includes(key))])),patterns:structuredClone(patterns)};
  const bytes=SkaziMidi.encode(snapshot),url=URL.createObjectURL(new Blob([bytes],{type:'audio/midi'})),link=document.createElement('a');link.href=url;link.download='skazi-studio-'+snapshot.session+'-'+snapshot.tempo+'bpm.mid';link.click();setTimeout(()=>URL.revokeObjectURL(url),60000);
  $('#drop-status').textContent='MIDI saved \u00b7 '+SkaziStudio.barsFor(snapshot.session)+' bars \u00b7 '+snapshot.tempo+' BPM.';
 }catch{ $('#drop-status').textContent='MIDI could not be saved. Try again.'; }
};
for(const [track,level] of Object.entries({kick:91,bass:85,acid:72,space:65,fx:78})){
 const control=document.querySelector('[data-level="'+track+'"]');
 control.value=String(level);control.dispatchEvent(new Event('input'));
}

// ---- Central session state, drafts, project files and undo/redo ----
const DRAFT_KEY='skazi-studio-draft-v1';
const studioHistory=new SkaziStudioState.StudioHistory(50);
const studioSelection={track:'bass',bar:0,panel:'pattern'};
let edited=false;
function currentSolo(){return window.SkazStudioSolo?Array.from(window.SkazStudioSolo):[];}
function snapshotState(){
 const result=SkaziStudioState.normalize({session:currentSession,tempo:Math.round(60/beat),patterns,noteEdits,layers,levels:channelLevels,controls:studioControls,trackSettings,trackPlugins,solo:currentSolo(),selected:studioSelection});
 return result.ok?result.state:null;
}
function historyLabel(input){return input.getAttribute('aria-label')||'Mix';}
function setHistoryStatus(message){const status=$('#studio-history-status');if(status)status.textContent=message;}
function updateHistoryUI(){
 const undo=$('#studio-undo'),redo=$('#studio-redo');
 if(undo)undo.disabled=!studioHistory.canUndo(currentSession);
 if(redo)redo.disabled=!studioHistory.canRedo(currentSession);
}
function markEdited(){edited=true;const flag=$('#studio-edited');if(flag)flag.hidden=false;}
function beginHistory(label){if(applyingState)return;const state=snapshotState();if(state)studioHistory.capture(currentSession,label||'Edit',state);}
function commitHistory(label){
 if(applyingState)return;
 const state=snapshotState();if(!state){updateHistoryUI();return;}
 if(studioHistory.commit(currentSession,state)){markEdited();saveDraftSoon();setHistoryStatus((label||'Edit')+' saved.');}
 updateHistoryUI();
}
function applyHistoryState(state){
 const result=SkaziStudioState.normalize(state);if(!result.ok)return;
 const next=result.state;applyingState=true;
 currentSession=next.session;
 patterns=next.patterns;
 noteEdits=next.noteEdits;
 for(const key of Object.keys(layers)){
  layers[key]=Boolean(next.layers[key]);
  channelLevels[key]=next.levels[key];
  if(next.trackSettings[key])trackSettings[key]={...next.trackSettings[key]};else delete trackSettings[key];
  const layerButton=document.querySelector('[data-layer="'+key+'"]');
  if(layerButton){layerButton.setAttribute('aria-pressed',String(layers[key]));layerButton.title=(layers[key]?'Mute ':'Enable ')+key;}
  const levelInput=document.querySelector('[data-level="'+key+'"]');
  if(levelInput){levelInput.value=String(Math.round(channelLevels[key]*100));const output=document.querySelector('[data-level-output="'+key+'"]');if(output)output.textContent=channelLevels[key]>0?(40*Math.log10(channelLevels[key])).toFixed(1)+' dB':'-∞ dB';levelInput.dispatchEvent(new Event('input',{bubbles:true}));}
  if(ctx&&channelGains[key])channelGains[key].gain.setTargetAtTime(layers[key]?channelLevels[key]**2:0,ctx.currentTime,.015);
 }
 Object.assign(studioControls,next.controls);
 Object.assign(trackPlugins,next.trackPlugins||DEFAULT_TRACK_PLUGINS);syncTrackPluginUI();
 if(master)master.gain.setTargetAtTime(studioControls.master/100,ctx?.currentTime||0,.02);
 for(const input of $$('[data-shape]')){const key=input.dataset.shape;if(studioControls[key]===undefined)continue;input.value=String(Math.round(studioControls[key]));if(input.nextElementSibling)input.nextElementSibling.value=Math.round(studioControls[key])+'%';if(key!=='master')studioEngine?.set(key,studioControls[key]);}
 beat=60/next.tempo;const tempoInput=$('#studio-tempo');if(tempoInput)tempoInput.value=String(next.tempo);studioEngine?.setBeat(beat,ctx?.currentTime||0);
 $$('[data-session]').forEach(button=>button.setAttribute('aria-pressed',String(button.dataset.session===currentSession)));
 const profile=SkaziStudio.profiles[currentSession];if(profile){const keyField=$('#session-key');if(keyField)keyField.textContent=profile.key;const lengthField=$('#arrangement-length');if(lengthField)lengthField.textContent=SkaziStudio.barsFor(currentSession)+' BARS / LOOP';const exportButton=$('#export-loop');if(exportButton)exportButton.title='Save '+SkaziStudio.barsFor(currentSession)+' bars as stereo WAV';const midiButton=$('#export-midi');if(midiButton)midiButton.title='Save '+SkaziStudio.barsFor(currentSession)+' bars as MIDI';}
 if(window.SkazStudioSolo){window.SkazStudioSolo.clear();for(const track of next.solo)window.SkazStudioSolo.add(track);window.SkazStudioApplySolo?.();}
 updateLayers();
 document.dispatchEvent(new CustomEvent('studio-state-applied',{detail:{state:next}}));
 applyingState=false;markEdited();
}
function undoHistory(){
 const entry=studioHistory.peekUndo(currentSession);
 if(!entry)return;
 const current=snapshotState();if(!current)return;
 studioHistory.undo(currentSession,current);
 applyHistoryState(entry.state);
 setHistoryStatus('Undid '+entry.label+'.');
 updateHistoryUI();saveDraftSoon();
}
function redoHistory(){
 const entry=studioHistory.peekRedo(currentSession);
 if(!entry)return;
 const current=snapshotState();if(!current)return;
 studioHistory.redo(currentSession,current);
 applyHistoryState(entry.state);
 setHistoryStatus('Redid '+entry.label+'.');
 updateHistoryUI();saveDraftSoon();
}
function saveDraft(){
 if(!edited)return;
 try{const state=snapshotState();if(!state)return;state.savedAt=new Date().toISOString();localStorage.setItem(DRAFT_KEY,JSON.stringify(state));}catch{setHistoryStatus('Draft could not be saved in this browser.');const status=$('#project-status');if(status)status.textContent='Draft could not be saved in this browser.';}
}
function saveDraftSoon(){clearTimeout(draftTimer);draftTimer=setTimeout(saveDraft,500);}
function formatDraftTime(iso){try{return new Date(iso).toLocaleTimeString([],{hour:'2-digit',minute:'2-digit'});}catch{return 'earlier';}}
function readDraft(){
 try{const raw=localStorage.getItem(DRAFT_KEY);if(!raw)return null;const result=SkaziStudioState.normalize(JSON.parse(raw));return result.ok?result.state:null;}catch{return null;}
}
function hideRestoreBanner(){const banner=$('#restore-banner');if(banner)banner.hidden=true;}
function showRestoreBanner(draft){
 savedDraft=draft;const banner=$('#restore-banner');if(!banner)return;
 const time=$('#restore-time');if(time)time.textContent=formatDraftTime(draft.savedAt);
 banner.hidden=false;
}
function restoreDraft(){
 if(!savedDraft)return;
 applyHistoryState(savedDraft);
 hideRestoreBanner();
 markEdited();
 setHistoryStatus('Restored session from '+formatDraftTime(savedDraft.savedAt)+'.');
 saveDraft();
}
function discardDraft(){
 try{localStorage.removeItem(DRAFT_KEY);}catch{}
 savedDraft=null;hideRestoreBanner();setHistoryStatus('Saved draft discarded.');
}
function saveProject(){
 const state=snapshotState();if(!state)return;
 const date=new Date();const stamp=date.getFullYear()+String(date.getMonth()+1).padStart(2,'0')+String(date.getDate()).padStart(2,'0');
 const blob=new Blob([SkaziStudioState.serialize(state)],{type:'application/json'});
 const link=document.createElement('a');link.href=URL.createObjectURL(blob);link.download='skazi-studio-'+state.session+'-'+stamp+'.json';link.click();
 setTimeout(()=>URL.revokeObjectURL(link.href),10000);
 const status=$('#project-status');if(status)status.textContent='Project saved: '+link.download;
}
let pendingProject=null;
async function openProject(file){
 const status=$('#project-status');
 try{
  if(file.size>5_000_000)throw new Error('This project file is too large.');
  const text=await file.text();
  const result=SkaziStudioState.parseProject(text);
  if(!result.ok){if(status)status.textContent=result.error;return;}
  const hasEdits=edited||$('#studio-edited')?.hidden===false;
  if(hasEdits&&!confirm('Replace the current session with this project?')){if(status)status.textContent='Import cancelled.';return;}
  beginHistory('Import project');
  applyHistoryState(result.state);
  commitHistory('Import project');
  if(status)status.textContent='Project opened: '+file.name;
 }catch(error){if(status)status.textContent=error.message||'This project could not be opened.';}
}
function selectBar(index){
 selectedBar=Math.max(0,Math.min(3,Number(index)||0));
 studioSelection.bar=selectedBar;
 document.dispatchEvent(new CustomEvent('studio-bar-selected',{detail:{bar:selectedBar}}));
}
const TRACK_SLOT_NAMES={kick:'Kick',bass:'Bass',acid:'Acid',space:'Space',fx:'Movement'};
function findPlugin(folder){return plugins.find(plugin=>plugin.folder===folder);}
function pluginLabel(folder){return findPlugin(folder)?.name||folder;}
function updateAssignLabel(){const button=$('#audition-assign');if(!button)return;const key=window.SkazStudioSelectedTrack?.()||'bass';button.textContent='Use on '+(TRACK_SLOT_NAMES[key]||key)+' track';}
function initTrackPluginControls(){
 for(const channel of $$('.device-channel[data-device]')){
  const key=channel.dataset.device;
  if(channel.querySelector('[data-track-plugin]'))continue;
  const info=channel.querySelector('h3')?.parentElement||channel;
  const label=document.createElement('label');label.className='device-instrument';
  const caption=document.createElement('span');caption.textContent='Instrument';
  const select=document.createElement('select');select.dataset.trackPlugin=key;select.setAttribute('aria-label','Plugin for '+key+' track');
  label.append(caption,select);info.append(label);
 }
 for(const row of $$('.arranger-track[data-track]')){
  const key=row.dataset.track,head=row.querySelector('.arranger-track-head');
  if(!head||head.querySelector('.track-quick-plugin'))continue;
  const select=document.createElement('select');select.className='track-quick-plugin';select.dataset.trackPlugin=key;select.setAttribute('aria-label','Plugin for '+key+' track');select.title='Switch plugin for '+key;
  head.append(select);head.classList.add('has-quick-plugin');
 }
 const options=plugins.map(plugin=>`<option value="${plugin.folder}">${escapeText(plugin.name)}</option>`).join('');
 for(const select of $$('[data-track-plugin]')){
  const key=select.dataset.trackPlugin;
  select.innerHTML=options;
  select.value=trackPlugins[key]||'';
  select.onchange=()=>assignTrackPlugin(key,select.value);
 }
 const currentSelect=$('#selected-track-plugin');
 if(currentSelect){currentSelect.innerHTML=options;currentSelect.onchange=()=>{const key=window.SkazStudioSelectedTrack?.()||'bass';assignTrackPlugin(key,currentSelect.value);};}
 syncTrackPluginUI();
}
function syncTrackPluginUI(){
 if(!plugins.length)return;
 for(const select of $$('[data-track-plugin]')){
  const key=select.dataset.trackPlugin,folder=trackPlugins[key],plugin=findPlugin(folder);if(!plugin)continue;
  if(select.value!==folder)select.value=folder;
  const channel=select.closest('.device-channel');
  if(channel){
   const image=channel.querySelector('.device-image img');if(image){image.src=plugin.image;image.alt=plugin.name+' interface';image.width=plugin.imageWidth||480;image.height=plugin.imageHeight||300;}
   const heading=channel.querySelector('h3');if(heading)heading.textContent=plugin.name;
   const open=channel.querySelector('.device-open');if(open){open.dataset.plugin=folder;open.setAttribute('aria-label','Open '+plugin.name+' plugin details');open.onclick=()=>openPlugin(folder,open);}
  }
  const row=document.querySelector('.arranger-track[data-track="'+key+'"] .select-track small');if(row)row.textContent=plugin.name;
  const level=document.querySelector('.studio-channel [data-level="'+key+'"]');const mixer=level?.closest('.studio-channel')?.querySelector('small');if(mixer)mixer.textContent=plugin.name;
 }
 const currentSelect=$('#selected-track-plugin');if(currentSelect){const key=window.SkazStudioSelectedTrack?.()||'bass';const value=trackPlugins[key]||DEFAULT_TRACK_PLUGINS[key];if(currentSelect.value!==value)currentSelect.value=value;}
 updateAssignLabel();
 document.dispatchEvent(new CustomEvent('studio-track-plugins-changed',{detail:{trackPlugins:{...trackPlugins}}}));
}
document.addEventListener('studio-track-selected',()=>{const select=$('#selected-track-plugin');if(select){const key=window.SkazStudioSelectedTrack?.()||'bass';select.value=trackPlugins[key]||DEFAULT_TRACK_PLUGINS[key];}updateAssignLabel();});
function assignTrackPlugin(key,folder,options={}){
 if(!key||!folder||!findPlugin(folder))return;
 const history=options.history!==false;
 if(history)beginHistory('Assign '+pluginLabel(folder)+' to '+key);
 trackPlugins[key]=folder;
 syncTrackPluginUI();
 if(history)commitHistory('Assign '+pluginLabel(folder)+' to '+key);
}
let rackFilter='All',auditionFolder='Kickass';
const AUDITION_NOTES=[['C4',60,false],['C#4',61,true],['D4',62,false],['D#4',63,true],['E4',64,false],['F4',65,false],['F#4',66,true],['G4',67,false],['G#4',68,true],['A4',69,false],['A#4',70,true],['B4',71,false],['C5',72,false]];
const NOTE_NAMES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
function midiName(note){return NOTE_NAMES[note%12]+(Math.floor(note/12)-1);}
function renderStudioRack(list){
 const mount=$('#studio-plugin-rack');if(!mount)return;
 const counts={All:list.length,Instruments:0,Effects:0,MIDI:0};for(const plugin of list)counts[plugin.category]=(counts[plugin.category]||0)+1;
 for(const button of $$('[data-rack-filter]')){const count=button.querySelector('[data-rack-count]');if(count)count.textContent=String(counts[button.dataset.rackFilter]||0);}
 mount.innerHTML=list.map(plugin=>`<div class="rack-item" data-rack-category="${plugin.category}" data-rack-folder="${plugin.folder}"><button type="button" class="rack-plugin" data-rack-plugin="${plugin.folder}"><span class="rack-thumb"><img src="${plugin.image}" alt="" width="${plugin.imageWidth||480}" height="${plugin.imageHeight||300}" loading="lazy" decoding="async"></span><span class="rack-info"><b>${pluginName(plugin)}</b><small>${escapeText(plugin.category)} · ${escapeText(plugin.presets)}</small>${plugin.isNew?'<em class="rack-badge">New</em>':''}</span><span class="rack-open">Open plugin <span aria-hidden="true">\u2197</span></span></button><button type="button" class="rack-play" data-rack-play="${plugin.folder}" aria-label="Play ${escapeText(plugin.name)} browser voice"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m8 5 11 7-11 7z"/></svg></button></div>`).join('');
 mount.querySelectorAll('[data-rack-plugin]').forEach(button=>button.onclick=()=>{setAudition(button.dataset.rackPlugin);openPlugin(button.dataset.rackPlugin,button);});
 mount.querySelectorAll('[data-rack-play]').forEach(button=>button.onclick=()=>{const folder=button.dataset.rackPlay;setAudition(folder);playAudition(folder,window.SkaziPluginVoices?.profile(folder)?.note||60);});
 populateAudition(list);
 applyRackFilter();
}
function populateAudition(list){
 const select=$('#audition-plugin');if(!select)return;
 select.innerHTML=list.map(plugin=>`<option value="${plugin.folder}">${escapeText(plugin.name)}</option>`).join('');
 if(!list.some(plugin=>plugin.folder===auditionFolder))auditionFolder=list[0]?.folder||'Kickass';
 select.value=auditionFolder;
 const keys=$('#audition-keys');
 if(keys){
  keys.innerHTML=AUDITION_NOTES.map(([name,midi,black])=>`<button type="button" class="audition-key ${black?'is-black':'is-white'}" data-midi="${midi}" aria-label="Play ${name}">${name.replace(/\d/,'')}</button>`).join('');
  keys.querySelectorAll('[data-midi]').forEach(key=>{
   const midi=Number(key.dataset.midi);
   const press=event=>{event.preventDefault();key.classList.add('is-active');playAudition(auditionFolder,midi);};
   key.addEventListener('pointerdown',press);
   for(const name of ['pointerup','pointerleave','pointercancel'])key.addEventListener(name,()=>key.classList.remove('is-active'));
   key.addEventListener('click',event=>{if(event.detail===0){key.classList.add('is-active');playAudition(auditionFolder,midi);setTimeout(()=>key.classList.remove('is-active'),180);}});
  });
  keys.onkeydown=event=>{const map={a:60,w:61,s:62,e:63,d:64,f:65,t:66,g:67,y:68,h:69,u:70,j:71,k:72};const midi=map[event.key.toLowerCase()];if(midi!==undefined){event.preventDefault();playAudition(auditionFolder,midi);}};
 }
 select.onchange=()=>setAudition(select.value,true);
 setAudition(auditionFolder,false);
}
function setAudition(folder,preview){
 auditionFolder=folder;
 const select=$('#audition-plugin');if(select&&select.value!==folder)select.value=folder;
 for(const item of $$('#studio-plugin-rack .rack-item'))item.classList.toggle('is-auditioned',item.dataset.rackFolder===folder);
 const voice=window.SkaziPluginVoices;const label=voice?.profile?.(folder)?.name||folder;
 const status=$('#audition-status');if(status&&!preview)status.textContent='Selected '+label+' · browser sketch voice';
 if(preview)playAudition(folder,voice?.profile?.(folder)?.note||60);
}
function playAudition(folder,midi){
 const voice=window.SkaziPluginVoices;const status=$('#audition-status');
 if(!voice||!voice.available()){if(status)status.textContent=(voice?.profile?.(folder)?.name||folder)+' · '+midiName(midi)+' · audio preview unavailable in this browser.';return false;}
 try{voice.play(folder,midi,{duration:.6,velocity:.85});if(status)status.textContent='Playing '+(voice.profile(folder).name||folder)+' · '+midiName(midi);return true;}
 catch{if(status)status.textContent='Audio preview is unavailable in this browser.';return false;}
}
function applyRackFilter(){
 const active=rackFilter||'All';
 for(const button of $$('[data-rack-filter]'))button.setAttribute('aria-pressed',String(button.dataset.rackFilter===active));
 let shown=0;
 for(const item of $$('#studio-plugin-rack .rack-item')){const show=active==='All'||item.dataset.rackCategory===active;item.hidden=!show;if(show)shown++;}
 const count=$('#rack-count');if(count)count.textContent=shown+(shown===1?' plugin':' plugins')+(active==='All'?'':' · '+active);
}
$('#studio-plugins-toggle')?.addEventListener('click',()=>{
 const advanced=$('#studio-advanced');if(advanced?.hidden)$('#studio-advanced-toggle')?.click();
 window.SkazStudioActivatePanel?.('plugins');
 $('#tab-plugins')?.focus({preventScroll:true});
 advanced?.scrollIntoView({block:'nearest',behavior:matchMedia('(prefers-reduced-motion: reduce)').matches?'instant':'smooth'});
});
for(const button of $$('[data-rack-filter]'))button.onclick=()=>{rackFilter=button.dataset.rackFilter;applyRackFilter();};
window.SkazOpenPlugin=openPlugin;
$('#audition-assign')?.addEventListener('click',()=>{const key=window.SkazStudioSelectedTrack?.()||'bass';assignTrackPlugin(key,auditionFolder);const status=$('#audition-status');if(status)status.textContent=pluginLabel(auditionFolder)+' assigned to '+key+' track';});
window.SkazAudition={select:setAudition,play:playAudition,assign:assignTrackPlugin,current:()=>auditionFolder};
window.SkazStudioUI={beginHistory,commitHistory,snapshotState,applyState:applyHistoryState,undo:undoHistory,redo:redoHistory,selectBar,getBar:()=>selectedBar,canUndo:()=>studioHistory.canUndo(currentSession),canRedo:()=>studioHistory.canRedo(currentSession),saveDraft,saveDraftSoon,markEdited,markEditedFlag:markEdited,saveProject,openProject,discardDraft,updateHistoryUI};
document.addEventListener('studio-track-selected',()=>{const button=document.querySelector('[data-select-track][aria-pressed="true"]');if(button)studioSelection.track=button.dataset.selectTrack;});
document.addEventListener('studio-panel-activated',event=>{if(event.detail?.name)studioSelection.panel=event.detail.name;});
document.addEventListener('pointerdown',event=>{const input=event.target.closest('#lab input[type="range"]');if(input)beginHistory(historyLabel(input));},true);
document.addEventListener('focusin',event=>{const input=event.target.closest('#lab input[type="range"],#lab select[data-track-plugin]');if(input)beginHistory(historyLabel(input));},true);
document.addEventListener('change',event=>{const input=event.target.closest('#lab input[type="range"],#studio-tempo,#lab select[data-track-plugin]');if(input)commitHistory(historyLabel(input));});
document.addEventListener('click',event=>{const button=event.target.closest('#lab [data-layer],#lab [data-solo]');if(!button)return;const label=button.dataset.layer?'Layer '+button.dataset.layer:'Solo '+button.dataset.solo;beginHistory(label);queueMicrotask(()=>commitHistory(label));},true);
$('#studio-undo')?.addEventListener('click',undoHistory);
$('#studio-redo')?.addEventListener('click',redoHistory);
$('#restore-apply')?.addEventListener('click',restoreDraft);
$('#restore-dismiss')?.addEventListener('click',hideRestoreBanner);
$('#restore-discard')?.addEventListener('click',discardDraft);
$('#discard-draft')?.addEventListener('click',discardDraft);
$('#save-project')?.addEventListener('click',saveProject);
$('#open-project')?.addEventListener('change',event=>{const file=event.target.files?.[0];event.target.value='';if(file)openProject(file);});
document.addEventListener('keydown',event=>{
 if(!(event.ctrlKey||event.metaKey)||event.altKey)return;
 if(event.target.closest('input,textarea,select,[contenteditable]'))return;
 const key=event.key.toLowerCase();
 if(key!=='z'&&key!=='y')return;
 event.preventDefault();
 if(key==='y'||event.shiftKey)redoHistory();else undoHistory();
});
addEventListener('pagehide',saveDraft);
document.addEventListener('visibilitychange',()=>{if(document.hidden)saveDraft();});
updateHistoryUI();
savedDraft=readDraft();
if(savedDraft)showRestoreBanner(savedDraft);

applyingState=true;applySession('roll');applyingState=false;edited=false;const initialEditedFlag=$('#studio-edited');if(initialEditedFlag)initialEditedFlag.hidden=true;updateHistoryUI();

// Keep header identity and download action synchronized, including deep-link jumps.
const headerBrand=$('header .brand'),headerDownload=$('#header-download'),heroDownload=$('.hero-copy .actions>.button');
let headerFrame=0,lastHeaderState;
function syncHeaderActions(){
 headerFrame=0;const show=true;
 if(show===lastHeaderState)return;lastHeaderState=show;
 for(const [element,hiddenClass] of [[headerBrand,'header-brand-hidden'],[headerDownload,'header-cta-hidden']]){
  if(!element)continue;
  element.classList.toggle(hiddenClass,!show);element.setAttribute('aria-hidden',String(!show));element.tabIndex=show?0:-1;
 }
}
function queueHeaderActions(){if(!headerFrame)headerFrame=requestAnimationFrame(syncHeaderActions);}
addEventListener('scroll',queueHeaderActions,{passive:true});addEventListener('pageshow',queueHeaderActions);
const headerLayoutObserver=new ResizeObserver(queueHeaderActions);headerLayoutObserver.observe($('header'));headerLayoutObserver.observe($('.hero-copy'));syncHeaderActions();


const winDownload=$('#windows-download'),winNote=$('#windows-note');if(winDownload&&winNote){winDownload.addEventListener('click',()=>{winNote.hidden=false;});winNote.querySelector('button').addEventListener('click',()=>{winNote.hidden=true;winDownload.focus();});}


(() => {
  const lab=document.querySelector('#lab'),hint=document.querySelector('#studio-rotate-hint');
  if(!lab||!hint)return;
  let visible=false;
  let dismissed=sessionStorage.getItem('skazi-rotate-tip-dismissed')==='1';
  const update=()=>{hint.hidden=dismissed||!visible||!matchMedia('(max-width: 650px) and (orientation: portrait)').matches;};
  hint.querySelector('button').addEventListener('click',()=>{sessionStorage.setItem('skazi-rotate-tip-dismissed','1');dismissed=true;update();});
  new IntersectionObserver(entries=>{visible=entries[0].isIntersecting;update();},{threshold:.15}).observe(lab);
  addEventListener('resize',update,{passive:true});
})();

