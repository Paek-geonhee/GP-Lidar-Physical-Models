"""Package reproducible, case-oriented statistics for the presentation."""
import csv,json,statistics
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];RAW=ROOT/'Artifacts/NoiseRuntime'
RUNS={'accuracy':'three-accuracy-20261025-01','keep':'three-rendered-keep-20261025-01','recreate':'three-rendered-recreate-20261025-01'}
def read(run,file='three-analysis.json'):return json.loads((RAW/run/file).read_text(encoding='utf-8-sig'))
accuracy=read(RUNS['accuracy']);performance=[read(RUNS[x]) for x in ('keep','recreate')]
conditions=[c for p in performance for c in p['conditions']];assert len(conditions)==18
manifests=[read(r,'manifest.json') for r in RUNS.values()];assert len({m['mapSha256'] for m in manifests})==1
assert len({m['sourceHashes']['Private/Tests/RGLNoise/RGLThreeCaseTests.inl'] for m in manifests})==1
summary=[]
for case in range(1,4):
 cs=[c for c in conditions if c['case']==case];assert len(cs)==6
 latency_n=sum(c['cycle_latency_ms']['n'] for c in cs if c['cycle_latency_ms'])
 mean=sum(c['cycle_latency_ms']['n']*c['cycle_latency_ms']['mean'] for c in cs if c['cycle_latency_ms'])/latency_n
 frame_n=sum(c['frame_ms']['n'] for c in cs);frame_ms=sum(c['frame_ms']['mean']*c['frame_ms']['n'] for c in cs)
 summary.append({'case':case,'cycle_mean_ms':mean,'cycle_mean_repeat_std_ms':statistics.stdev(c['cycle_latency_ms']['mean'] for c in cs),'p95_min_ms':min(c['cycle_latency_ms']['p95'] for c in cs),'p95_max_ms':max(c['cycle_latency_ms']['p95'] for c in cs),'mean_world_fps':1000*frame_n/frame_ms,'fps_repeat_std':statistics.stdev(c['actual_world_mean_fps'] for c in cs),'frame_ms_p95_min':min(c['frame_ms']['p95'] for c in cs),'frame_ms_p95_max':max(c['frame_ms']['p95'] for c in cs),'sensor_requests':sum(c['sensor_requests'] for c in cs),'completed_scans':sum(c['completed_scans'] for c in cs),'busy_drops':sum(c['busy_drops'] for c in cs),'failed':sum(c['failed'] for c in cs),'requested_cycles':sum(c['requested_cycles'] for c in cs),'complete_cycles':sum(c['complete_cycles'] for c in cs),'native_total_mean_ms':sum(c['native_total_ms']['n']*c['native_total_ms']['mean'] for c in cs)/latency_n,'prepare_total_mean_ms':sum(c['prepare_total_ms']['n']*c['prepare_total_ms']['mean'] for c in cs)/latency_n,'sensor_latency_median_min_ms':min(c['sensor_latency_ms']['median'] for c in cs),'sensor_latency_median_max_ms':max(c['sensor_latency_ms']['median'] for c in cs),'accuracy':accuracy['cases'][case-1]})
scene=sorted((RAW/RUNS['keep']).glob('scene-*.png'));assert scene
data={'root':str(ROOT).replace('\\','/'),'runs':RUNS,'summary':summary,'conditions':conditions,'accuracy':accuracy,'performance':performance,'manifest':manifests[0],'sceneImage':str(scene[0]).replace('\\','/'),'scope':'Angular-ray only, actual rendered World FPS; latency/new accuracy collection are separate runs; no claim of Sim-to-Real'}
out=ROOT/'Artifacts/Reports/ThreeCase-20261025';out.mkdir(parents=True,exist_ok=True)
with (out/'data.json').open('x',encoding='utf-8') as f:json.dump(data,f,ensure_ascii=False,indent=2)
flat=[{**{k:v for k,v in s.items() if k!='accuracy'},'profile_cells_passed':s['accuracy']['profile_cells_passed'],'profile_cells_total':s['accuracy']['cells'],'max_origin_error_m':s['accuracy']['max_origin_error_m'],'max_range_error_m':s['accuracy']['max_range_error_m'],'fidelity_passed':s['accuracy']['fidelity_passed']} for s in summary]
with (out/'case-summary.csv').open('x',encoding='utf-8-sig',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(flat[0]));w.writeheader();w.writerows(flat)
repeat=[]
for c in conditions:repeat.append({'world_mode':c['world_mode'],'repeat':c['repeat']+1,'case':c['case'],'cycle_mean_ms':c['cycle_latency_ms']['mean'],'cycle_median_ms':c['cycle_latency_ms']['median'],'cycle_p95_ms':c['cycle_latency_ms']['p95'],'mean_world_fps':c['actual_world_mean_fps'],'frame_p95_ms':c['frame_ms']['p95'],'complete_cycles':c['complete_cycles'],'requested_cycles':c['requested_cycles'],'busy_drops':c['busy_drops'],'failed':c['failed']})
with (out/'repeat-statistics.csv').open('x',encoding='utf-8-sig',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(repeat[0]));w.writeheader();w.writerows(repeat)
with (out/'accuracy-cell-statistics.csv').open('x',encoding='utf-8-sig',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(accuracy['details'][0]));w.writeheader();w.writerows(accuracy['details'])
print(json.dumps(flat,ensure_ascii=False,indent=2));print(out)
