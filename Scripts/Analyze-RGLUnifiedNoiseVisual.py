"""Recompute full-pose angular statistics from pre-compact rays, including misses."""
import argparse,csv,json,math
from pathlib import Path


def analyze(raw):
    groups={}
    with (raw/'all-ray-angles.csv').open(encoding='utf-8-sig') as file:
        for row in csv.DictReader(file):
            for axis,field in enumerate(('h_deg','v_deg')):
                key=(row['mode'],int(row['repeat']),int(row['sensor']),axis)
                group=groups.setdefault(key,{'n':0,'mean':0.,'m2':0.,'max_abs':0.,'keys':set()})
                identity=(int(row['frame']),int(row['local_ray']))
                if identity in group['keys']:raise ValueError(f'Duplicate original ray: {key} {identity}')
                group['keys'].add(identity)
                value=float(row[field]);group['n']+=1;delta=value-group['mean'];group['mean']+=delta/group['n'];group['m2']+=delta*(value-group['mean']);group['max_abs']=max(group['max_abs'],abs(value))
    with (raw/'profile-summary.csv').open(encoding='utf-8-sig') as file:
        reported={(r['mode'],int(r['repeat']),int(r['sensor']),int(r['axis'])):r for r in csv.DictReader(file)}
    assert len(groups)==72 and groups.keys()==reported.keys()
    details=[]
    for key,group in sorted(groups.items()):
        row=reported[key];wanted=float(row['wanted_sigma_deg']);applied=float(row['applied_sigma_deg'])
        std=math.sqrt(group['m2']/(group['n']-1));mean=group['mean']
        assert group['n']==10098
        assert abs(std-float(row['observed_std_deg']))<1.e-8 and abs(mean-float(row['observed_mean_deg']))<1.e-8
        applied_ok=group['max_abs']<=1.e-4 if applied==0 else abs(std/applied-1)<=.05 and abs(mean)<=.05*applied
        preserved=group['max_abs']<=1.e-4 if wanted==0 else abs(std/wanted-1)<=.05 and abs(mean)<=.05*wanted
        assert applied_ok and preserved==(key[0]!='common'),(key,applied_ok,preserved)
        details.append({'mode':key[0],'repeat':key[1],'sensor':key[2],'axis':key[3],'n':group['n'],'wanted_sigma':wanted,'applied_sigma':applied,'observed_mean':mean,'observed_std':std,'preserves_requested_profile':preserved,
                        'applied_std_relative_error':abs(std/applied-1) if applied else None,'applied_mean_error_in_sigma':abs(mean)/applied if applied else None})
    with (raw/'mapping-metrics.csv').open(encoding='utf-8-sig') as file:metrics={k:float(v) for k,v in next(csv.DictReader(file)).items()}
    assert metrics['max_pose_recovery_error_deg']<=1.e-4 and metrics['max_I_C_U_C_xyz_m']<=.001 and metrics['max_I_C_U_C_distance_m']<=.001
    automation=json.loads((raw/'automation/index.json').read_text(encoding='utf-8-sig'))
    receipt=json.loads((raw/'relay-receipt.json').read_text())
    assert automation['succeeded']==1 and automation['failed']==0 and receipt['passed']
    return {'run':raw.name,'requested_sigmas_degrees':[0,.01,1,5],'common_native_sigma_degrees':.1,'cells':72,'scalar_angles':sum(r['n'] for r in details),'max_applied_std_relative_error':max(r['applied_std_relative_error'] or 0 for r in details),
            'max_applied_mean_error_in_sigma':max(r['applied_mean_error_in_sigma'] or 0 for r in details),'mapping_metrics':metrics,'requested_profile_preserved':{'reference':True,'common':False,'extension':True},
            'external_topics':len(receipt['records']),'details':details,'scope':'co-located four-sensor prototype; native common condition is a labelled heterogeneous-profile limitation diagnostic; no production adapter/performance verdict'}


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('raw',type=Path);args=parser.parse_args()
    result=analyze(args.raw)
    with (args.raw/'analysis.json').open('x',encoding='utf-8') as file:json.dump(result,file,indent=2)
    print(json.dumps({k:v for k,v in result.items() if k!='details'}))
