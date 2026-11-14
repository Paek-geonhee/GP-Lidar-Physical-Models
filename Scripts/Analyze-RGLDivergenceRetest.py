"""Whole-latency analysis from actual request/completion timestamps; failures remain results."""
import argparse
import csv
import json
import math
from pathlib import Path
import statistics


def stats(values):
    if not values:
        return None
    values=sorted(values)
    return dict(n=len(values),min=min(values),max=max(values),mean=statistics.mean(values),median=statistics.median(values),
                p95=values[math.ceil(.95*len(values))-1],p99=values[math.ceil(.99*len(values))-1],sd=statistics.pstdev(values))


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--raw',type=Path,required=True)
    args=parser.parse_args()
    def load(name):
        return json.loads((args.raw/name).read_text(encoding='utf-8-sig'))
    def rows(name):
        with (args.raw/name).open(encoding='utf-8-sig',newline='') as stream:
            return list(csv.DictReader(stream))
    manifest=load('manifest.json')
    captures=rows('captures.csv');requests=rows('requests.csv');boundaries=rows('boundaries.csv')
    errors=[];phases=[]
    expected=manifest['repeats'] if manifest.get('meshCpuProfile') else (3 if manifest['gate'] or manifest.get('profile') else 9)
    if len(boundaries)!=expected:errors.append('phase count mismatch')
    if manifest.get('meshCpuProfile') and any(not b['phase'].endswith('route2') for b in boundaries):
        errors.append('mesh CPU profile must contain only the integrated CPU route')
    seen=set()
    for capture in captures:
        key=tuple(capture[k] for k in ('world_id','guid','sequence'))
        if key in seen:errors.append('duplicate capture identity')
        seen.add(key)
    for boundary in boundaries:
        phase=boundary['phase'];begin=float(boundary['measure_start']);end=float(boundary['measure_end']);duration=end-begin
        all_phase=[c for c in captures if c['phase']==phase]
        cohort=[c for c in all_phase if begin<=float(c['requested_seconds'])<end]
        reqs=[r for r in requests if r['phase']==phase and begin<=float(r['actual_seconds'])<end]
        if len(all_phase)!=manifest['sensors']*len([r for r in requests if r['phase']==phase]):errors.append(phase+': request accounting mismatch')
        done=[c for c in cohort if c['status']=='completed'];failed=[c for c in cohort if c['status']=='failed'];dropped=[c for c in cohort if c['status']=='busy_drop']
        if failed:errors.append(phase+': capture failed')
        if not done:errors.append(phase+': no completed scans')
        latency=[1000*(float(c['ready_seconds'])-float(c['requested_seconds'])) for c in done]
        if any(not math.isfinite(x) or x<0 for x in latency):errors.append(phase+': invalid latency')
        groups={}
        for c in all_phase:groups.setdefault(c['sequence'],[]).append(c)
        batch_lat=[];batch_done_window=0
        for group in groups.values():
            if len(group)!=manifest['sensors']:errors.append(phase+': incomplete batch identity')
            start=min(float(c['requested_seconds']) for c in group)
            if all(c['status']=='completed' for c in group):
                ready=max(float(c['ready_seconds']) for c in group)
                if begin<=start<end:batch_lat.append(1000*(ready-start))
                if begin<=ready<end:batch_done_window+=1
        stages={k:stats([float(c[k]) for c in done]) for k in ('prepare_ms','queue_ms','execute_ms','submit_ms','readback_ms','postprocess_ms','publish_ms','graph_prepare_ms','query_input_ms','query_submit_ms','query_wait_ms','query_readback_ms','query_map_ms','query_destroy_ms','divergence_build_ms','divergence_select_ms','native_post_noise_ms','query_batches','submitted_rays','points')}
        stages['worker_dispatch_wait_ms']=stats([1000*(float(c['worker_start'])-float(c['snapshot_end'])) for c in done])
        for key in ('mesh_validate_ms','mesh_bounds_ms','mesh_traverse_ms','mesh_sort_ms','mesh_clip_ms','mesh_emit_ms','mesh_visited_nodes','mesh_visited_triangles','mesh_clipped_triangles','mesh_nonempty_clips','mesh_proposals'):
            stages[key]=stats([float(c[key]) for c in done])
        stages['first_native_lock_wait_ms']=stats([1000*(float(c['native_acquired'])-float(c['worker_start'])) for c in done])
        span_keys=('query_gpu_span_ms','query_cpu_ms','probe_gpu_span_ms','supplemental_gpu_span_ms','publish_gpu_span_ms','publish_cpu_ms')
        if done and all(k in done[0] for k in span_keys) and not manifest['coarseOnly']:
            for k in span_keys:
                stages[k]=stats([float(c[k]) for c in done])
            for c in done:
                if any(not math.isfinite(float(c[k])) or float(c[k])<0 for k in span_keys):errors.append(phase+': invalid service span')
                if float(c['query_gpu_span_ms'])<=0 or float(c['publish_gpu_span_ms'])<=0:errors.append(phase+': missing service span')
                if abs(float(c['publish_ms'])-float(c['publish_gpu_span_ms'])-float(c['publish_cpu_ms']))>.001:errors.append(phase+': publish partition mismatch')
                if phase.endswith('route2'):
                    if abs(float(c['readback_ms'])-float(c['query_gpu_span_ms'])-float(c['query_cpu_ms']))>.001:errors.append(phase+': query partition mismatch')
                    if abs(float(c['query_gpu_span_ms'])-float(c['probe_gpu_span_ms'])-float(c['supplemental_gpu_span_ms']))>.001:errors.append(phase+': query pass sum mismatch')
        # Manager request timestamps are authoritative, not the pre-dispatch harness timestamp.
        ordered_groups=sorted(groups.values(),key=lambda g:min(float(c['requested_seconds']) for c in g))
        phase_dispatches=[r for r in requests if r['phase']==phase]
        request_pairs=[(min(float(c['requested_seconds']) for c in group),dispatch)
                       for group,dispatch in zip(ordered_groups,phase_dispatches)]
        actual=[t for t,r in request_pairs if begin<=t<end]
        jitter=[1000*(t-float(r['nominal_seconds'])) for t,r in request_pairs if begin<=t<end]
        route=int(phase.rsplit('route',1)[1])
        originals=manifest['sensors']*1224
        for c in done:
            submitted=int(c['submitted_rays']);batches=int(c['query_batches'])
            if route!=2 and (submitted!=originals or batches!=1):
                errors.append(phase+': native path input/query count mismatch')
            if route==2 and manifest['variant']==1 and (submitted!=58*originals or batches!=1):
                errors.append(phase+': CPU fixed58 path input/query count mismatch')
            if route==2 and manifest['variant']==2:
                mesh_budget=manifest.get('meshBudget',-1)
                mesh_experiment=mesh_budget>=0 or manifest.get('meshPath','legacy')!='legacy'
                expected_batches=1+int(submitted>originals) if mesh_experiment else 2
                if (submitted<originals or batches!=expected_batches or
                        (mesh_budget>=0 and submitted>originals*(1+mesh_budget))):
                    errors.append(phase+': CPU mesh path input/query count mismatch')
        detailed_keys=('query_input_ms','query_map_ms','query_destroy_ms',
                       'mesh_validate_ms','mesh_bounds_ms','mesh_traverse_ms','mesh_sort_ms','mesh_clip_ms','mesh_emit_ms',
                       'mesh_visited_nodes','mesh_visited_triangles','mesh_clipped_triangles','mesh_nonempty_clips','mesh_proposals')
        if manifest['coarseOnly'] or route!=2:
            for key in detailed_keys:stages[key]=None
        if route==2 and manifest['coarseOnly']:
            for key in ('graph_prepare_ms','query_submit_ms','query_wait_ms','query_readback_ms'):stages[key]=None
        if route!=2:
            for key in ('divergence_build_ms','divergence_select_ms','native_post_noise_ms'):stages[key]=None
        if manifest['variant']==1:
            for key in detailed_keys:
                if key.startswith('mesh_'):stages[key]=None
        completed_in_window=sum(c['status']=='completed' and begin<=float(c['ready_seconds'])<end for c in all_phase)
        phases.append(dict(phase=phase,worldId=boundary['world_id'],route=route,measureSeconds=duration,
                           requests=len(cohort),accepted=len(done)+len(failed),completed=len(done),failed=len(failed),busyDropped=len(dropped),
                           busyDropRate=len(dropped)/len(cohort) if cohort else None,
                           nominalBatchSlots=round(duration*10),actualBatchRequests=len(actual),unissuedNominalSlots=max(0,round(duration*10)-len(actual)),
                           actualRequestHz=len(actual)/duration,completedScansPerSecond=completed_in_window/duration,completedBatchesPerSecond=batch_done_window/duration,
                           wholeSensorLatencyMs=stats(latency),wholeBatchLatencyMs=stats(batch_lat),requestLatenessMs=stats(jitter),
                           requestIntervalMs=stats([1000*(b-a) for a,b in zip(actual,actual[1:])]),stages=stages))
    resources=[]
    for line in (args.raw/'resources.jsonl').read_text(encoding='utf-8').splitlines():
        resources.append(json.loads(line))
    result=dict(rawAccountingPassed=not errors,errors=sorted(set(errors)),phases=phases,
                idlePolicy=manifest.get('idlePolicy',{'id':'strict-v1','aggregation':'max','cpuLimitPercent':15,'gpuLimitPercent':5}),
                comparisonCohort=manifest.get('comparisonCohort','DVG-RETEST-12/strict-v1'),
                resourceScope='whole-run system observations, not per-capture or RGL-only allocations',
                resources={k:stats([r[k] for r in resources]) for k in ('cpuPercent','gpuPercent','gpuMemoryMiB')},
                actualGpuLaunchCount=None,perCapturePeakRGLVRAM=None,externalSubscriberLatency=None,
                notes=['ready-request is full native-publish completion latency; no sum of overlapping timing fields',
                       'compare Native/CPU repetitions within the same idlePolicy cohort; do not pool strict-v1 and relaxed-v2',
                       'queue_ms overlaps first lock wait; use boundary-derived dispatch/lock waits',
                       'native query_readback_ms may include completion wait unless separate query_wait_ms is populated',
                       'no backdated catch-up requests; missed GT scheduling slots explicitly reported',
                       'performance/accuracy verdict is separate from raw accounting pass',
                       'route0 U-Z, route1 direct U-N, route2 U-C; native and CPU divergence mutually exclusive'])
    result['serviceSpanDefinition']='GPU service: immediately before graph_run to final result field copy; includes host/native work, waiting and transfers, not kernel occupancy. Publisher span ends at native completion yield. CPU partition is elapsed wall time outside these spans, not OS thread CPU time.'
    result['singleRepeatDiagnostic']=manifest.get('repeats')==1 and not manifest.get('gate')
    with (args.raw/'analysis.json').open('x',encoding='utf-8') as stream:json.dump(result,stream,indent=2)
    print(json.dumps({'rawAccountingPassed':not errors,'errors':result['errors'],'phases':[{'phase':p['phase'],'latencyMeanMs':p['wholeSensorLatencyMs']['mean'] if p['wholeSensorLatencyMs'] else None,'requestHz':p['actualRequestHz'],'drop':p['busyDropRate'],'unissued':p['unissuedNominalSlots']} for p in phases]}))
    return 0 if not errors else 1


if __name__=='__main__':
    raise SystemExit(main())
