"""Analyze per-request raw metrics; four CPU ablations are not native/CPU equivalence gates."""
import argparse,csv,json,statistics,math,collections,hashlib
from pathlib import Path

def read(p):
 with p.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def stats(v):
 v=sorted(v)
 if not v:return None
 def pct(p):
  t=(len(v)-1)*p;i=int(t);return v[i]+(v[min(i+1,len(v)-1)]-v[i])*(t-i)
 return dict(n=len(v),min=v[0],max=v[-1],mean=statistics.mean(v),median=statistics.median(v),p95=pct(.95),p99=pct(.99),std=statistics.stdev(v) if len(v)>1 else 0)

def main():
 p=argparse.ArgumentParser();p.add_argument('--raw',type=Path,nargs='+',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 a.output.mkdir(parents=True,exist_ok=False);reports=[];sensor_reports=[];errors=[];files={};point_counts={};world_sets={}
 for raw in a.raw:
  manifest=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'));mode=manifest['mode']
  auto=json.loads((raw/'automation/index.json').read_text(encoding='utf-8-sig'));receipt=json.loads((raw/'receipt.json').read_text(encoding='utf-8-sig'))
  if auto['failed'] or auto['succeeded']!=1 or not receipt['passed']:errors.append('automation/receipt '+str(raw))
  if not json.loads((raw/'gpu-idle-gate.json').read_text(encoding='utf-8-sig'))['passed']:errors.append('GPU idle '+str(raw))
  boundaries={b['phase']:b for b in read(raw/'phase-boundaries.csv')};metrics=read(raw/'capture-metrics.csv');groups=collections.defaultdict(list);keys=set()
  if len(boundaries)!=12:errors.append('expected 12 phases '+mode)
  for r in metrics:
   key=(r['world_id'],r['sensor_id'],r['sequence'])
   if key in keys:errors.append('duplicate capture metric '+str(key))
   keys.add(key)
   phase=r['tag'].rsplit('_',1)[0]+'_';groups[phase].append(r)
  world_sets[mode]=len({r['world_id'] for r in metrics})
  if world_sets[mode]!=(1 if mode=='keep' else 12):errors.append('World lifecycle '+mode)
  for phase,b in boundaries.items():
   repeat=int(phase.split('_r')[1].split('_')[0]);case=phase.split('_r')[1].split('_')[1]
   rows=groups[phase];begin=float(b['measure_start_seconds']);end=float(b['measure_end_seconds'])
   if abs(end-begin-30)>1e-6 or len(rows)!=4000:errors.append('phase window/request count '+phase)
   normal=[r for r in rows if begin<=float(r['requested_seconds'])<end]
   completed=[r for r in normal if r['status']=='completed'];drop=[r for r in normal if r['status']=='busy_drop'];failed=[r for r in rows if r['status'] not in ('completed','busy_drop')]
   if failed:errors.append('failed capture '+phase)
   if not completed:errors.append('no completed captures '+phase);continue
   # Each shared batch timing is repeated for all sensors. Count it once by logical sequence.
   batches=collections.defaultdict(list)
   for r in completed:batches[r['sequence']].append(r)
   if any(len(v)!=10 for v in batches.values()):errors.append('incomplete unified batch '+phase)
   batch_latency=[(max(float(x['ready_seconds']) for x in batch)-min(float(x['requested_seconds']) for x in batch))*1000 for batch in batches.values()]
   timings={k:stats([float(batch[0][k]) for batch in batches.values()]) for k in ('prepare_ms','queue_ms','execute_ms','submit_ms','completion_ms','native_wait_ms','readback_ms','postprocess_ms','publish_ms')}
   for r in completed:
    k=r['guid'];point_counts.setdefault(k,set()).add(int(r['points']))
   record=dict(world_mode=mode,repeat=repeat,case=case,run_id=raw.name,phase=phase,world_id=b['world_id'],requests=len(normal),completed=len(completed),busy_drop=len(drop),failed=len(failed),drop_percent=100*len(drop)/len(normal),warmup_requests=sum(float(r['requested_seconds'])<begin for r in rows),late_requests=sum(float(r['requested_seconds'])>=end for r in rows),latency_ms=stats(batch_latency),timings=timings,total_points_per_batch=stats([sum(int(r['points']) for r in batch) for batch in batches.values()]),completed_scans_per_second=len(completed)/30)
   reports.append(record)
   for sensor in sorted({r['sensor_id'] for r in normal},key=int):
    sr=[r for r in normal if r['sensor_id']==sensor];sc=[r for r in sr if r['status']=='completed'];sd=sum(r['status']=='busy_drop' for r in sr)
    sensor_reports.append(dict(world_mode=mode,repeat=repeat,case=case,sensor_id=int(sensor),requests=len(sr),completed=len(sc),busy_drop=sd,drop_percent=100*sd/len(sr),latency_ms=stats([(float(r['ready_seconds'])-float(r['requested_seconds']))*1000 for r in sc])))
  for name in ('capture-metrics.csv','phase-boundaries.csv','request-schedule.csv','manifest.json','receipt.json','gpu-telemetry.csv'):
   files[str(raw/name)]=hashlib.sha256((raw/name).read_bytes()).hexdigest()
 if any(len(v)!=1 for v in point_counts.values()):errors.append('post-noise changed per-sensor hit count across conditions')
 for r in reports:
  off=next(o for o in reports if (o['world_mode'],o['repeat'],o['case'])==(r['world_mode'],r['repeat'],'off'))
  r['off_relative_percent']={k:100*(r['latency_ms'][k]/off['latency_ms'][k]-1) for k in ('median','p95','mean')}
  r['postprocess_median_delta_ms']=r['timings']['postprocess_ms']['median']-off['timings']['postprocess_ms']['median']
  r['drop_delta_percentage_points']=r['drop_percent']-off['drop_percent']
 summary=[]
 for mode in sorted({r['world_mode'] for r in reports}):
  for case in ('off','hitpoint','distance','both'):
   group=[r for r in reports if r['world_mode']==mode and r['case']==case]
   summary.append(dict(world_mode=mode,case=case,repeats=len(group),batch_latency_median_ms=statistics.mean(r['latency_ms']['median'] for r in group),batch_latency_p95_ms=statistics.mean(r['latency_ms']['p95'] for r in group),postprocess_median_ms=statistics.mean(r['timings']['postprocess_ms']['median'] for r in group),latency_median_repeat_range_ms=[min(r['latency_ms']['median'] for r in group),max(r['latency_ms']['median'] for r in group)],postprocess_repeat_range_ms=[min(r['timings']['postprocess_ms']['median'] for r in group),max(r['timings']['postprocess_ms']['median'] for r in group)],drop=sum(r['busy_drop'] for r in group),requests=sum(r['requests'] for r in group),median_delta_percent_range=[min(r['off_relative_percent']['median'] for r in group),max(r['off_relative_percent']['median'] for r in group)]))
 result=dict(passed_data_integrity=not errors,errors=errors,scope='10-sensor unified async OFF/Hitpoint/Distance/Both CPU ablation; latency is request to native-publish-ready; readback includes GPU wait; postprocess includes remapping/conversion; no native-equivalence, rendering-FPS, full visual or Sim-to-Real verdict',summary=summary,phases=reports,sensors=sensor_reports,world_counts=world_sets,constant_point_counts_per_guid={k:sorted(v) for k,v in point_counts.items()},raw_sha256=files)
 (a.output/'analysis.json').write_text(json.dumps(result,indent=2),encoding='utf8')
 for name,rows in [('summary.csv',summary),('phase-summary.csv',[dict(world_mode=r['world_mode'],repeat=r['repeat'],case=r['case'],requests=r['requests'],completed=r['completed'],drop=r['busy_drop'],median_ms=r['latency_ms']['median'],p95_ms=r['latency_ms']['p95'],postprocess_median_ms=r['timings']['postprocess_ms']['median'],delta_median_percent=r['off_relative_percent']['median'],delta_p95_percent=r['off_relative_percent']['p95']) for r in reports])]:
  with (a.output/name).open('x',encoding='utf-8-sig',newline='') as f:w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
 import matplotlib;matplotlib.use('Agg')
 import matplotlib.pyplot as plt
 modes=sorted({r['world_mode'] for r in reports});fig,axes=plt.subplots(2,len(modes),figsize=(6*len(modes),7),squeeze=False)
 labels=['OFF','Hitpoint','Distance','Both'];colors=['#64748b','#2563eb','#16a34a','#ea580c']
 for col,mode in enumerate(modes):
  group=[next(r for r in summary if r['world_mode']==mode and r['case']==case) for case in ('off','hitpoint','distance','both')]
  for row,key,range_key,title in [(0,'batch_latency_median_ms','latency_median_repeat_range_ms','Capture latency median'),(1,'postprocess_median_ms','postprocess_repeat_range_ms','CPU postprocess median')]:
   vals=[r[key] for r in group];lo=[r[key]-r[range_key][0] for r in group];hi=[r[range_key][1]-r[key] for r in group]
   ax=axes[row,col];ax.bar(labels,vals,color=colors,yerr=[lo,hi],capsize=5);ax.set_title(f'{mode}: {title}');ax.set_ylabel('ms');ax.grid(axis='y',alpha=.2)
   for i,v in enumerate(vals):ax.text(i,v+hi[i],f'{v:.3f}',ha='center',va='bottom',fontsize=9)
 fig.suptitle('Unified async: 10 sensors / 12,240 rays / 10 Hz\n10 s warm-up + 30 s measurement x 3; bars: mean of repeat medians; whiskers: repeat range')
 fig.tight_layout(rect=(0,0,1,.91));fig.savefig(a.output/'comparison.png',dpi=170);plt.close(fig)
 print(json.dumps({'passed_data_integrity':not errors,'errors':errors,'summary':summary},indent=2))
 return 0 if not errors else 1
if __name__=='__main__':raise SystemExit(main())
