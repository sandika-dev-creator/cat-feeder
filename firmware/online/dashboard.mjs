const form=`<form id="access" class="card" hidden>
<h2 id="loginTitle">Welcome back</h2>
<p class="sub" id="loginHelp"></p>
<div id="setupRow" hidden><label for="ownerKey">Original owner key</label>
<input id="ownerKey" type="password" maxlength="64" autocomplete="off" placeholder="Paste the second key"></div>
<label for="password">Password</label>
<input id="password" type="password" required autocomplete="current-password">
<div id="repeatRow" hidden><label for="repeat">Confirm password</label>
<input id="repeat" type="password" autocomplete="new-password"></div>
<p id="loginMessage" role="status"></p>
<button id="loginButton" type="submit">Log in</button>
<button type="button" class="small" id="resetLogin">Forgot password?</button>
<p class="sub">This browser stays signed in. Use Settings → Log out on shared devices.</p>
</form>`;

const browserAuth=String.raw`(function(){
  sessionStorage.removeItem('feederOwner');
  const message=t=>$('loginMessage').textContent=t;
  let salt,first,setup;
  async function auth(path,fields={}){
    const res=await fetch('/auth/'+path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(fields)});
    return res.json();
  }
  function show(create){
    setup=create;
    $('setupRow').hidden=$('repeatRow').hidden=!setup;
    $('loginTitle').textContent=setup?(first?'Create your password':'Reset your password'):'Welcome back';
    $('loginHelp').textContent=setup?'Use your saved OWNER_KEY once and choose a password. This signs out other devices.':'Enter your feeder password.';
    $('password').autocomplete=setup?'new-password':'current-password';
    $('loginButton').textContent=setup?'Save password':'Log in';
    $('resetLogin').hidden=first;
    $('resetLogin').textContent=setup?'Back to login':'Forgot password?';
    $('access').reset();
    message('');
  }
  function ready(){
    key=true;
    $('access').reset();
    navigate();
    connection(false);
    load();
  }
  $('resetLogin').onclick=()=>show(!setup);
  $('access').onsubmit=async e=>{
    e.preventDefault();
    if(!salt)return location.reload();
    const password=$('password').value;
    const owner=$('ownerKey').value.trim();
    if(setup&&(!/^[a-f0-9]{64}$/.test(owner)))return message('Enter the original 64-character owner key.');
    if(setup&&password!==$('repeat').value)return message('The passwords do not match.');
    $('loginButton').disabled=$('resetLogin').disabled=true;
    try{
      message('Checking…');
      const bytes=s=>new TextEncoder().encode(s);
      const base=await crypto.subtle.importKey('raw',bytes(password),'PBKDF2',false,['deriveBits']);
      const bits=await crypto.subtle.deriveBits({name:'PBKDF2',hash:'SHA-256',iterations:600000,salt:bytes(salt)},base,256);
      const proof=Array.from(new Uint8Array(bits),n=>n.toString(16).padStart(2,'0')).join('');
      const j=await auth(setup?'setup':'login',setup?{proof,owner}:{proof});
      if(j.ok)ready();else message(j.msg||'Please try again.');
    }catch{message('Could not sign in. Check your connection.')}
    finally{$('loginButton').disabled=$('resetLogin').disabled=false}
  };
  window.lock=async()=>{
    try{if((await auth('logout')).ok)return location.replace('/')}catch{}
    toast('Logout failed. Check your connection and retry.');
  };
  auth('session').then(j=>{
    if(j.ok)return ready();
    if(!j.salt)throw Error();
    salt=j.salt;first=j.setup;
    show(first);navigate();
  }).catch(()=>{
    $('access').hidden=false;
    $('loginTitle').textContent='Connection unavailable';
    $('loginHelp').textContent='Reload to retry.';
    $('loginButton').disabled=true;
  });
})();`;

// Serve the password UI only on the HTTPS dashboard. The ESP32 still
// serves its small direct-access page and uses the existing device key.
export function dashboard(html){
  const out=html.replace(/<div id="access"[\s\S]*?<nav /,form+'\n<nav ')
    .replace("let key=online?sessionStorage.getItem('feederOwner')||'':'',","let key=false,")
    .replace("  $('access').hidden=!online||!!key;",`  $('access').hidden=!!key;
  document.querySelector('nav').hidden=!key;`)
    .replace(/function unlock\(\)[\s\S]*?async function pair/, 'async function pair')
    .replace("  if(online) opts.headers={...opts.headers,Authorization:'Bearer '+key};",'')
    .replace("lock();throw Error('key')","key=false;location.reload();throw Error('login')")
    .replace('<button class="remote" onclick="lock()">Forget owner key</button>','')
    .replace('<section id="settings" hidden><h2>Settings</h2>','<section id="settings" hidden><div class="row"><h2>Settings</h2><button class="small" onclick="lock()">Log out</button></div>')
    .replace('navigate();connection(false);load();setInterval',()=>`navigate();connection(false);$('access').hidden=true;${browserAuth}setInterval`);
  return out;
}
