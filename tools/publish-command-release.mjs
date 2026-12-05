// Run only on an explicit publication request. Credentials stay in memory and
// go solely to the authenticated GitHub API; never log helper stdout or tokens.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {spawnSync} from 'node:child_process';
const version=process.argv[2];
if(!/^bismarck-v\d+\.\d+$/.test(version||''))throw Error('Pass an existing versioned release directory');
const folder=path.join('releases',version),repo='BurimBasic/Ships';
const binary=fs.readFileSync(path.join(folder,'BISMARCK.COM'));
const expected=fs.readFileSync(path.join(folder,'SHA256SUMS'),'utf8').trim().split(/\s/)[0];
if(crypto.createHash('sha256').update(binary).digest('hex')!==expected.toLowerCase())throw Error('Release checksum differs');
for(const line of fs.readFileSync(path.join(folder,'SHA256SUMS'),'utf8').trim().split(/\r?\n/)){
 const match=line.match(/^([0-9a-f]{64})\s+([^/\\]+)$/i);
 if(!match||crypto.createHash('sha256').update(fs.readFileSync(path.join(folder,match[2]))).digest('hex')!==match[1].toLowerCase())throw Error('Release asset checksum differs');
}
const c=spawnSync('git',['credential','fill'],{input:'protocol=https\nhost=github.com\n\n',encoding:'utf8',env:{...process.env,GIT_TERMINAL_PROMPT:'0'}});
const token=c.stdout?.split(/\r?\n/).find(s=>s.startsWith('password='))?.slice(9);
if(c.status||!token)throw Error('No GitHub publishing credential available');
const headers={Authorization:`Bearer ${token}`,Accept:'application/vnd.github+json','X-GitHub-Api-Version':'2022-11-28','User-Agent':'Ships-release'};
const api=async(url,method='GET',body)=>{
 const response=await fetch(url,{method,headers:{...headers,...(body?{'Content-Type':'application/json'}:{})},body:body?JSON.stringify(body):undefined});
 if(!response.ok)throw Error(`GitHub API ${response.status} for ${method} ${new URL(url).pathname}`);
 return response.json();
};
const root=`https://api.github.com/repos/${repo}`,tag=version;
let response=await fetch(`${root}/releases/tags/${tag}`,{headers});
let release;
if(response.status===404){
 release=await api(`${root}/releases`,'POST',{tag_name:tag,name:`BISMARCK COMMAND ${version.replace('bismarck-','')}`,body:fs.readFileSync(path.join(folder,'RELEASE-NOTES.md'),'utf8'),draft:true,prerelease:false});
}else if(response.ok){release=await response.json();}else throw Error(`Release lookup ${response.status}`);
const assets=await api(`${root}/releases/${release.id}/assets`);
for(const name of ['BISMARCK.COM','SHA256SUMS','source-backup.zip','dosbox-evidence.zip','README.md','TESTING.md']){
 if(assets.some(a=>a.name===name)){console.log(`Retained asset ${name}`);continue;}
 const url=release.upload_url.replace(/\{.*$/,'')+'?name='+encodeURIComponent(name);
 const body=fs.readFileSync(path.join(folder,name));
 const uploaded=await fetch(url,{method:'POST',headers:{...headers,'Content-Type':'application/octet-stream'},body});
 if(!uploaded.ok)throw Error(`Asset upload ${name}: ${uploaded.status}`);
 console.log(`Uploaded ${name}`);
}
if(release.draft)release=await api(`${root}/releases/${release.id}`,'PATCH',{draft:false});
console.log(release.html_url);
