import fs from 'node:fs/promises';
import {Presentation,PresentationFile,FileBlob} from 'file:///C:/Users/user/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/@oai/artifact-tool/dist/artifact_tool.mjs';
const root='C:/Users/user/Desktop/GP',dir=root+'/Artifacts/Reports/ThreeCase-20261025';
const final=root+'/output/pptx/GP_ThreeCase_Comparison_2026-10-25_v2.pptx';
if(process.argv.includes('--render-final')){
 const p=await PresentationFile.importPptx(await FileBlob.load(final));await fs.mkdir(dir+'/slides',{recursive:true});
 for(let i=0;i<p.slides.items.length;i++){const png=await p.export({slide:p.slides.items[i],format:'png',scale:1});await fs.writeFile(dir+'/slides/slide-'+String(i+1).padStart(2,'0')+'.png',new Uint8Array(await png.arrayBuffer()));}
 console.log('THREE_CASE_FINAL_RENDERED',p.slides.items.length);
}else{
 const p=Presentation.load(JSON.parse(await fs.readFile(dir+'/presentation.json','utf8'))),data=JSON.parse(await fs.readFile(dir+'/data.json','utf8'));
 const records=(await p.inspect({kind:'image',maxChars:10000})).ndjson.trim().split('\n').map(JSON.parse).filter(x=>x.kind==='image');
 for(const rec of records)p.resolve(rec.id).replace({blob:new Uint8Array(await fs.readFile(data.sceneImage)),contentType:'image/png'});
 await(await PresentationFile.exportPptx(p)).save(dir+'/candidate.pptx');console.log('THREE_CASE_PPTX_EXPORTED',p.slides.items.length);
}
