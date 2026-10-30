import fs from 'node:fs/promises';
import {Presentation,PresentationFile,FileBlob} from 'file:///C:/Users/user/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/@oai/artifact-tool/dist/artifact_tool.mjs';
const root='C:/Users/user/Desktop/GP';
const dir=root+'/Artifacts/Reports/NoiseRuntime-20261025';
if(process.argv.includes('--render-final')){
 const p=await PresentationFile.importPptx(await FileBlob.load(root+'/output/pptx/GP_AngularRay_Runtime_Draft_2026-10-25_v2.pptx'));
 await fs.mkdir(dir+'/slides',{recursive:true});
 for(let i=0;i<p.slides.items.length;i++){
  const png=await p.export({slide:p.slides.items[i],format:'png',scale:1});
  await fs.writeFile(dir+'/slides/slide-'+String(i+1).padStart(2,'0')+'.png',new Uint8Array(await png.arrayBuffer()));
 }
 console.log('FINAL_SLIDES_RENDERED',p.slides.items.length);
}else{
 const p=Presentation.load(JSON.parse(await fs.readFile(dir+'/presentation.json','utf8')));
 // Rehydrate session image assets when moving the structured model to file export.
 const images=(await p.inspect({kind:'image',maxChars:10000})).ndjson.trim().split('\n').map(JSON.parse).filter(x=>x.kind==='image');
 for(const image of images){const file=image.slideIndex===2?'PIE_preview.png':'RViz2_preview.png';p.resolve(image.id).replace({blob:new Uint8Array(await fs.readFile(root+'/Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02/gifs/'+file)),contentType:'image/png'});}
 await(await PresentationFile.exportPptx(p)).save(dir+'/candidate.pptx');
 console.log('SESSION_PPTX_EXPORTED',p.slides.items.length);
}
