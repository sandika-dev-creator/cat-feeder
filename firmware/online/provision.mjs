import {randomBytes} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {createInterface} from 'node:readline/promises';
const keys = {DEVICE_KEY:randomBytes(32).toString('hex'), OWNER_KEY:randomBytes(32).toString('hex')};
if (!process.stdout.isTTY || !process.stdin.isTTY) throw Error('Use an interactive terminal.');
const rl = createInterface({input:process.stdin,output:process.stdout});
console.log('Save both in a password manager. Keep them private. Do not share this screen.');
console.log('For the ESP32 under Settings > Online access:',keys.DEVICE_KEY);
console.log('For your phone on the published website:',keys.OWNER_KEY);
const answer = await rl.question('Once saved, type YES to install these keys on Cloudflare: ');
rl.close();
if (answer.trim() !== 'YES') process.exit(1);
const result = spawnSync('cmd.exe',['/d','/c','npx.cmd --yes wrangler@4.177.0 secret bulk'],{
  input:JSON.stringify(keys),stdio:['pipe','inherit','inherit']
});
if(result.status!==0)process.exit(1);
console.clear();
console.log('Keys installed. Pair your feeder using its direct hotspot.');
