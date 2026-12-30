import {gunzipSync} from 'node:zlib';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import worker,{Relay} from './worker.mjs';
const feeder=new Relay();
const env={OWNER_KEY:'a'.repeat(64),DEVICE_KEY:'b'.repeat(64),
  FEEDER:{idFromName:x=>x,get:()=>feeder}};
function send(path,key=env.OWNER_KEY,body=''){
  const method=['/api/status','/api/log'].includes(path)?'GET':'POST';
  return worker.fetch(new Request('https://unit.test'+path,{method,headers:{
    Authorization:'Bearer '+key},body:method==='POST'?body:undefined}),env)
}
assert.equal((await send('/api/status','wrong')).status,401);
assert.equal((await send('/api/feed',env.DEVICE_KEY,'g=10')).status,401);
assert.equal((await send('/bridge/poll')).status,401);
assert.equal((await send('/api/feed',env.OWNER_KEY,'g=20')).status,409);
assert.equal((await send('/api/status')).status,503);
assert.equal((await send('/api/wifi')).status,404);
assert.equal((await send('/api/feed',env.OWNER_KEY,'g=0')).status,400);
for(const [path,args] of [['/api/status',''],['/api/history/clear','confirm=1'],['/api/meals','e0=1&t0=07%3A30&g0=20'],['/api/feed','g=20'],['/api/mode','schedule=1'],['/api/clockcheck',''],['/api/clockcheck','ack=1'],['/api/power','light=1&modem=1&retry=5&hotspot=5']]){
  const poll=send('/bridge/poll',env.DEVICE_KEY);
  const client=send(path,env.OWNER_KEY,args);
  const [id,expiry,route,body]=(await (await poll).text()).split('\n');
  assert.equal(route,path); assert.equal(body,decodeURIComponent(args));
  assert(+expiry*1000>Date.now());
  const reply='/bridge/result/'+id+'/200';
  if(path==='/api/feed')assert.equal((await send(path,env.OWNER_KEY,args)).status,409);
  assert.equal((await send(reply,env.DEVICE_KEY,'{"ok":true}')).status,204);
  assert.equal((await client).status,200);
  assert.equal((await send(reply,env.DEVICE_KEY,'{}')).status,409);
}
const abandoned=send('/bridge/poll',env.DEVICE_KEY);
const attempt=send('/api/feed',env.OWNER_KEY,'g=15');
assert.match(await (await abandoned).text(),/g=15$/);
assert.equal((await attempt).status,504);
const reconnected=send('/bridge/poll',env.DEVICE_KEY);
const check=send('/api/status');
const [newId,,newPath]=(await (await reconnected).text()).split('\n');
assert.equal(newPath,'/api/status');
await send('/bridge/result/'+newId+'/200',env.DEVICE_KEY,'{}');
assert.equal((await check).status,200);
const read=p=>readFileSync(new URL(p,import.meta.url),'utf8').replaceAll('\r','');
const page=read('../web/index.html');
new Function(page.split('<script>')[1].split('</script>')[0]);
const data=read('../cat_feeder_v2/web_page.h').match(/0x[0-9a-f]{2}/g).map(Number);
assert.equal(gunzipSync(Buffer.from(data)).toString('utf8'),page);
console.log('Relay authentication, offline rejection, live dispatch, duplicate responses and dashboard parity passed.');
