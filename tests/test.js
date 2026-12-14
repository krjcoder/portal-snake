const fs=require('fs'),path=require('path'),assert=require('assert');
const html=fs.readFileSync(path.join(__dirname,'..','index.html'),'utf8');
const api=new Function(html.match(/<script id="core">([\s\S]*?)<\/script>/)[1]+';return{newGame,steer,step,key,N,delayFor}')();
const {newGame,steer,step,key,N,delayFor}=api;
const set=(g,cells,dir)=>{g.snake=cells;g.used=new Set(cells.map(c=>key(...c)));g.dir=dir;g.fruit=[0,0]};
let g=newGame(); set(g,[[17,5]],'right'); step(g); assert.deepStrictEqual(g.snake[0],[0,5]);
g=newGame(false); set(g,[[17,5]],'right'); step(g); assert(g.over);
g=newGame(); set(g,[[5,5],[4,5]],'right'); steer(g,'left'); assert.strictEqual(g.queue.length,0);
steer(g,'up'); steer(g,'left'); assert.deepStrictEqual(g.queue,['up','left']);
g=newGame(); set(g,[[5,5],[6,5],[6,6],[5,6]],'left'); steer(g,'down'); step(g); assert(!g.over,'may follow tail');
g=newGame(); set(g,[[5,5],[6,5],[6,6],[5,6],[4,6]],'left'); steer(g,'down'); step(g); assert(g.over,'hits body');
g=newGame(); set(g,[[5,5]],'right'); g.score=4; g.fruit=[6,5]; step(g);
assert(g.score===5&&g.snake.length===2&&g.blocks.size===1&&g.delay===delayFor("medium",2));
for(let i=0;i<3000;i++){g=newGame(i%2===0);for(let t=0;t<400&&!g.over;t++){
  if(Math.random()<.3)steer(g,['up','down','left','right'][Math.random()*4|0]);step(g);
  assert.strictEqual(g.used.size,g.snake.length);assert(!g.fruit||!g.used.has(key(...g.fruit)));}}
console.log('all logic tests passed');
for(const [l,base,min] of [['easy',170,100],['medium',130,70],['hard',95,50]]){
  assert(delayFor(l,3)===base&&delayFor(l,8)===base-5&&delayFor(l,300)===min);}
g=newGame(); steer(g,'left'); assert.strictEqual(g.queue.length,0); steer(g,'right'); assert.strictEqual(g.queue.length,1);
console.log('difficulty tests passed');
