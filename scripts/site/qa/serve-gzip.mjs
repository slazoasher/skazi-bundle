import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { existsSync } from 'node:fs';
import { extname, join } from 'node:path';
import { gzipSync } from 'node:zlib';
const docs='C:/Work/Skazi/docs';
const types={'.html':'text/html; charset=utf-8','.css':'text/css','.js':'text/javascript','.json':'application/json','.webp':'image/webp','.png':'image/png','.jpg':'image/jpeg','.svg':'image/svg+xml','.woff2':'font/woff2','.mp4':'video/mp4','.wav':'audio/wav','.ico':'image/x-icon','.xml':'application/xml','.txt':'text/plain'};
const compressible=new Set(['.html','.css','.js','.json','.svg','.xml','.txt']);
createServer(async(req,res)=>{
 let p=decodeURIComponent(new URL(req.url,'http://localhost').pathname);if(p.endsWith('/'))p+='index.html';
 let f=join(docs,p);if(!existsSync(f)){res.writeHead(404);res.end('not found');return;}
 const type=types[extname(f)]||'application/octet-stream';
 const body=await readFile(f);
 if(compressible.has(extname(f))&&String(req.headers['accept-encoding']||'').includes('gzip')){
  const gz=gzipSync(body,{level:9});res.writeHead(200,{'content-type':type,'content-encoding':'gzip','content-length':gz.length,'cache-control':'public, max-age=600'});res.end(gz);
 }else{res.writeHead(200,{'content-type':type,'content-length':body.length,'cache-control':'public, max-age=600'});res.end(body);}
}).listen(8010,'127.0.0.1',()=>console.log('gzip server on 8010'));
