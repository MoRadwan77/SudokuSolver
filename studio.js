'use strict';
const byId = id => document.getElementById(id);
const [grid,mode,difficulty,level,fresh,solve,step,finish,notice,detail,metrics,entries,emptyLog] =
  'grid mode difficulty level fresh solve step finish notice detail metrics entries emptyLog'.split(' ').map(byId);
const label = i => 'R' + (Math.floor(i/9)+1) + 'C' + (i%9+1);
let values = Array(81).fill(0), clues = values.slice(), socket, pending, available = false;
let playback, timer, active = false;
const cells = values.map((_, i) => {
  const cell = document.createElement('input');
  cell.inputMode = 'numeric';
  cell.setAttribute('aria-label',label(i));
  cell.onfocus = () => cell.select();
  cell.onkeydown = event => {
    const direction = {ArrowLeft:[0,-1], ArrowRight:[0,1], ArrowUp:[-1,0], ArrowDown:[1,0]}[event.key];
    if (!direction || event.altKey || event.ctrlKey || event.metaKey) return;
    event.preventDefault();
    const row = Math.floor(i / 9) + direction[0], col = i % 9 + direction[1];
    if (row >= 0 && row < 9 && col >= 0 && col < 9) cells[row * 9 + col].focus();
  };
  cell.oninput = () => {
    values[i] = Number(cell.value.match(/[1-9](?!.*[1-9])/)?.[0] || 0);
    render();
  };
  grid.append(cell);
  return cell;
});
function render(){
  const groups = new Map(), bad = new Set();
  values.forEach((digit,i) => {
    if (!digit) return;
    const row=Math.floor(i/9), col=i%9;
    for(const key of ['r'+row,'c'+col,'b'+(3*Math.floor(row/3)+Math.floor(col/3))]){
      const group=key+'-'+digit;
      if(groups.has(group)){bad.add(i);bad.add(groups.get(group));}
      groups.set(group,i);
    }
  });
  cells.forEach((cell,i)=>{
    cell.className=[i%3===2 && i%9!==8?'boxR':'', Math.floor(i/9)%3===2 && i<72?'boxB':'',clues[i]?'given':'',bad.has(i)?'bad':''].join(' ');
    cell.value=values[i]||'';
    cell.readOnly=!!clues[i] || active || !!pending || !available;
    cell.setAttribute('aria-invalid',String(bad.has(i)));
  });
  if(available) notice.textContent=bad.size?'Repeated digit in a row, column, or box.':values.every(Boolean)?'Board complete.':mode.selectedIndex?'Enter clues. Use the arrow keys to move between cells.':'Select an empty cell to play, or watch the solver.';
  controls(bad.size);
}
function controls(conflicts){
  const offline=socket?.readyState!==WebSocket.OPEN;
  fresh.disabled=offline||!!pending;
  mode.disabled=difficulty.disabled=!!pending;
  solve.disabled=!!pending||offline||!available||!!conflicts;
  step.disabled=finish.disabled=!active;
}
const candidates = mask => '123456789'.split('').filter((_, d) => mask & (1 << d));
function disclosure(title){
  const panel=document.createElement('details');
  const summary=document.createElement('summary');
  summary.textContent=title;
  panel.append(summary);
  return panel;
}
// Preserve the backend's branch nesting. Populate long reduction lists on demand.
function branchPanel(node){
  const name=node.guess ? label(node.guess.cell)+' = '+node.guess.digit : 'Initial board';
  const panel=disclosure(name+' · '+(node.solved?'Leads to solution':'Dead end'));
  const reductions=disclosure('Arc reductions ('+node.reductions.length+')');
  panel.append(reductions);
  reductions.addEventListener('toggle',()=>{
    if(!reductions.open || reductions.childElementCount>1) return;
    const list=document.createElement('ol');
    for(const step of node.reductions){
      const item=document.createElement('li');
      const domain=candidates(step.remainingMask);
      item.textContent=label(step.source)+' → '+label(step.target)+': remove '+step.removedDigit+
        '. Remaining candidates: '+(domain.join(', ') || 'none (contradiction)')+'.';
      list.append(item);
    }
    reductions.append(list);
  });
  for(const child of node.children) panel.append(branchPanel(child));
  return panel;
}
function clearLog(){
  byId('tree').replaceChildren();
  entries.replaceChildren();
  emptyLog.hidden=false;
}
function appendLog(message, container=entries){
  const item=document.createElement('li');
  item.textContent=message;
  container.append(item);
  emptyLog.hidden=true;
}
function resetTrace(){
  clearLog();
  clearInterval(timer);timer=null;active=false;playback=null;
  solve.textContent='Solve puzzle';metrics.textContent='';detail.textContent='Solve a puzzle to inspect its candidate domains.';
}
function request(action){
  resetTrace();pending=action;render();
  const board=Array.from({length:9},(_,r)=>values.slice(9*r,9*r+9));
  socket.send(JSON.stringify(action==='generate'?{action,difficulty:difficulty.value}:{action,board}));
  notice.textContent=action==='generate'?'Generating puzzle…':'Checking for a unique solution…';
}
function setup(){
  level.hidden=!!mode.selectedIndex;fresh.textContent=mode.selectedIndex?'Clear board':'Generate puzzle';
  resetTrace();values=Array(81).fill(0);clues=values.slice();available=!!mode.selectedIndex;render();
  if(!mode.selectedIndex && socket.readyState===WebSocket.OPEN) request('generate');
}
mode.onchange=setup;fresh.onclick=setup;
// Each recursive branch owns its domains so backtracking restores the parent state.
function* frames(node,parent){
  const masks=parent.slice();
  if(node.guess){
    const {cell,digit}=node.guess;masks[cell]=1<<(digit-1);
    yield {masks,target:cell,text:'Try '+digit+' in '+label(cell)+'.'};
  }
  for(const {source,target,remainingMask,removedDigit} of node.reductions){
    masks[target]=remainingMask;
    yield {masks,source,target,text:label(source)+' excludes '+removedDigit+' from '+label(target)+'.'};
  }
  for(const child of node.children){
    yield* frames(child,masks);
    if(!child.solved) yield {masks,text:'Backtrack and restore the previous domains.'};
  }
}
function advance(){
  const next=playback.iterator.next();
  if(next.done){complete();return;}
  const {masks,source,target,text}=next.value;
  masks.forEach((mask,i)=>{
    const digits=candidates(mask).join('');
    const cell=cells[i];cell.value=digits||'∅';
    cell.classList.toggle('domain',digits.length>1);
    cell.style.fontSize=digits.length>4?'clamp(5px,0.88vw,10px)':'';
    cell.classList.toggle('source',i===source);cell.classList.toggle('target',i===target);
  });
  appendLog(text);
  detail.textContent=text;
}
function complete(){
  // Finish preserves the skipped playback steps in the same order as animation.
  const remaining=document.createDocumentFragment();
  for(const frame of playback.iterator) appendLog(frame.text, remaining);
  appendLog('Solved. All 81 domains are singletons.', remaining);
  entries.append(remaining);
  clearInterval(timer);timer=null;active=false;values=playback.solution.flat();
  cells.forEach(cell=>cell.style.fontSize='');render();solve.textContent='Replay';detail.textContent='All 81 domains are singletons.';
}
function play(){
  active=true;render();solve.textContent='Pause';timer=setInterval(advance,65);
}
solve.onclick=()=>{
  if(timer){clearInterval(timer);timer=null;solve.textContent='Resume';}
  else if(active) play();
  else if(playback && values.join()===playback.solution.flat().join()){start(playback);}
  else request('verify');
};
step.onclick=()=>{clearInterval(timer);timer=null;solve.textContent='Resume';advance();};
finish.onclick=complete;
function start(data){
  clearLog();
  const tree=disclosure('Arc consistency tree');
  const root=branchPanel(data.record.tree);
  root.open=true;
  tree.append(root);
  byId('tree').append(tree);
  values=data.initial.slice();
  playback={...data,iterator:frames(data.record.tree,values.map(v=>v?1<<(v-1):511))};
  play();advance();
}
function connect(){
  socket=new WebSocket('ws://127.0.0.1:8080/ws');
  socket.onopen=()=>{if(!available) setup();else if(!active) render();};
  socket.onmessage=event=>{
    const data=JSON.parse(event.data);pending=null;
    if(!data.ok){render();notice.textContent=data.error;return;}
    if(data.action==='generate'){available=true;values=data.board.flat();clues=values.slice();render();}
    else {metrics.textContent='Solver time · '+data.record.elapsedMilliseconds.toFixed(3)+' ms';start({...data,initial:values.slice()});}
  };
  socket.onclose=()=>{pending=null;if(!active) render();notice.textContent='Start the backend to connect.';setTimeout(connect,1500);};
}
connect();render();
