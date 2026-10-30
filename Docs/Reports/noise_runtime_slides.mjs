// Invoked inside artifactSession.run with callback-scoped presentation and immutable data.
export function build(presentation,data){
const {A,K,R,root}=data;
const N='#153047',T='#087D85',G='#52616E',L='#EEF4F7',RED='#A23B36',FONT='Malgun Gothic';
presentation.theme.defaultFont=FONT;
const f=x=>Number(x).toFixed(2),signed=x=>(x>=0?'+':'')+f(x)+'%';
function text(s,value,x,y,w,h,size=25,color=N,bold=false){
 const shape=s.shapes.add({geometry:'textbox',position:{left:x,top:y,width:w,height:h},fill:'none',line:{fill:'none',width:0}});
 shape.text=value;shape.text.style={fontFamily:FONT,fontSize:size,color,bold};return shape;
}
function slide(title,note=''){
 const s=presentation.slides.add({width:1280,height:720});s.background.fill='#FFFFFF';
 text(s,title,64,42,1152,76,42,N,true);
 text(s,String(presentation.slides.items.length).padStart(2,'0'),1170,668,50,25,16,G);
 if(note)s.speakerNotes.text=note;
 return s;
}
function table(s,headers,rows,y=155,widths){
 const vals=[headers,...rows],h=rows.length>7?44:52;
 const tb=s.tables.add({rows:vals.length,columns:headers.length,left:64,top:y,width:1152,height:h*vals.length,values:vals,columnWidths:widths});
 tb.borders.assign({fill:'#D3DEE5',width:.5,style:'solid'});
 for(let r=0;r<vals.length;r++)for(let c=0;c<headers.length;c++){
  const cell=tb.getCell(r,c);cell.fill=r===0?N:r%2?L:'#FFFFFF';
  cell.text.style={fontFamily:FONT,fontSize:22,color:r===0?'#FFFFFF':N,bold:r===0};
 }
 return tb;
}
function foot(s,value){text(s,value,64,622,1090,44,18,G);}
function chartFont(chart,title='표준편차 상대오차 (%)'){
 chart.title=title;
 chart.titleTextStyle.typeface=FONT;chart.titleTextStyle.fontSize=24;
 chart.xAxis={textStyle:{fontSize:21,fill:G}};
 chart.yAxis={textStyle:{fontSize:21,fill:G}};
 chart.legend={position:'bottom',overlay:false,textStyle:{fontSize:21}};
 chart.dataLabels={textStyle:{fontSize:18,fill:N}};
 for(const style of [chart.legend.textStyle,chart.dataLabels.textStyle,chart.xAxis.textStyle,chart.yAxis.textStyle]){style.typeface=FONT;}
 if(chart.yAxis.title?.text){chart.yAxis.title.textStyle.typeface=FONT;}
}
function c(d,r,path){return d.conditions.find(x=>x.repeat===r&&x.path===path);}
let s=slide('광선 각 노이즈 구현·검증','본 발표는 output/pdf/GP_AngularRay_Runtime_Report_2026-10-25.pdf의 발표 초안이다. 실제 runtime 및 과거 prototype 범위를 구별한다.');
text(s,'StreetCanyon 10센서',64,170,1152,75,48,T,true);
text(s,'실제 센서 컴포넌트와 통합 subsystem',64,275,1120,55,31);
text(s,'Angular-ray 전처리 / 정확도·처리시간·latency·busy-drop',64,370,1120,90,28,G);
text(s,'2026-10-25  ·  GP 프로젝트',64,560,1120,45,23,G);

s=slide('운영 경로 검증 결과',`정확도 ${A.run}/analysis.json, 성능 ${K.run}/analysis.json 및 ${R.run}/analysis.json. Native RNG는 미제어다.`);
table(s,['항목','결과'],[
 ['전체 회귀·외부 수신','RGL.* 9개 통과 / 정확도 실행 ROS 2 10topic 통과'],
 ['각도 분포','180cells / 1,982,880각 / 최대 std 오차 '+f(A.max_std_relative_error*100)+'%'],
 ['개별·통합 CPU','같은 키 대응324,523hit / XYZ·거리 최대차0m'],
 ['개별 API/CPU 성능',(K.all_individual_targets_met&&R.all_individual_targets_met)?'두 World 조건 6/6 반복 목표 통과':'반복별 목표 미달 포함, 상세 판정 참조'],
 ['통합 native 기준선','원점·축 진단 실패 / 동등 U-N 비교 보류'],
],150,[340,812]);
foot(s,'Angular-ray 부분 검증이다. Angular-hitpoint·Distance CPU와 Sim-to-Real 검증은 남아 있다.');

s=slide('기존 PIE 시각화 자료','출처 Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02/gifs/PIE_preview.png. 실제 offscreen PIE prototype 캡처. Runtime 성능 실행의 새 화면이 아니다.');
s.images.add({path:root+'/Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02/gifs/PIE_preview.png',fit:'contain',position:{left:64,top:155,width:1152,height:365},alt:'이전 StreetCanyon prototype PIE native·CPU 비교'});
text(s,'서로 다른 pose·σ의10센서 / 센서별 분포와 공간 정합성 관찰',64,544,1152,48,27);
foot(s,'이전 프로토타입의 실제 캡처. 표시 glyph 50cm는 시각화 크기이며 추가 물리 노이즈가 아니다.');

s=slide('기존 rviz2 시각화 자료','출처 Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02/gifs/RViz2_preview.png. Native·CPU helper graph를 프로젝트 ROS 2 스크립트와 실제 rviz2에서 비교했다.');
s.images.add({path:root+'/Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02/gifs/RViz2_preview.png',fit:'contain',position:{left:64,top:145,width:1152,height:385},alt:'이전 StreetCanyon prototype rviz2 native·CPU 비교'});
text(s,'sensor-local 출력과 표시용 TF / 색상으로 센서·경로 구분',64,548,1152,48,27);
foot(s,'이전 실행은120cells·2,643,840각, CPU 개별/통합626,336hit의 XYZ·distance0m를 확인했다.');

s=slide('Angular-ray 운영 연결','근거 RGLCaptureRuntime.*, RGLSensorManagerSubsystem.*, RGLidarSensorComponent.*, RGLUnifiedLidarSubsystem.*, SENSOR_MODEL_IMPLEMENTATION_PLAN.md dated 운영 절.');
table(s,['경계','구현'],[
 ['raytrace 이전','sensor-local 전체 pose에 RGL Y 다음 X 회전 적용'],
 ['좌표 변환','local Noise 뒤 body 적용 / RGL float world pose로 한 번 변환'],
 ['개별·통합 CPU','같은 FRGLRuntimeRays builder / native angular node 제외'],
 ['World 관리자','저장 GUID128bit·seed·sequence / busy 이전 번호 소비'],
 ['스레드·종료','GT 값 snapshot / 공유 native 잠금 / pending drain 후 수정'],
 ['compact·publish','ray_idx로 복원 / 센서 설정 frame·24byte fields 보존'],
],138,[260,892]);
foot(s,'기본 CPU 선택 false. 비영 native Distance와 CPU Angular-ray 조합은 명시적으로 거부한다.');

s=slide('StreetCanyon 10센서 시험 조건',`${A.run}/manifest.json 및 RGLRuntimeNoiseTests.inl. 위치 x[-70,-35,0,35,70]m, y±6.5m, z2.5/4/5.5m, pitch -4/0/4°, yaw36×sensor°, roll -9+2×sensor°. 전체 pose는 PDF 표 참조.`);
table(s,['항목','고정 조건'],[
 ['Geometry·pose','실제 StreetCanyon 2,505 entity / 서로 다른 위치·pitch/yaw/roll'],
 ['ray 사양','센서당1,224ray / 총12,240ray / H360°·5°, V34°·2°'],
 ['각 노이즈 σ H/V','0 / .01 / .03 / .1 / .25 / .5 / 1 / 2 / 3 / 5°'],
 ['다른 효과','Distance0 / angular-hitpoint 없음 / divergence0 / FIRST'],
 ['요청·발행','10Hz / range0.1..100m / native intensity100·alpha.1'],
 ['반복 seed','CPU104729 / 130363 / 155921, native RNG 미제어'],
],140,[270,882]);
foot(s,'Angular-ray만 전환한다. 센서별 σ를 극단적으로 다르게 두고 나머지 물리 조건을 고정했다.');

s=slide('운영 경로 각도 분포',`${A.run}/runtime-angles.csv, runtime-summary.csv, analysis.json. 3경로×10센서×2축×3반복=180cells. cell당11,016고유 capture/ray. compact 전 miss 포함 pose에서 양축 복원.`);
const modes=[0,1,2].map(m=>Number((Math.max(...A.details.filter(x=>x.mode===m).map(x=>x.std_relative_error))*100).toFixed(4)));
let ch=s.charts.add('bar',{position:{left:80,top:155,width:1080,height:395},categories:['개별 native','개별 CPU','통합 CPU'],series:[{name:'최대 std 상대오차 (%)',values:modes,fill:T}],barOptions:{direction:'column',grouping:'clustered',gapWidth:110},hasLegend:false,yAxis:{min:0,max:5,title:'상대오차 (%)',majorGridlines:{fill:'#D3DEE5',width:1}},dataLabels:{showValue:true,position:'outEnd',numberFormatCode:'0.00'}});chartFont(ch);
text(s,'허용치 std 5% / 평균오차 .05σ',80,558,1100,45,28,T,true);
foot(s,'관측 최대 평균오차 '+A.max_mean_error_in_sigma.toFixed(6)+'σ. sigma0 identity와 적용각 복원도 별도 검사했다.');

s=slide('동일 키 결과와 수명 검증',`${A.run}/runtime-accuracy.json, automation/index.json, receipt.json. Replay는 저장 키를 사용하며 실제 관리자 sequence를 되감지 않는다.`);
table(s,['검사','결과'],[
 ['I-Z / U-Z','zero 원점·hit/index/count 보존'],
 ['I-C / U-C','324,523 대응hit / XYZ0m / distance0m'],
 ['GUID 저장·복제','직렬화 보존 / 일반 복제 신규 / PIE 복제 유지 / 중복 거부'],
 ['번호·경로 전환','Stop/Start·I/U 전환에서ID·sequence 유지'],
 ['비동기 DropNewest','drop도 번호 소비 / 다음 번호 공백 보존 / depth1'],
 ['종료·외부수신','drain·World 종료 / 10topic frame·stamp·schema·index 통과'],
],140,[345,807]);
foot(s,'정확도 허용차1mm. 이전 테스트의 PIE 종료 예약 문제는 종료 완료 장벽을 추가해 수정했다.');

s=slide('통합 native 기준선의 원점·축',`${A.run}/native-origin-diagnostic.json. H/V mean2°, sigma0 결정론적 회전, 서로 다른10개 sensor body pose. legacy world-ray 공통 native angular의 센서-local 원점/축 의미를 검사했다.`);
text(s,'원점 최대 2.674m',64,165,1152,75,53,RED,true);
text(s,'방향 최대 5.648°',64,270,1152,75,53,RED,true);
text(s,'동등한 U-N/U-C 성능 비교는 보류',64,397,1152,60,34,N,true);
text(s,'기존 U-native의 timing은 진단 전용으로 보존한다.\n공통 σ .1°도 센서별 이종 profile와 다르다.',64,490,1152,90,27,G);
foot(s,'CPU Angular-ray + 비영 native Distance도 원점 adapter가 없어 명시적으로 거부한다.');

s=slide('latency·처리시간 측정 경계',`${K.run}, ${R.run}: RGLRuntimeBenchmark.inl. World 유지1개/재생성12개. 조건마다10s warm-up+30s measure,3repeats. 정상 요청cohort를 안전 drain 후 집계. 외부 subscriber 수신 시간은 capture latency에 포함하지 않았다.`);
table(s,['항목','경계'],[
 ['capture latency','유효 요청부터 GPU 완료·readback·native publish 후 출력 준비'],
 ['prepare / queue','GT snapshot·CPU ray 생성 / worker·공유 잠금 대기'],
 ['execute','native 시작부터 readback·publisher 완료'],
 ['submit / completion','graph_run 호출 / 제출 뒤 완료·readback·pub 비용'],
 ['조건·반복','10초 예열 +30초 측정 / 3회 / World 유지·재생성'],
 ['요청·부하','센서당10Hz·300정상 요청 / 총72,000정상 요청'],
],140,[310,842]);
foot(s,'PIE -NullRHI / CUDA GPU raytrace / ROS 2 프로젝트 환경 스크립트. submit은 GPU 완료 시간이 아니다.');

for(const stat of ['median','p95']){
 s=slide('개별·통합 capture latency '+stat,`${K.run}/analysis.json, ${R.run}/analysis.json. Each category is a separate30s cohort with3000sensor requests after10s warm-up. 통합 CPU는 모든 sensor output이 준비되는 batch 완료를 기록한다. U-native는 잘못된 원점으로 이 차트에서 제외했다.`);
 const cats=[],arrays=[[],[],[]];
 for(const [label,d] of [['유지',K],['재생성',R]])for(let r=0;r<3;r++){cats.push(label+' '+(r+1));['I-N','I-C','U-C'].forEach((p,i)=>arrays[i].push(Number(c(d,r,p).latency_ms[stat].toFixed(2))));}
 ch=s.charts.add('bar',{position:{left:66,top:150,width:1140,height:420},categories:cats,series:['개별 native','개별 CPU','통합 CPU'].map((name,i)=>({name,values:arrays[i],fill:[G,T,'#C66C34'][i]})),barOptions:{direction:'column',grouping:'clustered',gapWidth:60},hasLegend:true,legend:{position:'bottom'},yAxis:{min:0,title:'latency (ms)',numberFormatCode:'0.0',majorGridlines:{fill:'#D3DEE5',width:1}},dataLabels:{showValue:false}});chartFont(ch,'동일 10센서·10Hz 조건 (ms)');
 foot(s,'세 경로 모두 동일한10개 센서 profile. 개별/통합 CPU 변화율에는 API/CPU용 +10% 기준을 자동 적용하지 않는다.');
}

s=slide('같은 구조 API 대비 CPU 판정',`${K.run}/analysis.json 및 ${R.run}/analysis.json의 comparisons. Δ=(CPU/API-1)×100. 반복·World 조건별 median/p95가 모두 +10% 이하이고 센서별 busy-drop 비율 증가가 없어야 한다.`);
const comps=[];
for(const [label,d] of [['유지',K],['재생성',R]])for(const x of d.comparisons)comps.push([label+' '+(x.repeat+1),signed(x.latency_change_percent.median),signed(x.latency_change_percent.p95),x.busy_drop_target_met?'통과':'미달',x.target_met?'통과':'미달']);
table(s,['World·반복','Δmedian','Δp95','추가drop 없음','목표'],comps,150,[220,235,235,260,202]);
foot(s,'I-N / I-C 비교다. 유효 U-N 기준선이 없어 U-N / U-C gate는 blocked로 남긴다.');

s=slide('구간별 처리비용',`${K.run}/analysis.json 및 ${R.run}/analysis.json. 각 셀은 세 반복 평균값의 범위(ms). execute는 submit/completion을 포함하므로 다시 합산하지 않는다. U-N legacy raw는 PDF 진단 표에 별도로 있다.`);
const costs=[];
const rng=xs=>f(Math.min(...xs))+' - '+f(Math.max(...xs));
for(const [label,d] of [['유지',K],['재생성',R]])for(const path of ['I-N','I-C','U-C'])costs.push([label+' '+path,...['prepare_ms','queue_ms','execute_ms','submit_ms','completion_ms'].map(field=>rng([0,1,2].map(r=>c(d,r,path).timing_ms[field].mean)))]);
table(s,['World·경로','prepare','queue','execute','submit','completion'],costs,150,[195,180,190,195,180,212]);
 foot(s,'요청10Hz의 실제 완료율·drop을 함께 평가한다. World 유지/재생성 run 차이의 인과효과는 확정하지 않았다.');

s=slide('완료 범위와 남은 한계','근거 Noise01/02/04, N-AR-01*.md, N-AR-02.md, N-AR-03.md. 전체 Noise와 실센서 검증은 완료 처리하지 않았다. 현재 static StreetCanyon/FIRST 테스트 범위를 넘겨 해석하지 않는다.');
table(s,['구분','현재 판단'],[
 ['Angular-ray 운영','센서별 profile·같은키 I-C/U-C 결과·외부수신 검증'],
 ['성능 절충','개별 API/CPU 반복별 판정 확보 / 통합의 latency 증가 관측'],
 ['통합 native 기준선','원점·축 및 이종 profile 제약 해결 필요'],
 ['비영 거리 노이즈 병용','원점 adapter 마련 전 명시적 거부'],
 ['나머지 Noise·물리모듈','Angular-hitpoint·Distance CPU 별도 구현 / Divergence·Intensity 범위 유지'],
 ['실센서 비교','미수행 / Sim-to-Real 검증 완료로 표현하지 않음'],
],140,[330,822]);
foot(s,'다음 실험은 원점이 검증된 native 통합 기준선과 더 높은 부하의 포화·drop 곡선이다.');

s=slide('재현과 증거 위치','전체 source/map/native DLL hash와 환경은 각 run manifest.json, 실제 source는 source-snapshot에 보존했다. 시작 HEAD만으로 dirty tree를 재현하지 않는다. 기존 Content/native DLL 교체 없음.');
text(s,'Artifacts/NoiseRuntime',64,155,1152,48,30,T,true);
text(s,A.run+'\n'+K.run+'\n'+R.run,64,225,1152,155,25);
text(s,'analysis.json / raw CSV / manifest.json / source-snapshot\nautomation/index.json / runner.log / receipt.json',64,415,1152,100,25,G);
foot(s,'실행·분석 명령과 source hash, 이전 GIF 및 실패 기록은 PDF 보고서와 단계 기록에 정리했다.');
}
