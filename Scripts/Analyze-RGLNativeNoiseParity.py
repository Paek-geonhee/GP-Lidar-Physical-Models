"""Audit direct pinned native API versus CPU distributions. No native seed matching is assumed."""
import argparse,csv,json,math,struct,collections
from pathlib import Path
import numpy as np

def rows(path):
 with path.open(encoding='utf-8-sig',newline='') as f:yield from csv.DictReader(f)
def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
def main():
 p=argparse.ArgumentParser();p.add_argument('--raw',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
 cells=collections.defaultdict(list);unique=set();bad=0;max_geometry=0;negative=collections.Counter();max_export_z=0
 for r in rows(a.raw/'native-parity-raw.csv'):
  repeat,profile,slot,path,ray=[int(r[k]) for k in ('repeat','profile','slot','path','ray')];ran=float(r['range_m'])
  key=(repeat,profile,ran,path,slot,ray)
  if key in unique:bad+=1
  unique.add(key)
  mean=f32(.01);sigma=f32([.05,.15,.35][profile]);dmean=f32(.005);base=f32([.01,.03,.08][profile]);rise=f32(.002)
  h,v,hd,d=[float(r[k]) for k in ('h_rad','v_rad','h_distance_m','distance_m')]
  z=[(math.degrees(h)-mean)/sigma,(math.degrees(v)-mean)/sigma,(d-hd-dmean)/(base+rise*hd)]
  max_export_z=max(max_export_z,abs(z[2]-float(r['z_distance'])))
  if not all(map(math.isfinite,z)):bad+=1
  xyz=[float(r[k]) for k in ('x_m','y_m','z_m')];max_geometry=max(max_geometry,abs(math.sqrt(sum(x*x for x in xyz))-abs(d)))
  negative[path]+=d<0
  for axis,x in enumerate(z):cells[(repeat,profile,ran,path,slot,axis)].append(x)
 results=[]
 for key,values in sorted(cells.items()):
  v=np.array(values);mean=float(v.mean());std=float(v.std(ddof=1));results.append(dict(repeat=key[0],profile=key[1],range_m=key[2],path='native' if key[3]==0 else 'cpu',slot=key[4],axis=key[5],n=len(v),normalized_mean=mean,normalized_std=std,passed=len(v)==10000 and abs(mean)<=.05 and abs(std-1)<=.05))
 comparisons=[];pairs=[]
 for repeat in range(3):
  for profile in range(3):
   for ran in sorted({k[2] for k in cells}):
    for path in (0,1):
     z0=np.array(cells[(repeat,profile,ran,path,0,2)]);z1=np.array(cells[(repeat,profile,ran,path,1,2)]);corr=float(np.corrcoef(z0,z1)[0,1]);pairs.append(dict(repeat=repeat,profile=profile,range_m=ran,path=path,pair_r=corr,n=len(z0),passed=abs(corr)<=.05))
    for slot in (0,1):
     for axis in (0,1,2):
      n=np.sort(cells[(repeat,profile,ran,0,slot,axis)]);c=np.sort(cells[(repeat,profile,ran,1,slot,axis)]);support=np.sort(np.concatenate((n,c)))
      ks=float(np.max(np.abs(np.searchsorted(n,support,side='right')/len(n)-np.searchsorted(c,support,side='right')/len(c))))
      comparisons.append(dict(repeat=repeat,profile=profile,range_m=ran,slot=slot,axis=axis,normalized_mean_difference=float(n.mean()-c.mean()),std_relative_difference=float(n.std(ddof=1)/c.std(ddof=1)-1),ks=ks,wasserstein_normalized=float(np.abs(n-c).mean()),quantile_native=[float(x) for x in np.quantile(n,[.05,.5,.95])],quantile_cpu=[float(x) for x in np.quantile(c,[.05,.5,.95])]))
 geometry=list(rows(a.raw/'native-parity-geometry.csv'));policies=list(rows(a.raw/'native-parity-policies.csv'))
 report=dict(scope='API deterministic geometry and distribution fidelity; different RNG streams, not bitwise native reproduction',passed=all(r['passed'] for r in results) and all(p['passed'] for p in pairs) and bad==0 and max_geometry<=.001,distribution_cells=len(results),native_max_abs_normalized_mean=max(abs(r['normalized_mean']) for r in results if r['path']=='native'),cpu_max_abs_normalized_mean=max(abs(r['normalized_mean']) for r in results if r['path']=='cpu'),native_max_std_relative_error=max(abs(r['normalized_std']-1) for r in results if r['path']=='native'),cpu_max_std_relative_error=max(abs(r['normalized_std']-1) for r in results if r['path']=='cpu'),max_abs_pair_r=max(abs(p['pair_r']) for p in pairs),max_ks=max(c['ks'] for c in comparisons),max_between_std_relative_difference=max(abs(c['std_relative_difference']) for c in comparisons),max_between_mean_difference_sigma=max(abs(c['normalized_mean_difference']) for c in comparisons),max_geometry_m=max_geometry,max_exported_z_difference=max_export_z,negative_outputs=dict(negative),deterministic_max_xyz_m=max(float(r['xyz_error_m']) for r in geometry),deterministic_max_distance_m=max(float(r['distance_error_m']) for r in geometry),policy_differences=policies,cells=results,distribution_comparisons=comparisons,return_pairs=pairs,native_rng='uncontrolled fresh graphs; seed column is CPU experiment seed, not native RNG seed')
 (a.output/'analysis.json').write_text(json.dumps(report,indent=2),encoding='utf8')
 import matplotlib;matplotlib.use('Agg')
 import matplotlib.pyplot as plt
 fig,axs=plt.subplots(1,3,figsize=(13,4))
 for axis,label in enumerate(('Hitpoint Y angle','Hitpoint X angle','Distance residual')):
  for path,color,name in ((0,'#2563eb','Native RGL'),(1,'#ea580c','CPU')):
   data=np.concatenate([np.array(v) for k,v in cells.items() if k[3]==path and k[5]==axis]);axs[axis].hist(data,bins=np.linspace(-4,4,100),density=True,histtype='step',label=name,color=color)
  x=np.linspace(-4,4,200);axs[axis].plot(x,np.exp(-x*x/2)/math.sqrt(2*math.pi),'k--',alpha=.5,label='N(0,1)');axs[axis].set_title(label);axs[axis].set_xlabel('Normalized residual');axs[axis].legend(fontsize=8)
 fig.suptitle('Pinned RGL API vs CPU: pooled view only; verdicts use each N=10,000 cell separately');fig.tight_layout();fig.savefig(a.output/'native-cpu-distributions.png',dpi=170);plt.close(fig)
 print(json.dumps({k:v for k,v in report.items() if k not in ('cells','distribution_comparisons','return_pairs')},indent=2));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
