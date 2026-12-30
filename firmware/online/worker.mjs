import {authenticate} from './auth.mjs';
import {dashboard} from './dashboard.mjs';
const routes = new Map([
  ['/api/status','GET'], ['/api/log','GET'], ['/api/history/clear','POST'], ['/api/feed','POST'],
  ['/api/stop','POST'], ['/api/mode','POST'], ['/api/meals','POST'],
  ['/api/clockcheck','POST'],['/api/power','POST'], ['/api/settings','POST'], ['/api/clear','POST']
]);
const result = (status, msg) => Response.json({ok:false,msg},{status, headers:{'cache-control':'no-store'}});
const empty = () => new Response(null,{status:204});
const expiry = 8000;
export default {
  async fetch(req, env) {
    const url = new URL(req.url), path = url.pathname;
    if (url.protocol!=='https:') return result(400,'HTTPS required');
    if (path==='/' || path==='/index.html') {
      const res = await env.ASSETS.fetch(new URL('/',url));
      const headers = new Headers({'Content-Type':'text/html; charset=utf-8'});
      headers.set('Content-Security-Policy',"default-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'");
      headers.set('Cache-Control','no-store');
      return new Response(dashboard(await res.text()),{headers});
    }
    const device = path==='/bridge/poll' || /^\/bridge\/result\/[a-f0-9-]{36}\/(200|400)$/.test(path);
    const auth=['/auth/session','/auth/setup','/auth/login','/auth/logout'].includes(path);
    if ((device||auth?'POST':routes.get(path))!==req.method) return result(404,'Unknown endpoint');
    if(Number(req.headers.get('content-length'))>8192)return result(413,'Too large');
    const object=name=>env.FEEDER.get(env.FEEDER.idFromName(name));
    if(device){
      if(!/^[a-f0-9]{64}$/.test(env.DEVICE_KEY||'')||env.OWNER_KEY===env.DEVICE_KEY||
         req.headers.get('Authorization')!=='Bearer '+env.DEVICE_KEY)return result(401,'Invalid access key');
      return object('single').fetch(req);
    }
    if(req.method==='POST' && req.headers.get('Origin')!==url.origin)return result(403,'Invalid origin');
    if(auth)return object('auth').fetch(req);
    if(!req.headers.has('cookie'))return result(401,'Sign in');
    const check=await object('auth').fetch(new Request(new URL('/auth/session',url),{
      method:'POST',headers:{cookie:req.headers.get('cookie')}}));
    if(!check.ok)return result(401,'Sign in');
    const res=await object('single').fetch(req);
    const headers=new Headers(res.headers);
    if(check.headers.has('set-cookie'))headers.set('set-cookie',check.headers.get('set-cookie'));
    return new Response(res.body,{status:res.status,headers});
  }
};
export class Relay {
  constructor(ctx,env) { this.ctx=ctx; this.env=env; this.poll=null; this.inFlight=null; this.pending=null; this.last=0; }
  dispatch() {
    if (!this.poll || !this.pending || this.inFlight) return;
    const msg = this.pending;
    this.pending=null;
    this.inFlight=msg;
    const send=this.poll;
    this.poll=null;
    send(new Response([msg.id,Math.floor(msg.deadline/1000),msg.path,msg.body].join('\n'),
      {headers:{'cache-control':'no-store'}}));
  }
  async fetch(req) {
    const path=new URL(req.url).pathname;
    if(path.startsWith('/auth/'))return this.ctx.blockConcurrencyWhile(()=>authenticate(req,this.ctx.storage,this.env));
    if (path==='/bridge/poll') {
      // A fresh poll cannot inherit a command already sent to a lost connection.
      this.last=Date.now();
      if (this.poll) this.poll(empty());
      return new Promise(resolve=>{
        const send=r=>{clearTimeout(timer);resolve(r)};
        const timer=setTimeout(()=>{if(this.poll===send)this.poll=null;send(empty())},10000);
        this.poll=send;
        this.dispatch();
      });
    }
    if (path.startsWith('/bridge/result/')) {
      const [, , ,id,code]=path.split('/');
      const body=await req.text();
      if (!this.inFlight || this.inFlight.id!==id) return result(409,'Expired');
      const msg=this.inFlight;
      this.inFlight=null;
      this.last=Date.now();
      msg.finish(new Response(body,{status:Number(code),headers:{'Content-Type':'application/json','Cache-Control':'no-store'}}));
      this.dispatch();
      return empty();
    }
    const args=new URLSearchParams(await req.text());
    const fields=[];
    for (const [key,value] of args) {
      if (!/^[a-z0-9_]+$/.test(key) || !/^[a-z0-9.:+-]+$/.test(value)) return result(400,'Invalid field');
      fields.push(key+'='+value);
    }
    const body=fields.join('&');
    if(body.length>580) return result(413,'Too large');
    if(path==='/api/feed' && (!args.has('g') || !(Number(args.get('g'))>=1 && Number(args.get('g'))<=100)))
      return result(400,'Check portion');
    if (!this.poll && path==='/api/feed') return result(409,'No live connection. Check history and try again.');
    if (!this.poll && Date.now()-this.last>2500) return result(503,'Feeder offline');
    if(this.pending || (this.inFlight && this.inFlight.path==='/api/feed' && path==='/api/feed'))
      return result(409,'Request in progress');
    return new Promise(resolve=>{
      const msg={id:crypto.randomUUID(),deadline:Date.now()+expiry,path,body,
        finish:r=>{clearTimeout(timer);resolve(r)}};
      const timer=setTimeout(()=>{
        if(this.pending===msg)this.pending=null;
        if(this.inFlight===msg)this.inFlight=null;
        resolve(result(504,'No confirmation. Check history before retrying.'));
      },expiry);
      this.pending=msg;
      this.dispatch();
    });
  }
}
