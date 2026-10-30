"""Separate API reproduction error from intended stochastic displacement and hit-set changes."""
import argparse,csv,json,math,collections,statistics
from pathlib import Path
import numpy as np

def csvrows(p):
 with p.open(encoding='utf-8-sig',newline='') as f:yield from csv.DictReader(f)
def main():
 p=argparse.ArgumentParser();p.add_argument('--raw',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(exist_ok=False,parents=True)
 raw_meta=json.loads((a.raw/'combined-accuracy.json').read_text(encoding='utf-8-sig'))
 cells={};quantiles=collections.defaultdict(list);bad=0
 for r in csvrows(a.raw/'combined-accuracy-points.csv'):
  key=tuple(int(r[k]) for k in ('sensors','repeat','ray_on','post','sensor'))
  cell=cells.setdefault(key,dict(n=0,shared=0,sum_displacement=0.,sum_squares=0.,max_displacement=0.,entity_changed=0,max_xyz_error=0.,max_distance_error=0.))
  xyzerr=float(r['reference_xyz_error_m']);derr=float(r['reference_distance_error_m']);delta=float(r['zero_displacement_m']);shared=int(r['zero_shared'])
  if not all(math.isfinite(float(r[k])) for k in ('x_m','y_m','z_m','distance_m')):bad+=1
  cell['n']+=1;cell['shared']+=shared;cell['entity_changed']+=int(r['entity_changed'])==1
  cell['max_xyz_error']=max(cell['max_xyz_error'],xyzerr);cell['max_distance_error']=max(cell['max_distance_error'],derr)
  if shared:cell['sum_displacement']+=delta;cell['sum_squares']+=delta*delta;cell['max_displacement']=max(cell['max_displacement'],delta);quantiles[key].append(delta)
 results=[]
 for key,c in sorted(cells.items()):
  count,repeat,ray_on,post,sensor=key;base=cells[(count,repeat,0,0,sensor)]
  c=dict(c,sensors=count,repeat=repeat,ray_on=ray_on,post=post,sensor=sensor,added_hits=c['n']-c['shared'],lost_hits=base['n']-c['shared'],zero_reference_hits=base['n'],displacement_rmse_m=math.sqrt(c['sum_squares']/c['shared']) if c['shared'] else None,displacement_mean_m=c['sum_displacement']/c['shared'] if c['shared'] else None,entity_changed_fraction=c['entity_changed']/c['shared'] if c['shared'] else None)
  if not ray_on and (c['added_hits'] or c['lost_hits']):bad+=1
  if sensor==(3 if count==4 else 9) and (c['added_hits'] or c['lost_hits'] or c['max_displacement']):bad+=1
  results.append(c)
 angle_cells=collections.defaultdict(list);seen=set();duplicate_angles=0
 for r in csvrows(a.raw/'combined-ray-angles.csv'):
  repeat,sensor,ray=int(r['repeat']),int(r['sensor']),int(r['ray']);key=(int(r['seed']),r['guid'],int(r['capture']),ray)
  if key in seen:duplicate_angles+=1
  seen.add(key)
  for axis,k in enumerate(('h_rad','v_rad')):angle_cells[(repeat,sensor,axis)].append(math.degrees(float(r[k])))
 angles=[]
 for key,values in sorted(angle_cells.items()):
  repeat,sensor,axis=key;v=np.array(values);sigma=[.1,3,10,0][sensor//3];mean=float(v.mean());std=float(v.std(ddof=1))
  passed=len(v)>=10000 and (np.all(v==0) if sigma==0 else abs(mean)<=.05*sigma and abs(std/sigma-1)<=.05)
  angles.append(dict(repeat=repeat,sensor=sensor,axis=axis,n=len(v),sigma_deg=sigma,observed_mean_deg=mean,observed_std_deg=std,passed=bool(passed)))
 summary=[]
 for ray_on in (0,1):
  for post in range(4):
   for group in range(3):
    g=[r for r in results if r['sensors']==10 and r['ray_on']==ray_on and r['post']==post and r['sensor']//3==group]
    shared=sum(r['shared'] for r in g);baseline=sum(r['zero_reference_hits'] for r in g);values=np.concatenate([np.asarray(quantiles[(r['sensors'],r['repeat'],r['ray_on'],r['post'],r['sensor'])]) for r in g])
    summary.append(dict(ray_on=ray_on,post=post,group=group,points=sum(r['n'] for r in g),shared=shared,added=sum(r['added_hits'] for r in g),lost=sum(r['lost_hits'] for r in g),lost_percent=100*sum(r['lost_hits'] for r in g)/baseline,displacement_median_m=float(np.median(values)),displacement_p95_m=float(np.quantile(values,.95)),displacement_rmse_m=math.sqrt(sum(r['sum_squares'] for r in g)/shared),mean_displacement_m=sum(r['sum_displacement'] for r in g)/shared,max_displacement_m=max(r['max_displacement'] for r in g),entity_changed_percent=100*sum(r['entity_changed'] for r in g)/shared,max_reference_xyz_error_m=max(r['max_xyz_error'] for r in g),max_reference_distance_error_m=max(r['max_distance_error'] for r in g)))
 report=dict(passed=bad==0 and duplicate_angles==0 and all(x['passed'] for x in angles) and raw_meta['max_xyz_error_m']<=.001 and raw_meta['max_distance_error_m']<=.001 and raw_meta['max_ray_pose_error']==0,scope='Actual unified CPU vs independently traced identical canonical rays plus CPU reference; displacement relative to zero is intentional model effect, not reproduction error; FIRST only',raw_metadata=raw_meta,invalid_or_invariant_errors=bad,duplicate_original_ray_keys=duplicate_angles,unique_original_ray_keys=len(seen),angular_cells=angles,per_sensor_cells=results,group_summary=summary)
 (a.output/'analysis.json').write_text(json.dumps(report,indent=2),encoding='utf8')
 with (a.output/'accuracy-summary.csv').open('x',encoding='utf-8-sig',newline='') as f:w=csv.DictWriter(f,fieldnames=list(summary[0]));w.writeheader();w.writerows(summary)
 import matplotlib;matplotlib.use('Agg')
 import matplotlib.pyplot as plt
 fig,axs=plt.subplots(1,2,figsize=(12,4));labels=['OFF','HP','D','HP+D'];colors=['#2563eb','#ea580c','#16a34a'];x=np.arange(4)
 for group,color in enumerate(colors):
  for ray_on,style in ((0,'--'),(1,'-')):
   vals=[next(r for r in summary if r['group']==group and r['post']==post and r['ray_on']==ray_on)['displacement_rmse_m'] for post in range(4)]
   axs[0].plot(x,np.maximum(vals,1e-7),style,marker='o',color=color,label=f'Group {"ABC"[group]}, AR {ray_on}')
 vals=[next(r for r in summary if r['group']==g and r['post']==0 and r['ray_on']==1)['lost_percent'] for g in range(3)]
 axs[1].bar(['A: 0.1 deg','B: 3 deg','C: 10 deg'],vals,color=colors);axs[1].set_ylabel('Lost zero-hit rays (%)')
 axs[0].set_xticks(x,labels);axs[0].set_yscale('log');axs[0].set_ylabel('XYZ displacement RMSE from zero (m)');axs[0].legend(fontsize=8);axs[0].grid(alpha=.2)
 fig.suptitle('Angular-ray changes intersections; post-hit models move existing hits\nThese are intended noise effects, not API reproduction errors');fig.tight_layout();fig.savefig(a.output/'combined-accuracy.png',dpi=170);plt.close(fig)
 print(json.dumps(dict(passed=report['passed'],metadata=raw_meta,unique_keys=len(seen),summary=summary),indent=2));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
