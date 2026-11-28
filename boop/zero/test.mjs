import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {test} from 'node:test';
import vm from 'node:vm';

test('the Wasm worker plays either color and returns the chosen graduation', async()=>{
  const requests=[];
  let reply;
  const self={postMessage:message=>{reply=structuredClone(message);}};
  const fetchAsset=async name=>{
    requests.push(name);
    return new Response(await readFile(new URL(name,import.meta.url)));
  };
  const worker=await readFile(new URL('worker.js',import.meta.url),'utf8');
  vm.runInNewContext(worker,{self,fetch:fetchAsset});

  // o/O are orange kittens/cats; g/G are gray. Both graduation positions
  // have more than one legal resolution for the selected placement.
  const piece={'.':0,o:1,O:2,g:-1,G:-2};
  const cases=[
    ['.'.repeat(36),0,[[8,0],[8,0]],{cell:20,cat:false,cells:[]}],
    ['.'.repeat(36),1,[[8,0],[8,0]],{cell:20,cat:false,cells:[]}],
    ['..O..G.g.....O.O..Oo.gG.G.O..G.G..O.',0,[[1,0],[0,1]],{cell:20,cat:false,cells:[2]}],
    ['..O....Go.gG..g....G.O...g......o...',1,[[1,3],[2,0]],{cell:9,cat:false,cells:[9,10,11]}]
  ];
  for(const [board,turn,pool,expected] of cases){
    await self.onmessage({data:{b:Int8Array.from(board,c=>piece[c]),turn,pool,winner:-1}});
    assert.deepEqual(reply,expected);
  }
  assert.deepEqual(requests,['boop-player.wasm','boop.model']);
});
