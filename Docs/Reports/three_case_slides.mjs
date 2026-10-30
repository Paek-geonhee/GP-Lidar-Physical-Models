export function build(presentation,data){
const FONT='Malgun Gothic',N='#153047',T='#087D85',G='#52616E',ORANGE='#C66C34',L='#EEF4F7';
const COLORS=[G,ORANGE,T],NAMES=['① 개별','② 통합·공통','③ 통합·개별'];
const f=x=>Number(x).toFixed(2),v=x=>Number(Number(x).toFixed(2));
presentation.theme.defaultFont=FONT;
function text(s,str,x,y,w,h,size=25,color=N,bold=false){const z=s.shapes.add({geometry:'textbox',position:{left:x,top:y,width:w,height:h},fill:'none',line:{fill:'none',width:0}});z.text=str;z.text.style={fontSize:size,color,bold};return z;}
function slide(title,notes){const s=presentation.slides.add({width:1280,height:720});s.background.fill='#FFFFFF';text(s,title,64,38,1152,82,44,N,true);text(s,String(presentation.slides.items.length).padStart(2,'0'),1170,672,50,24,16,G);s.speakerNotes.text=notes||'';return s;}
function foot(s,str){const z=text(s,str,64,618,1095,49,18,G);z.text.wrap='square';z.text.insets=0;}
function table(s,head,rows,widths,top=150,h=58,size=23){const vals=[head,...rows];const t=s.tables.add({rows:vals.length,columns:head.length,left:64,top,width:1152,height:vals.length*h,values:vals,columnWidths:widths});t.borders.assign({fill:'#D3DEE5',width:.5,style:'solid'});for(let r=0;r<vals.length;r++)for(let c=0;c<head.length;c++){let z=t.getCell(r,c);z.fill=r===0?N:r%2?L:'#FFFFFF';z.text.style={fontSize:size,color:r===0?'#FFFFFF':N,bold:r===0};}return t;}
function chart(s,type,categories,series,title,unit,pos={left:70,top:150,width:1138,height:420},more={}){
 const c=s.charts.add(type,{position:pos,title,categories,series,hasLegend:true,legend:{position:'bottom',overlay:false},barOptions:{direction:'column',grouping:'clustered',gapWidth:65},yAxis:{min:0,title:unit,numberFormatCode:'0.0',majorGridlines:{fill:'#D3DEE5',width:1}},xAxis:{textStyle:{fontSize:20,fill:G}},dataLabels:{showValue:false},...more});
 c.titleTextStyle.typeface=FONT;c.titleTextStyle.fontSize=22;c.legend.textStyle.typeface=FONT;c.legend.textStyle.fontSize=21;
 c.xAxis.textStyle.typeface=FONT;c.yAxis.textStyle.typeface=FONT;c.yAxis.textStyle.fontSize=20;c.dataLabels.textStyle.typeface=FONT;
 if(c.yAxis.title?.text)c.yAxis.title.textStyle.typeface=FONT;return c;
}
function cond(mode,repeat,cs){return data.conditions.find(c=>c.world_mode===mode&&c.repeat===repeat&&c.case===cs);}
const cat=[];for(const m of ['keep','recreate'])for(let r=0;r<3;r++)cat.push((m==='keep'?'유지 ':'재생성 ')+(r+1));
function caseSeries(fn){return [1,2,3].map((cs,i)=>{const values=[];for(const m of ['keep','recreate'])for(let r=0;r<3;r++)values.push(v(fn(cond(m,r,cs))));return {name:NAMES[i],values,fill:COLORS[i]};});}
let s=slide('다중 LiDAR 연산 방식 종합 평가','사용자가 정의한 3케이스를 전체 주기 latency, 실제 offscreen World FPS, 센서별 Angular-ray profile 정확도로 종합 평가한다. 원본 이전 PPT를 덮어쓰지 않는다.');
text(s,'개별 비동기와 통합 비동기',64,175,1152,65,48,T,true);
text(s,'전체 10센서 완료 시간 · 평균 FPS · 데이터 정확성',64,300,1152,90,33);
text(s,'StreetCanyon / 서로 다른 pose·노이즈의 10센서',64,435,1152,60,28,G);
text(s,'2026-10-25  ·  Angular-ray 평가',64,566,1152,40,23,G);

s=slide('비교할 세 케이스',JSON.stringify(data.runs)+' / conditions.json. 케이스2는 사용자가 확정한 기존 통합 구현: world ray 병합 후 하나의 공통 native Noise API. Noise OFF와 다르다. 다른 특성은 고정했다.');
table(s,['케이스','실행 구조','노이즈 적용','센서별 설정'],[
 ['① 개별','센서별 비동기 graph','각 graph의 native API','센서별 σ 적용'],
 ['② 통합·공통','병합한 비동기 graph','병합 뒤 공통 native API','모두 σ=0.1°'],
 ['③ 통합·개별','병합한 비동기 graph','센서별 CPU 전처리','센서별 σ 적용'],
],[190,275,390,297],160,86,25);
text(s,'②의 특성 상실도 정확도 결과에 포함',64,545,1152,50,30,T,true);
foot(s,'②는 프로젝트 기존 동작을 유지한다. 유효 native/CPU 동등성 기준선으로 재분류하지 않는다.');

s=slide('동일 장면·센서·렌더 조건',JSON.stringify(data.manifest)+' / 고정 camera 원본 '+data.sceneImage+' / 정확도는 별도 NullRHI collection이며 성능/FPS는 동일 rendered run에서 수집했다.');
s.images.add({path:data.sceneImage,fit:'contain',position:{left:64,top:155,width:555,height:315},alt:'성능 시험의 고정 StreetCanyon offscreen 렌더'});
text(s,'실제 StreetCanyon 2,505 entity\n10센서 ×1,224ray =12,240ray\n서로 다른 위치·pitch/yaw/roll\nH/V σ: 0,.01,.03,.1,.25,.5,1,2,3,5°',650,155,555,225,25);
text(s,'10Hz / 0.1~100m / FIRST\nDistance0 · divergence0\nnative intensity100 · alpha0.1',650,414,555,135,25);
foot(s,'D3D12 RenderOffscreen / 고정1280×720 unlit·orthographic\n10초 예열 +30초 측정 ×3회, World 유지·재생성 각각 수행');

s=slide('평가 지표의 기준',data.runs.keep+' / '+data.runs.recreate+' / world-frames.csv, request-schedule.csv, capture-metrics.csv. 전체주기 latency는 latency의 합이 아니다. FPS는 reciprocal latency가 아니다.');
table(s,['지표','계산·의미'],[
 ['주 지표: 전체 latency','공통 Capture dispatch부터 10센서 마지막 출력 준비까지'],
 ['평균 FPS','World frame 수 ÷ 실제 frame interval 합'],
 ['센서별 latency','각 센서 요청부터 해당 출력 준비까지, 보조 지표'],
 ['native 실행 비용','개별10개 실행구간 합 / 통합 batch1회'],
 ['완료율·drop','완전완료 주기와 부분완료·busy-drop·실패 분리'],
 ['데이터 정확성','희망 σ 분포·센서 원점·거리·ray index·외부수신'],
],[315,837],140,63,24);
foot(s,'출력 준비: native publish·readback 완료. 외부 subscriber 도착 지연은 별도다.\n①의 async worker도 공유 native 잠금을 사용한다. 10개 독립 GPU stream 실행을 의미하지 않는다.');

s=slide('세 케이스 종합 결과','동일 rendered 조건의6반복 통합 요약. latency는 완전완료 주기 가중평균, FPS는 전체 frame count/sum(frame intervals). p95와 각 반복 수치는 뒤 슬라이드/CSV에 보존한다. 정확도 별도 collection180cells.');
table(s,['케이스','전체 latency 평균','평균 FPS','완전완료 주기','노이즈 분포'],data.summary.map((x,i)=>[NAMES[i],f(x.cycle_mean_ms)+' ms',f(x.mean_world_fps),x.complete_cycles+'/'+x.requested_cycles,x.accuracy.profile_cells_passed+'/60']),[235,265,200,240,212],172,82,25);
const dropSum=data.summary.reduce((a,x)=>a+x.busy_drops,0);
text(s,'정상 요청 '+data.summary.reduce((a,x)=>a+x.sensor_requests,0).toLocaleString()+'개 / busy-drop '+dropSum+'개',64,536,1152,50,29,T,true);
foot(s,'latency는 완전완료 주기만 집계하고 누락률은 별도 표시한다. ②의 특성 손실을 속도 이점으로 상쇄하지 않는다.');

s=slide('전체 10센서 완료 latency 평균','각 범주=10초 예열 뒤30초 측정,300주기. max(ready_i)-actual common dispatch. partial/drop 주기는 별도 집계. '+JSON.stringify(data.runs));
chart(s,'bar',cat,caseSeries(c=>c.cycle_latency_ms.mean),'반복별 전체 주기 평균','ms');
foot(s,'센서 한 개의 latency와 구분한다. 한 주기에 요청한 모든 센서가 준비될 때까지의 시간이다.');

s=slide('전체 latency의 p95','분위수를 반복 사이에 평균내어 특정 구간의 tail을 숨기지 않는다. 각 조건의 complete-cycle 분포 p95를 그대로 사용한다.');
chart(s,'bar',cat,caseSeries(c=>c.cycle_latency_ms.p95),'반복별 전체 주기 p95','ms');
foot(s,'min/max/mean/median/p95/p99/std는 각 three-analysis.json과 cycle-metrics.csv에서 추적할 수 있다.');

s=slide('실제 offscreen World 평균 FPS',JSON.stringify(data.runs)+' / world-frames.csv. 평균=1000*N/sum(frame_ms). VSync0, t.MaxFPS0, smoothing/fixedFPS off. 실제 World tick interval이며 디스플레이 present FPS나 GPU kernel FPS가 아니다.');
chart(s,'bar',cat,caseSeries(c=>c.actual_world_mean_fps),'같은 렌더 조건에서의 평균 FPS','FPS');
foot(s,'Capture 요청은 별도의10Hz다. 1/capture latency 또는 요청률10Hz를 UE FPS로 표시하지 않는다.');

s=slide('센서별 노이즈 분포 보존',data.runs.accuracy+' / three-angles.csv,three-analysis.json. 각 센서H/V·3반복 표준편차의 평균. 각 cell11016개의 고유 capture/ray,180cells/1982880scalar angles. Native RNG 미제어, CPU3고정seed.');
const xs=Array.from({length:10},(_,i)=>'S'+i),profiles=[{name:'희망 σ',values:data.manifest.sensorSigmasDegrees,line:{fill:'#B5BBC2',width:3}}];
for(let cs=1;cs<=3;cs++){const values=[];for(let sensor=0;sensor<10;sensor++){const vals=data.accuracy.details.filter(d=>d.case===cs&&d.sensor===sensor).map(d=>d.observed_std_deg);values.push(Number((vals.reduce((a,b)=>a+b,0)/vals.length).toFixed(4)));}profiles.push({name:NAMES[cs-1],values,line:{fill:COLORS[cs-1],width:3}});}
chart(s,'line',xs,profiles,'센서별 실제 local-axis σ','degree');
foot(s,'①·③은60/60 profile cell 통과. ②는'+data.accuracy.cases[1].profile_cells_passed+'/60 통과. 공통 API σ=.1°가 이종 profile을 대체하지 못한다.');

s=slide('원점·거리·출력 정합성',data.runs.accuracy+' / three-hits.csv,three-angles.csv,receipt.json. 1mm 허용차. origin은 ray 발사 위치와 sensor body 위치의 차이, range는 norm(P-bodyOrigin)와 distance의 차이다.');
table(s,['케이스','최대 원점 오차','최대 거리 정합 오차','센서 특성 보존'],data.accuracy.cases.map((a,i)=>[NAMES[i],f(a.max_origin_error_m*1000)+' mm',f(a.max_range_error_m*1000)+' mm',a.fidelity_passed?'통과':'불일치']),[245,270,335,302],165,85,25);
text(s,'②는 병합 world ray에 공통 API를 적용한 기존 결과',64,535,1152,50,29,T,true);
foot(s,'관측된 원점·축 문제는 이 프로젝트의 기존 연결 조건에 대한 결과다. RGL API 자체의 일반적 결함으로 확대하지 않는다.');

s=slide('처리비용과 센서별 지연','개별 execute_ms10개 합 / 통합batch execute_ms1회. readback·native publish 포함, 순수GPU kernel 시간이 아니다. 같은 모델 I-C/U-C 정합성 증거는 기존 runtime accuracy regression10에서 별도로 보존했다.');
table(s,['케이스','native 비용 평균','GT 준비 비용 평균','센서 latency 중앙값 범위'],data.summary.map((x,i)=>[NAMES[i],f(x.native_total_mean_ms)+' ms',f(x.prepare_total_mean_ms)+' ms',f(x.sensor_latency_median_min_ms)+'~'+f(x.sensor_latency_median_max_ms)+' ms']),[225,280,280,367],165,85,24);
text(s,'전체 처리 비용과 센서 한 개의 지연은 다른 결과다',64,535,1152,50,29,T,true);
foot(s,'②↔③은 profile과 연산 경로가 함께 달라지는 종합 비교다. 차이를 순수 CPU 전처리 오버헤드로 해석하지 않는다.');

s=slide('완료율과 busy-drop',JSON.stringify(data.runs)+' / capture-metrics.csv. 정상 요청cohort 종료 후 drain하여 완료/실패/drop을 확정. 주기당10개 모두 완료한 경우만 latency분포에 포함하며 누락 비율도 함께 공개한다.');
table(s,['케이스','완료 scan/요청','완료 주기/요청','busy-drop','실패'],data.summary.map((x,i)=>[NAMES[i],x.completed_scans+'/'+x.sensor_requests,x.complete_cycles+'/'+x.requested_cycles,String(x.busy_drops),String(x.failed)]),[235,290,265,185,177],170,85,25);
text(s,'누락이 늘어 얻은 짧은 latency는 개선으로 판정하지 않는다',64,535,1152,50,28,T,true);
foot(s,'완료율과 frame FPS는 별도 지표다. 같은 실행의 센서별 요청·완료·drop과 World/sequence를 보존했다.');

s=slide('통합 효과와 정확도의 종합 판단','Case1 I-N / Case3 U-C는 물리 구현과 실행구조를 함께 바꾼 종합 비교다. 유효 API/CPU 동일구조10% gate나 실센서 Sim-to-Real 검증을 대체하지 않는다.');
const one=data.summary[0],three=data.summary[2],lat=100*(three.cycle_mean_ms/one.cycle_mean_ms-1),fps=100*(three.mean_world_fps/one.mean_world_fps-1);
text(s,'③ 대 ① 전체 latency 평균 '+(lat>=0?'+':'')+f(lat)+'%',64,170,1152,65,40,T,true);
text(s,'③ 대 ① 평균 FPS '+(fps>=0?'+':'')+f(fps)+'%',64,275,1152,65,40,N,true);
text(s,'①·③: 센서별 특성 보존 / ②: 특성 상실\nbusy-drop: '+data.summary.map((x,i)=>['①','②','③'][i]+f(100*x.busy_drops/x.sensor_requests)+'%').join(' / '),64,400,1152,115,31);
foot(s,'③은 latency·FPS 개선과 추가drop 증가가 함께 있다. 모든 측면의 동시 개선으로 판정하지 않는다. Angular-ray 한정.');

for(const [mode,title] of [['keep','World 유지: 반복별 통계'],['recreate','World 재생성: 반복별 통계']]){
 s=slide(title,'동일 조건10s warmup+30s measure×3회. 단위 latency ms. 평균FPS는각조건실제World frame interval에서계산. Raw '+data.runs[mode]);
 const rr=[];for(let r=0;r<3;r++)for(let cs=1;cs<=3;cs++){const c=cond(mode,r,cs);rr.push([String(cs),String(r+1),f(c.cycle_latency_ms.mean),f(c.cycle_latency_ms.median),f(c.cycle_latency_ms.p95),f(c.actual_world_mean_fps),c.complete_cycles+'/300',String(c.busy_drops)]);}
 table(s,['케이스','반복','주기 평균','중앙값','p95','FPS','완료주기','drop'],rr,[100,80,160,160,160,160,180,152],148,43,22);
 foot(s,'①개별 native / ②기존 통합 공통 native / ③통합 센서별 CPU. 평균뿐 아니라 반복 편차와 p95를 함께 비교한다.');
}

s=slide('실행 근거와 해석 범위',JSON.stringify(data.runs)+' / source-snapshot,manifest.json,conditions.json,world-frames.csv,cycle-metrics.csv,three-analysis.json. 원본Asset/nativeDLL변경없음. 기존NullRHI성능과새D3D12평가를합치지않음.');
text(s,'새 실행 ID',64,150,1152,45,30,T,true);
text(s,Object.values(data.runs).join('\n'),64,214,1152,155,25);
const gpuMax=Math.max(...data.performance.flatMap(p=>p.gpu_environment.conditions.map(c=>c.gpu_util_percent.max)));
text(s,'시작 GPU 유휴 gate 통과 / 정상구간 관측 최대 '+f(gpuMax)+'%\n사용률·clock1Hz, 연산 프로세스 목록5초 간격 기록',64,425,1152,95,26);
foot(s,'FPS는 고정 offscreen scene capture가 있는 UE World 업데이트율이다. 화면 표시FPS/순수GPU kernel/최대포화처리량으로 대체하지 않는다.');
}
