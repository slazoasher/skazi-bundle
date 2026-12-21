'use strict';
(() => {
 const panel=document.querySelector('#panel-pattern');
 if(!panel)return;
 const api=window.SkazStudioUI;
 const inspector=document.createElement('div');inspector.className='note-inspector';
 inspector.innerHTML='<div class="note-inspector-heading"><div><b id="note-selection">Bass · Bar 1 / Step 01</b><p>Click to add or select · Shift-click or Delete to remove</p></div><div class="pattern-tools"><button type="button" id="note-undo" disabled title="Undo edit (Ctrl / Cmd Z)">Undo</button><button type="button" id="note-redo" disabled title="Redo edit (Shift + Ctrl / Cmd Z)">Redo</button></div></div><div class="note-controls"><button type="button" id="note-enabled" aria-pressed="false">Note off</button><label id="pitch-control">Pitch <output id="note-pitch-name">A1</output><input type="range" min="24" max="96" step="1" id="note-pitch" aria-label="Selected note pitch"></label><label>Velocity <output id="note-velocity-value">90%</output><input type="range" min="1" max="100" id="note-velocity" aria-label="Selected note velocity"></label><label>Length <output id="note-length-value">100%</output><input type="range" min="25" max="175" id="note-length" aria-label="Selected note length"></label><div class="acid-articulation"><button type="button" id="note-accent" aria-pressed="false">Accent</button><button type="button" id="note-slide" aria-pressed="false">Slide</button></div></div><p class="pattern-hint"></p><span class="sr" id="pattern-status" aria-live="polite"></span>';
 panel.append(inspector);
 let track=document.querySelector('[data-select-track][aria-pressed="true"]')?.dataset.selectTrack||'bass';
 let selectedStep=0,editStart=null;
 const bars=()=>Math.max(0,Math.min(3,api?.getBar?.()??0));
 const name=n=>['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][n%12]+(Math.floor(n/12)-1);
 const clone=value=>JSON.parse(JSON.stringify(value));
 function barState(bar=bars()){
  return {patterns:clone(patterns[track][bar]),notes:clone(noteEdits[track][bar])};
 }
 function eventAt(bar,step=selectedStep,key=track){
  const view={...patterns,[key]:patterns[key].map((value,index)=>index===bar?Array(16).fill(true):value)};
  return SkaziStudio.plan(currentSession,bar,step,view,{[key]:true},noteEdits)[0];
 }
 function selectedEvent(bar=bars()){
  return eventAt(bar)||eventAt(0);
 }
 function sync(){
  const bar=bars();
  inspector.querySelector('.pattern-hint').textContent='16 steps per bar · 4 phrase bars · the 16-bar loop adds breakdown and peak variations';
  const event=selectedEvent(bar),on=patterns[track][bar][selectedStep],melodic=['bass','acid','space'].includes(track);
  const title=document.querySelector('[data-select-track="'+track+'"] b')?.textContent||track;
  $('#note-selection').textContent=title+' · Bar '+(bar+1)+' / Step '+String(selectedStep+1).padStart(2,'0');
  $('#note-enabled').textContent=on?'Note on':'Note off';$('#note-enabled').setAttribute('aria-pressed',String(on));
  $('#pitch-control').hidden=!melodic;$('#note-pitch').disabled=!melodic;$('#note-pitch').value=event.note;$('#note-pitch').setAttribute('aria-valuetext',name(event.note));$('#note-pitch-name').value=name(event.note);
  $('#note-velocity').value=Math.round(event.velocity*100);$('#note-velocity-value').value=Math.round(event.velocity*100)+'%';
  $('#note-length').value=Math.round((event.length||1)*100);$('#note-length-value').value=Math.round((event.length||1)*100)+'%';
  $('.acid-articulation').hidden=track!=='acid';for(const field of ['accent','slide'])$('#note-'+field).setAttribute('aria-pressed',String(event[field]));
  $('#note-undo').disabled=!(api?.canUndo?.()||false);$('#note-redo').disabled=!(api?.canRedo?.()||false);
  for(const row of $$('[data-pattern]'))for(const [i,b] of [...row.children].entries()){
   const key=row.dataset.pattern,active=patterns[key][bar][i];
   const preview=eventAt(bar,i,key)||eventAt(0,i,key);
   if(!preview){b.title='Note off';b.setAttribute('aria-pressed',String(active));b.classList.toggle('edit-selected',key===track&&i===selectedStep);continue;}
   b.style.setProperty('--note-position',String(1+Math.min(36,Math.max(0,preview.note-(key==='bass'?24:48)))/36*5));b.style.setProperty('--note-opacity',String(.35+preview.velocity*.65));
   b.title=name(preview.note)+' · Velocity '+Math.round(preview.velocity*100)+'% · Length '+Math.round((preview.length||1)*100)+'%';
   b.setAttribute('aria-pressed',String(active));b.classList.toggle('edit-selected',key===track&&i===selectedStep);
   b.setAttribute('aria-label',key+' bar '+(bar+1)+' step '+(i+1)+(active?', note on':', note off')+(key===track&&i===selectedStep?', selected':''));
  }
  for(const button of $$('#pattern-bars [data-bar]')){const active=Number(button.dataset.bar)===bar;button.setAttribute('aria-pressed',String(active));button.setAttribute('aria-current',active?'true':'false');}
 }
 function changed(message,label){
  sync();document.dispatchEvent(new Event('studio-pattern-changed'));api?.saveDraftSoon?.();api?.updateHistoryUI?.();
  if(message)$('#pattern-status').textContent=message;
 }
 function begin(label){api?.beginHistory?.(label||'Bar edit');}
 function commit(label){api?.commitHistory?.(label||'Bar edit');}
 function toggleNote(message){
  const bar=bars();begin('Bar '+(bar+1)+' step '+(selectedStep+1));
  patterns[track][bar][selectedStep]=!patterns[track][bar][selectedStep];
  changed(message);commit('Bar '+(bar+1)+' step '+(selectedStep+1));
 }
 for(const row of $$('[data-pattern]'))for(const [i,b] of [...row.children].entries()){
  b.onclick=event=>{track=row.dataset.pattern;selectedStep=i;const bar=bars();if(event.shiftKey)toggleNote();else if(!patterns[track][bar][i]){begin('Bar '+(bar+1)+' step '+(i+1));patterns[track][bar][i]=true;changed();commit('Bar '+(bar+1)+' step '+(i+1));}else sync();};
  b.addEventListener('keydown',event=>{if(['ArrowLeft','ArrowRight','Home','End'].includes(event.key)){event.preventDefault();selectedStep=event.key==='Home'?0:event.key==='End'?15:(i+(event.key==='ArrowRight'?1:15))%16;sync();row.children[selectedStep].focus();}else if(event.key==='Delete'||event.key==='Backspace'){event.preventDefault();selectedStep=i;if(patterns[track][bars()][i])toggleNote();}});
 }
 $('#note-enabled').onclick=()=>toggleNote();
 for(const [id,property] of [['note-pitch','note'],['note-velocity','velocity'],['note-length','length']]){
  const input=$('#'+id);const start=()=>{editStart=editedState();};input.addEventListener('focus',start);input.addEventListener('pointerdown',start);
  input.oninput=()=>{const bar=bars();if(!editStart){begin('Bar '+(bar+1)+' step '+(selectedStep+1));editStart=editedState();}const note={...(noteEdits[track][bar][selectedStep]||{}),[property]:Number(input.value)};noteEdits[track][bar][selectedStep]=note;patterns[track][bar][selectedStep]=true;changed();};
  input.onchange=()=>{if(editStart){editStart=null;commit('Bar '+(bars()+1)+' step '+(selectedStep+1));sync();}};
 }
 for(const property of ['accent','slide'])$('#note-'+property).onclick=()=>{const bar=bars();begin('Bar '+(bar+1)+' step '+(selectedStep+1));noteEdits[track][bar][selectedStep]={...(noteEdits[track][bar][selectedStep]||{}),[property]:!selectedEvent(bar)[property]};patterns[track][bar][selectedStep]=true;changed();commit('Bar '+(bar+1)+' step '+(selectedStep+1));};
 function editedState(){return clone({patterns:patterns[track],notes:noteEdits[track]});}
 $('#note-undo').onclick=()=>{api?.undo?.();sync();};
 $('#note-redo').onclick=()=>{api?.redo?.();sync();};
 $('#duplicate-bar')?.addEventListener('click',()=>{const bar=bars(),target=(bar+1)%4;const hasContent=patterns[track][target].some(Boolean)||noteEdits[track][target].some(Boolean);if(hasContent&&!confirm('Replace bar '+(target+1)+' with bar '+(bar+1)+'?'))return;begin('Duplicate bar '+(bar+1));patterns[track][target]=clone(patterns[track][bar]);noteEdits[track][target]=clone(noteEdits[track][bar]);api?.selectBar?.(target);changed('Bar '+(bar+1)+' duplicated to bar '+(target+1)+'.');commit('Duplicate bar '+(bar+1));});
 $('#clear-bar')?.addEventListener('click',()=>{const bar=bars();begin('Clear bar '+(bar+1));patterns[track][bar].fill(false);noteEdits[track][bar].fill(null);changed('Bar '+(bar+1)+' cleared. Undo is available.');commit('Clear bar '+(bar+1));});
 $('#reset-bar')?.addEventListener('click',()=>{const bar=bars();begin('Reset bar '+(bar+1));patterns[track][bar]=[...sessionPatternDefaults[track][bar]];noteEdits[track][bar].fill(null);changed('Bar '+(bar+1)+' reset to its session pattern.');commit('Reset bar '+(bar+1));});
 $('#reset-track')?.addEventListener('click',()=>{begin('Reset track '+track);for(let bar=0;bar<4;bar++){patterns[track][bar]=[...sessionPatternDefaults[track][bar]];noteEdits[track][bar].fill(null);}changed('All four bars reset to the session pattern.');commit('Reset track '+track);});
 for(const button of $$('#pattern-bars [data-bar]'))button.onclick=()=>{api?.selectBar?.(Number(button.dataset.bar));sync();};
 panel.addEventListener('keydown',event=>{if(!(event.ctrlKey||event.metaKey)||event.altKey||event.target.matches('input,textarea,select,[contenteditable]'))return;const key=event.key.toLowerCase();if(key!=='z'&&key!=='y')return;event.preventDefault();if(key==='y'||event.shiftKey)api?.redo?.();else api?.undo?.();sync();});
 document.addEventListener('studio-track-selected',()=>{track=document.querySelector('[data-select-track][aria-pressed="true"]')?.dataset.selectTrack||track;editStart=null;sync();});
 document.addEventListener('studio-session-changed',()=>{editStart=null;sync();});
 document.addEventListener('studio-bar-selected',()=>{selectedStep=0;sync();});
 document.addEventListener('studio-state-applied',()=>{editStart=null;sync();});
 sync();
})();
