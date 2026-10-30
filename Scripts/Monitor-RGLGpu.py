"""Flush GPU/compute-process snapshots once a second for experiment audit."""
import argparse,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--raw',required=True,type=Path);p.add_argument('--smi',required=True);a=p.parse_args()
gpu='timestamp,utilization.gpu,utilization.memory,pstate,clocks.current.graphics,clocks.current.memory,memory.used,power.draw'
apps='timestamp,pid,process_name,used_gpu_memory'
def query(fields,kind):
 return subprocess.run([a.smi,f'--query-{kind}={fields}','--format=csv,noheader'],capture_output=True,text=True,check=True).stdout
with (a.raw/'gpu-telemetry.csv').open('x',encoding='utf-8',newline='') as g,(a.raw/'gpu-processes.csv').open('x',encoding='utf-8',newline='') as c:
 g.write('timestamp,utilization.gpu,utilization.memory,pstate,graphics_mhz,memory_mhz,memory_mib,power_w\n');c.write('timestamp,pid,process_name,used_gpu_memory\n');g.flush();c.flush()
 tick=0;due=time.monotonic()
 while not (a.raw/'gpu-monitor-stop.txt').exists():
  g.write(query(gpu,'gpu'));g.flush()
  if tick%5==0:c.write(query(apps,'compute-apps'));c.flush()
  tick+=1;due+=1;time.sleep(max(0,due-time.monotonic()))
