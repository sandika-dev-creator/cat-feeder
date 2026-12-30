const hex=bytes=>Array.from(new Uint8Array(bytes),b=>b.toString(16).padStart(2,'0')).join('');
const random=()=>hex(crypto.getRandomValues(new Uint8Array(32)));
const encode=s=>new TextEncoder().encode(s);
const hash=async s=>hex(await crypto.subtle.digest('SHA-256',encode(s)));
const day=86400000, lifetime=365*day;
const cookie=(token,seconds)=>'__Host-feeder='+token+'; HttpOnly; Secure; SameSite=Strict; Path=/; Max-Age='+seconds;
const reply=(data,status=200,token)=>Response.json(data,{status,headers:{
  'Cache-Control':'no-store',...(token===undefined?{}:{'Set-Cookie':cookie(token,token?lifetime/1000:0)})}});

// Only the authentication object uses storage. Never store the password, raw
// browser credential, owner key or session token in the Durable Object.
export async function authenticate(req,storage,env){
  const action=new URL(req.url).pathname;
  const now=Date.now();
  const owner=env.OWNER_KEY;
  if(!/^[a-f0-9]{64}$/.test(owner||'')||owner===env.DEVICE_KEY)return reply({msg:'Owner setup unavailable'},503);
  const version=await hash(owner);
  let a=await storage.get('login');
  if(!a||a.version!==version){
    a={version,salt:random(),sessions:[],attempts:[]};
    await storage.put('login',a);
  }
  const token=req.headers.get('cookie')?.match(/(?:^|;\s*)__Host-feeder=([a-f0-9]{64})(?:;|$)/)?.[1];
  const id=token&&await hash(token);
  a.sessions=a.sessions.filter(s=>s.until>now);
  const session=a.sessions.find(s=>s.id===id);
  if(action==='/auth/logout'){
    a.sessions=a.sessions.filter(s=>s.id!==id);
    await storage.put('login',a);
    return reply({ok:true},200,'');
  }
  if(action==='/auth/session'){
    if(!session)return reply({setup:!a.verifier,salt:a.salt},401);
    if(session.until-now<lifetime-day){
      session.until=now+lifetime;
      await storage.put('login',a);
      return reply({ok:true},200,token);
    }
    return reply({ok:true});
  }
  const reset=action==='/auth/setup';
  a.attempts=a.attempts.filter(t=>now-t<60000);
  if(a.attempts.length>=5)return reply({msg:'Please wait one minute before trying again.'},429);
  const data=await req.json().catch(()=>null);
  if(!/^[a-f0-9]{64}$/.test(data?.proof||''))return reply({msg:'Invalid login.'},400);
  // Browser derives proof with PBKDF2. Pepper its verifier with the Worker secret.
  const key=await crypto.subtle.importKey('raw',encode(owner),{name:'HMAC',hash:'SHA-256'},false,['sign','verify']);
  const proof=encode(data.proof);
  const good=reset ? (typeof data.owner==='string' && await hash(data.owner)===version)
    : a.verifier && await crypto.subtle.verify('HMAC',key,a.verifier,proof);
  if(!good){
    a.attempts.push(now);
    await storage.put('login',a);
    return reply({msg:reset?'Check the owner key.':'Incorrect password.'},401);
  }
  if(reset){
    a.verifier=await crypto.subtle.sign('HMAC',key,proof);
    a.sessions=[];
  }
  a.attempts=[];
  const fresh=random();
  a.sessions=a.sessions.filter(s=>s.id!==id).slice(-15);
  a.sessions.push({id:await hash(fresh),until:now+lifetime});
  await storage.put('login',a);
  return reply({ok:true},200,fresh);
}
