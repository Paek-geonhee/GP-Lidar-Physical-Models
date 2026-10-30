"""Build the Korean evidence report from immutable experiment summaries."""
import json, csv, hashlib
from pathlib import Path
from xml.sax.saxutils import escape
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak, Image
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.pagesizes import A4

ROOT=Path(__file__).resolve().parents[2]
RAW=ROOT/'Artifacts/NoiseRuntime'
RUN_A='runtime-accuracy-regression-20261025-10'
RUN_K='runtime-perf-keep-20261025-clean-02'
RUN_R='runtime-perf-recreate-20261025-clean-01'
def load(run,file='analysis.json'): return json.loads((RAW/run/file).read_text(encoding='utf-8-sig'))
A,K,R=load(RUN_A),load(RUN_K),load(RUN_R)
M=load(RUN_A,'manifest.json')
OUT=ROOT/'output/pdf/GP_AngularRay_Runtime_Report_2026-10-25.pdf'
OUT.parent.mkdir(parents=True,exist_ok=True)
pdfmetrics.registerFont(TTFont('Malgun','C:/Windows/Fonts/malgun.ttf'))
pdfmetrics.registerFont(TTFont('MalgunBold','C:/Windows/Fonts/malgunbd.ttf'))
pdfmetrics.registerFontFamily('Malgun',normal='Malgun',bold='MalgunBold')
NAVY=colors.HexColor('#153047'); TEAL=colors.HexColor('#087D85'); GRAY=colors.HexColor('#52616E')
LIGHT=colors.HexColor('#EEF4F7'); LINE=colors.HexColor('#D3DEE5'); RED=colors.HexColor('#A23B36')
W,H=A4; CW=W-88
styles={k:ParagraphStyle(k,fontName=font,fontSize=size,leading=lead,wordWrap='CJK',spaceAfter=space,textColor=color)
 for k,font,size,lead,space,color in [('body','Malgun',10,16,8,NAVY),('small','Malgun',8.2,12.5,6,GRAY),('title','MalgunBold',23,32,15,NAVY),('h2','MalgunBold',13,21,8,TEAL),('cell','Malgun',8.5,13,0,NAVY),('head','MalgunBold',8.5,13,0,colors.white),('big','MalgunBold',34,44,14,TEAL)]}
story=[]; page_no=0
def p(text,style='body'): return Paragraph(str(text),styles[style])
def add(text,style='body'): story.append(p(text,style))
def section(text): add(text,'h2')
def page(title,lead=''):
 global page_no
 if page_no: story.append(PageBreak())
 page_no+=1
 add(f'GP RESEARCH  /  ANGULAR-RAY  /  {page_no:02d}','small')
 add(title,'title')
 if lead: add(lead)
def table(head,data,widths):
 values=[[p(escape(str(x)),'head') for x in head]]+[[p(escape(str(x)),'cell') for x in row] for row in data]
 t=Table(values,colWidths=[CW*x for x in widths],repeatRows=1,hAlign='LEFT')
 t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),NAVY),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,LIGHT]),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),7),('RIGHTPADDING',(0,0),(-1,-1),7),('TOPPADDING',(0,0),(-1,-1),6),('BOTTOMPADDING',(0,0),(-1,-1),6),('LINEBELOW',(0,0),(-1,0),1,TEAL),('LINEBELOW',(0,1),(-1,-1),.4,LINE)]))
 story.extend([t,Spacer(1,9)])
def image(path,width=CW):
 from PIL import Image as PILImage
 with PILImage.open(path) as im: x,y=im.size
 story.append(Image(str(path),width=width,height=width*y/x));story.append(Spacer(1,7))
def src(text): add('근거: '+text,'small')
def f(x): return f'{x:.2f}'
def signed(x): return f'{x:+.2f}%'
def range_text(xs): return f'{min(xs):.2f} - {max(xs):.2f}'
def condition(data,rep,path): return next(c for c in data['conditions'] if c['repeat']==rep and c['path']==path)

page('광선 각 노이즈<br/>구현·검증 보고서','StreetCanyon 10센서 / 실제 센서 컴포넌트와 통합 subsystem<br/>기준일 2026-10-25 · Angular-ray 한정 · PDF 보고서 및 PPT 초안')
add('198만 개 각도 검증','big')
add('실제 운영 경로의 센서별 각 노이즈와 동일 키 개별·통합 결과 보존을 확인했다. latency 비교의 개별 API/CPU 목표 달성 여부는 아래 반복별 결과로 판정한다.')
table(['항목','판정 및 범위'],[
 ['구현·정확도','Editor/Game 빌드, 전체 RGL.* 9개, 180cells/1,982,880각, 외부 ROS 2 10topic 통과'],
 ['개별 native / CPU',f"World 유지: {'3/3 통과' if K['all_individual_targets_met'] else '목표 미달 포함'} / 재생성: {'3/3 통과' if R['all_individual_targets_met'] else '목표 미달 포함'}. median·p95 변화율 +10% 이하와 센서별 추가busy-drop 없음 기준"],
 ['개별 / 통합 CPU','동일 키 대응324,523hit XYZ·distance 최대차0m. 통합의 latency는 별도 구조 효과로 평가'],
 ['통합 native / CPU','보류. 기존 통합 native의 센서 원점·축 진단 실패로 동등 기준선이 아님'],
 ['전체 Noise','Angular-hitpoint·Distance CPU는 미구현. 실센서 Sim-to-Real 검증 미수행'],
],[.24,.76])
add('native RNG와 CPU RNG의 개별 표본 일치는 요구하지 않았다. 분포 정확도와 같은 CPU 키의 경로 대응을 구분했다. 성공한 실행도 성능 목표 달성이나 전체 모듈 완료로 자동 승격하지 않는다.','small')
src('실험 프로토콜 §2.5, §7.1, §7.8 / '+RUN_A+' / '+RUN_K+' / '+RUN_R)

page('프로토타입에서 실제 경로로','지금까지의 구현·시각화 증거를 단계별로 구분한다. 이 페이지의 이미지는 이전 프로토타입의 실제 PIE 출력이며 이번 runtime 성능 실행의 화면이 아니다.')
old=ROOT/'Artifacts/NoisePosedVisuals/streetcanyon-10-20261025-02'
image(old/'gifs/PIE_preview.png')
add('StreetCanyon PIE 비교 정지화면. 센서 pose·노이즈를 달리한 10센서의 point cloud이며 표시 glyph 50cm는 시각화 크기다. 작은 inset은 같은 카메라의 실제 장면이다.','small')
table(['단계','확인한 내용','미포함 범위'],[
 ['N-AR-01 순수 계산','RGL 선택축 Y 다음 X 회전, 전체 pose·키·zero·분포와 GPU helper graph','실제 운영 adapter·latency'],
 ['개별 / 통합 시각화','개별 native/CPU, 극단 sigma 4센서, 서로 다른 pose 10센서, StreetCanyon/OpenField GIF','운영 컴포넌트 성능'],
 ['N-AR-02 운영 연결','실제 컴포넌트·통합 subsystem, World 관리자·공유 잠금·publisher와 회귀','전체 Noise 후처리'],
 ['N-AR-03 운영 측정','두 World 조건의 3반복·10/30초 latency/처리비용/drop','유효 U-native 기준선 및 실센서 비교'],
],[.23,.43,.34])
src('Noise stage-records/N-AR-01*.md 및 N-AR-02.md. 이전 GIF는 Artifacts/NoisePosedVisuals/final-20261025에 보존')

page('PIE와 rviz2 시각화의 의미','시각화는 센서별 분포와 좌표 보존을 관찰하는 보조 증거다. 통계 판정은 원시 ray pose와 hit metadata에서 수행했다.')
image(old/'gifs/RViz2_preview.png')
add('이전 프로토타입의 실제 rviz2 비교. sensor-local cloud에 표시용 TF를 적용해 같은 world에서 본다. 색상은 센서/경로 식별에 사용하며 추가 물리 노이즈를 넣지 않았다.','small')
table(['이전 시험','통계·대응 결과'],[
 ['최초 10센서 helper','CPU/native 각60cells. 최대 std 오차 CPU2.7071%, native2.0069%'],
 ['동위치 극단4센서','σ0/.01/1/5°, 72cells/727,056각. 최대 std2.04464%. CPU 개별/통합0m'],
 ['비영 pose10센서 평면','120cells/1,211,760각. 최대 std2.475546%. 대응268,676hit0m'],
 ['StreetCanyon10센서','120cells/2,643,840각. 최대 std1.3939%. 대응626,336hit0m. 외부30streams'],
 ['보조 OpenField10센서','최대 std1.45945%, 대응315,947hit0m. 별도 실행 ID'],
],[.30,.70])
add('처음의 local-float/GPU-body와 world-double/CPU-body 혼합 비교는 실제 씬에서1mm를 초과했다. 실패를 보존하고 같은 canonical float world 입력으로 CPU I/U의 수치 경계를 맞췄다. native 공통 σ 결과는 이종 profile 보존의 진단이며 개별 CPU와 같은 키의 확률 표본을 뜻하지 않는다.','small')
src('streetcanyon-10-20261025-02, posed-10-20261025-03, unified-extreme-20261025-02 및 각 analysis.json')

page('실제 운영 연결과 수명 계약','Angular-ray만 CPU로 전환한다. native 기본 경로를 남기고 동일 출력에 같은 각 노이즈를 중복 적용하지 않는다.')
section('계산과 좌표 경계')
add('센서-local rigid pose에 RGL 선택축 회전 Rx(v)·Ry(h)를 적용한다. UE basis는 C의 켤레 변환으로 맞춘다. azimuth/elevation 직접 가산이나 clamp로 대체하지 않는다. local pose에서 Noise를 계산한 뒤 sensor body를 적용하고 RGL float world pose로 한 번 변환한다. 개별·통합 CPU가 FRGLRuntimeRays builder를 공유한다.')
add('외부 UE pose는 cm, Noise 내부 origin은 m, RGL은 m/오른손 좌표다. FRGLCoordinateConverter의 Y 부호 반전을 한 번 사용한다. 센서 원점을 world 원점으로 바꾸지 않는다.')
section('키와 관리자의 책임')
add('URGLSensorManagerSubsystem은 World별 관리ID, 저장 FGuid128bit, 요청 sequence와 이력을 관리한다. 키는 ExperimentSeed + StableSensorId + CaptureSequence + LocalRayIndex + sample0 + angular-ray/axis tag다. FNV-1a64 little-endian v1·SplitMix64·Box-Muller를 사용한다. Actor 이름과 등록 순서로 난수 재현성을 정의하지 않는다.')
add('유효 요청은 busy 확인 전에 번호를 소비한다. 같은 등록의 Stop/Start·경로 전환·예열에서 번호를 유지하고 새 World는0부터 시작한다. 일반 복제는 새 GUID, PIE 복제는 GUID 유지, 중복GUID는 거부한다. 재생 검사는 저장 키를 사용하며 관리자 번호를 되감지 않는다.')
section('스레드·종료와 출력')
add('UObject 조회·설정·pose snapshot은 Game Thread에서 끝낸다. worker는 복사된 값/배열만 사용한다. process-global native 잠금으로 실행·Scene 갱신·graph 해제를 직렬화하고 pending drain은 잠금 밖에서 수행한다. 모드 전환과 종료 때 작업 graph를 수정·파괴하지 않는다.')
add('compact 이후 ray_idx와 불변 capture metadata로 센서/local ray를 복원한다. PerSensor 출력은 센서 설정 frame의 local XYZ, intensity, distance, ray_idx이며 point_step24bytes다. SingleTopic은 map/world 및 global index다.')
src('RGLCaptureRuntime.*, RGLSensorManagerSubsystem.*, 실제 두 실행 클래스, 공통 구현 계약 dated 절')

page('StreetCanyon 10센서 고정 조건','실제 LV_RGL_04_StreetCanyon의 transient PIE World에서 2,505 entity/2meshes를 등록했다. 원본 map asset은 변경하지 않았다.')
table(['센서','σ H/V (°)','위치 x/y/z (m)','pitch/yaw/roll (°)'],[
 [str(s),str(M['sensorSigmasDegrees'][s]),f'{[-70,-35,0,35,70][s%5]}/{-6.5 if s<5 else 6.5}/{2.5+1.5*(s%3):g}',f'{-4+4*(s%3)}/{36*s}/{-9+2*s}'] for s in range(10)
],[.10,.19,.33,.38])
table(['설정','고정값'],[
 ['Ray pattern','센서당72 horizontal ×17 vertical =1,224 rays. 전체12,240 rays. H FOV360°/5°, V FOV34°/2°. 실제 중심 yaw -177.5..177.5°, pitch -16..16°'],
 ['주기·거리·리턴','10Hz 요청, range0.1..100m, FIRST, divergence H/V0°'],
 ['다른 노이즈','Angular-hitpoint 미연결, Distance mean/base/rise 모두0. angular mean0, H/V 독립 Gaussian'],
 ['다른 물리 특성','native intensity100, reflectivity alpha.1. CPU Divergence/Intensity 추가 없음'],
 ['경로','I-Z/U-Z, I-N/I-C/U-C. U-N-legacy는 공통σ.1°의 진단 전용'],
 ['seed·topic','CPU104729/130363/155921. /rgl/runtime/sensor_XX/points, frame runtime_sensor_XX'],
],[.23,.77])
src(RUN_A+'/manifest.json, RGLRuntimeNoiseTests.inl의 FFixture. native RNG는 미제어')

page('운영 경로 정확도 판정','native와 CPU는 설정 분포로 비교하고, CPU 개별·통합은 같은 키의 결과로 비교했다. 분포 통계는 compact 전 전체 pose를 사용해 hit 선택 편향을 피했다.')
rows=[]
for mode,name in enumerate(['개별 native','개별 CPU','통합 CPU']):
 ds=[d for d in A['details'] if d['mode']==mode]
 rows.append([name,'60',f"{max(d['std_relative_error'] for d in ds)*100:.4f}%",f"{max(d['mean_error_in_sigma'] for d in ds):.6f}σ",'통과'])
table(['경로','cells','최대 std 오차','최대 평균오차','판정'],rows,[.22,.10,.23,.26,.19])
add('각 cell은 센서·축·반복 단위의11,016고유 capture/ray 표본이다. 전체180cells/1,982,880 scalar angles. sigma0은 identity, 비영 sigma는 std 상대오차≤5%, 평균오차≤.05σ로 판정했다.')
table(['검사','관측값','기준 / 판정'],[
 ['I-Z/U-Z','원점·hit/index/count 대응','정확 일치 및1mm / 통과'],
 ['동일키 I-C/U-C','대응324,523hit XYZ0m / distance0m','hit/index/count exact, ≤1mm / 통과'],
 ['원점 / range',f"{A['metrics']['max_origin_m']:.2g}m / {A['metrics']['max_range_m']:.6g}m",'≤1mm / 통과'],
 ['적용 H/V 각 복원',f"{A['metrics']['max_recovery_deg']:.6g}°",'≤1e-4° / 통과'],
 ['회귀 / 외부수신','RGL.*9개 / ROS2 10topic','오류·미실행0 / 통과'],
],[.29,.39,.32])
add('Q=R_out·R_baseᵀ에서 h=atan2(Q02,Q00), v=atan2(Q21,Q11)로 양축을 복원했다. CPU 주입각과도 대조했다. 이 시험의0..5° Gaussian 범위에 한정하며 임의 대회전 Euler 복원의 전역 유일성을 주장하지 않는다.','small')
src(RUN_A+'/runtime-angles.csv, runtime-summary.csv, runtime-accuracy.json, analysis.json, receipt.json')

page('native 기준선과 지원 범위','통합 native의 센서 원점 의미를 먼저 진단했다. 이 진단 실패는 유효 U-N/U-C 비교의 차단 사유다.')
table(['결정론적 진단','결과','판정'],[
 ['기존 통합 native 원점','최대2.67426670274m','1mm 초과'],
 ['기존 통합 native 방향','최대5.64838028649°','sensor-local 회전과 불일치'],
 ['U-N/U-C 동등 비교','blocked','진단 timing만 보존'],
],[.40,.35,.25])
add('H/V mean2°, sigma0에서 서로 다른10개 body pose를 검사했다. 기존 통합 경로는 이미 world로 합친 ray에 하나의 공통 native angular node를 적용한다. 그 결과 센서-local 회전의 원점·축 의미를 보존하지 못한다. 원점을 검사하지 않은 빠른 실행을 동등한 정확도/성능 기준선으로 사용하지 않는다.')
section('CPU Angular-ray와 비영 native Distance')
add('현재 world-ray CPU 입력과 native Distance의 원점 추정 사이에는 호환 adapter가 없다. 이 조합은 Start 단계에서 명시적으로 거부한다. 거리 노이즈를 조용히 끄거나 CPU 모델로 임의 대체하지 않는다. 이번 양쪽 비교에서는 Distance mean/base/rise0을 명시했고 기존 native 기본값은 유지했다.')
section('검증한 수명·설정 사례')
table(['사례','결과'],[
 ['GUID 저장 왕복 / 일반·PIE 복제','저장 GUID 보존 / 일반 신규GUID / PIE 기존GUID'],
 ['중복GUID / 비영Distance 조합','명시적 오류 거부를 예상 오류로 검증'],
 ['Stop/Start·I/U 전환','같은 관리ID·GUID·sequence 유지'],
 ['비동기 연속 요청','DropNewest1회가 번호 소비, 다음 완료 번호 공백 보존'],
 ['전체 noise off / World 종료','CPU에서도 gate 준수 / pending drain 후 해제'],
],[.43,.57])
src(RUN_A+'/native-origin-diagnostic.json, automation/index.json 및 N-AR-02 트러블슈팅 기록')

page('처리시간·latency 측정 방식','헤드리스 PIE(-NullRHI)에서도 CUDA GPU raytrace와 native ROS 2 발행을 실행한다. 렌더링 FPS 성능으로 해석하지 않는다.')
table(['구분','경계와 해석'],[
 ['GT prepare','요청 수락 뒤 pose/settings snapshot과 CPU ray 생성'],
 ['queue','작업 대기와 process-global native 잠금 획득 대기'],
 ['execute','native 작업 시작부터 readback/publisher 포함 출력 준비까지'],
 ['submit','rgl_graph_run 호출 구간. GPU 완료 시간이 아님'],
 ['completion','제출 뒤 완료 대기·yield/readback·해당 경로 publisher 작업. execute에 포함'],
 ['capture latency','유효 요청 시각부터 완료/readback/native publisher가 끝난 출력 준비 시각. 외부 subscriber 수신 시간 제외'],
],[.22,.78])
add('각 World 모드에서4경로×3반복, 조건마다10초 예열 뒤30초 정상 측정. 센서당300개 요청(조건당3,000), 총72,000 정상 요청을 기록했다. Warm-up 포함96,000개다. r1은 실행 순서를 역전했다. 준비된 요청 시각 기준 cohort를 종료 뒤 drain하여 미완료를 숨기지 않았다.')
add('고정 계획은10Hz이며 실제 요청률·스케줄 지연은 raw에 보존한다. 진단 yield는 성능 실행에서 껐다. 타이밍 측정 중 빌드와 보고서 렌더링을 수행하지 않았다. 예열·경로 전환·정상 구간을 합쳐 성능 목표를 판정하지 않았다.')
section('환경')
add(f"{escape(M['GPU'])}<br/>CPU: {escape(M['CPU'])}<br/>UE5.8 / RGL0.21.0 / CUDA12.8 / OptiX7.2 / ROS2 Jazzy<br/>rmw_fastrtps_cpp / ROS_DOMAIN_ID42 / Windows Win64",'small')
add('프로젝트 Enter-ROS2Environment-Inner.cmd를 통해 Pixi 환경을 로드했다. ROS_LOG_DIR는 실행별 raw 안에 고정했다. native publisher 완료와 외부 subscriber 수신은 별도 검사다. 성능 실행 외부20topic에는 유효10topic과 legacy 진단10topic이 포함된다. 이번 재측정은10초 유휴 gate와1Hz GPU 사용률/clock,5초 간격 연산 프로세스 목록을 보존했다. clock을 강제로 고정하지는 않았다.','small')
src('Scripts/Run-RGLNoiseRuntime*.ps1/.cmd, RGLRuntimeBenchmark.inl, 각 manifest.json과 request-schedule.csv')

for label,data,run in [('World 유지',K,RUN_K),('World 재생성',R,RUN_R)]:
 page(label+' 성능 결과','latency 단위 ms. 각 행은10센서 정상 요청3,000개 중 완료 capture의 분포다. 반복을 합쳐 특정 구간의 목표 초과를 숨기지 않는다.')
 rows=[]
 for rep in range(3):
  for path in ['I-N','I-C','U-C']:
   c=condition(data,rep,path);l=c['latency_ms']
   rows.append([str(rep+1),path,f(l['median']),f(l['p95']),f(l['p99']),f"{c['completed']}/{c['requests']}",str(c['busy_dropped'])])
 table(['반복','경로','median','p95','p99','완료/요청','drop'],rows,[.08,.11,.15,.15,.15,.24,.12])
 section('같은 구조 native 대비 CPU 판정')
 table(['반복','Δmedian','Δp95','추가drop 없음','목표'],[[str(c['repeat']+1),signed(c['latency_change_percent']['median']),signed(c['latency_change_percent']['p95']),'통과' if c['busy_drop_target_met'] else '미달','통과' if c['target_met'] else '미달'] for c in data['comparisons']],[.11,.23,.23,.25,.18])
 ds=[c['latency_change_percent']['median'] for c in data['integration_effect']]
 add(f'개별 CPU 대비 통합 CPU의 median 변화율: {range_text(ds)}%. 이는 동일 profile의 실행 구조 효과이며 API/CPU용 +10% gate를 자동 적용하지 않는다. 배치의 전체 출력이 준비되는 시점과 센서별 개별 완료 시점의 차이가 latency에 반영된다.')
 rates=[c['actual_request_rate_hz_per_sensor'] for c in data['conditions']]
 add(f"실제 센서별 요청률 범위 {range_text(rates)}Hz. 전체 스케줄 지연 median {f(data['schedule_jitter_ms']['median'])}ms / p95 {f(data['schedule_jitter_ms']['p95'])}ms / max {f(data['schedule_jitter_ms']['max'])}ms. World {data['world_count']}개. 모든 정상 요청의 failed·unfinished는 개별 analysis에 보존한다.",'small')
 src(run+'/capture-metrics.csv, analysis.json, phase-boundaries.csv, transitions.csv, receipt.json')

page('구간별 비용과 통합의 절충','단위 ms. 각 셀은 세 반복의 해당 구간 평균값 범위다. execute에 submit/completion이 포함되므로 열을 다시 합산하지 않는다. U-N*은 동등성 실패 경로의 진단 값이다.')
rows=[]
for label,data in [('유지',K),('재생성',R)]:
 for path in ['I-N','I-C','U-C','U-N-legacy']:
  cs=[condition(data,r,path) for r in range(3)]
  rows.append([label,path.replace('-legacy','*')]+[range_text([c['timing_ms'][field]['mean'] for c in cs]) for field in ['prepare_ms','queue_ms','execute_ms','submit_ms','completion_ms']])
table(['World','경로','prepare','queue','execute','submit','completion'],rows,[.10,.13,.15,.15,.16,.15,.16])
section('latency와 처리량을 구분한 해석')
ic_counts='/'.join(str(condition(R,r,'I-C')['completed']) for r in range(3));uc_counts='/'.join(str(condition(R,r,'U-C')['completed']) for r in range(3))
add(f'재생성 I-C의 조건별 완료는 {ic_counts}개, U-C는 {uc_counts}개다(각 요청3,000). latency는 완료 capture의 분포이며 요청·완료·drop을 함께 평가한다. 이10Hz 부하에서의 완료율만으로 최대 처리량 향상을 주장하지 않는다.')
add('통합은 batch의 raytrace와10센서 재분배·발행이 끝나야 출력이 준비된다. 개별은 공유 잠금으로 직렬 실행하더라도 앞선 센서가 먼저 완료한다. 같은 profile의 CPU 결과는 정확도를 보존하지만, 통합의 처리비용과 센서별 latency는 별도로 해석한다. 두 run의 차이를 World 재생성 자체의 인과효과로 단정하지 않는다. native 통합의 잘못된 원점·공통 profile로 CPU overhead 목표 달성을 주장하지 않는다.')
section('전환·drain 구간')
for label,data in [('유지',K),('재생성',R)]:
 add(f"{label}: 경로 준비/전환 {range_text([x['path_transition_ms'] for x in data['transitions']])}ms, 40초 구간 뒤 tail/drain {range_text([x['tail_drain_ms'] for x in data['boundaries']])}ms. World 생성 자체의 전체 로딩 시간과 동일하지 않다.",'small')
src('두 성능 run의 analysis timing_ms(min/max/mean/median/p95/p99/std 전체 포함). publisher 완료는 subscriber 도착과 다름')

page('재생성 조건 센서별 busy-drop','각 cell은 유효 정상 요청300개 중 busy-drop 비율(%)이다. N/C는 같은 개별 실행 구조의 native/CPU를 뜻한다. U-C는 통합 CPU다. 동일 센서의 CPU 비율이 native보다 증가하면 추가drop 없음 기준 미달이다.')
guids=sorted(condition(R,0,'I-N')['per_sensor'])
drop_rows=[]
for sensor,guid in enumerate(guids):
 pairs=[]
 for repeat in range(3):
  n=condition(R,repeat,'I-N')['per_sensor'][guid]['busy_drop_rate']*100;c=condition(R,repeat,'I-C')['per_sensor'][guid]['busy_drop_rate']*100
  pairs.append(f'{n:.1f} / {c:.1f}')
 u=[condition(R,r,'U-C')['per_sensor'][guid]['busy_drop_rate']*100 for r in range(3)]
 drop_rows.append([str(sensor),str(M['sensorSigmasDegrees'][sensor]),*pairs,range_text(u)])
table(['센서','σ (°)','r1 N/C','r2 N/C','r3 N/C','U-C범위'],drop_rows,[.08,.10,.20,.20,.20,.22])
add(f"재생성 조건의 목표 통과 반복은 {sum(c['target_met'] for c in R['comparisons'])}/3회다. World 유지 조건은 {sum(c['target_met'] for c in K['comparisons'])}/3회다. 더 많은 drop을 버려 얻은 짧은 latency를 개선으로 판정하지 않는다.")
add('모든 성능 조건의 실패·미완료는0이며 요청은 완료 또는busy-drop으로 보존됐다. 두 run 각각48,000개 전체 요청에 대해 World/GUID별 sequence가 유지run0..4,799, 재생성run0..399로 빠짐없이 보존됐음을 별도 재계산했다.','small')
src(RUN_R+'/analysis.json per_sensor, capture-metrics.csv 및 유지run analysis.json')

page('GPU 부하를 기록한 재측정','이전 실행 시 GPU 고부하 프로세스가 실행 중이었다는 사용자 제보에 따라 두 World 조건을 새 실행 ID로 재측정했다. 기존 run의 수치는 최종 gate에 사용하지 않고 원시 이력으로 보존했다.')
gpu_rows=[]
for label,d in [('유지',K),('재생성',R)]:
 env=d['gpu_environment'];add(f"{label}: 시작 전10초 GPU 사용률 최대 {env['idle_gate']['maxUtilization']:.0f}% (gate≤5%). 정상 측정 구간의 아래 사용률과 clock은1초 간격 관측이다.",'small')
 for path in ['I-N','I-C','U-C','U-N-legacy']:
  vals=[x for x in env['conditions'] if f'_{path}_' in x['phase']]
  gpu_rows.append([label,path.replace('-legacy','*'),range_text([x['gpu_util_percent']['mean'] for x in vals]),f"{max(x['gpu_util_percent']['max'] for x in vals):.0f}",f"{min(x['graphics_clock_mhz']['min'] for x in vals):.0f} - {max(x['graphics_clock_mhz']['max'] for x in vals):.0f}"])
table(['World','경로','GPU평균범위(%)','최대(%)','graphics clock(MHz)'],gpu_rows,[.12,.16,.25,.17,.30])
names=sorted({Path(name).name for d in [K,R] for name in d['gpu_environment']['observed_compute_processes']})
add('연산 프로세스 목록 관측: '+', '.join(names),'small')
add('목록은5초 간격 compute context inventory다. WDDM에서 process 메모리는N/A일 수 있고 graphics-only workload가 모두 열거된다고 보장하지 않는다. clock은 관측했으며 고정하지 않았다. 재측정 중 보고서·PPT 렌더링과 빌드를 수행하지 않았다.','small')
add('이전 성능 실행 runtime-perf-keep-20261025-01 / runtime-perf-recreate-20261025-03 및 실패 이력은 그대로 보존한다. 다른 프로세스 부하를 당시 연속 측정하지 않았으므로 이전 차이의 원인을 수치로 소급 확정하지 않는다.','small')
src('두 clean run의 gpu-idle-gate.json, gpu-telemetry.csv, gpu-processes.csv, analysis.json/gpu_environment')

page('재현 명령과 원시 자료','성공과 실패 실행 모두 실행 ID별로 보존했다. 로그와 요약만으로 원래 raw를 덮어쓰지 않는다.')
for run,mode in [(RUN_A,'accuracy -Filter RGL.'),(RUN_K,'keep'),(RUN_R,'recreate')]:
 add(f'<b>{escape(run)}</b>','small')
 add(f'Scripts/Run-RGLNoiseRuntime.ps1 -RunId {run} -Mode {mode}{" -MonitorGpu" if mode in ("keep","recreate") else ""}','small')
 add(f'python Scripts/Analyze-RGLNoiseRuntime.py {"accuracy" if mode.startswith("accuracy") else "performance"} Artifacts/NoiseRuntime/{run}','small')
table(['자료','위치 / 역할'],[
 ['실제 source와 환경','각 run/manifest.json, source-snapshot/: dirty tree 실제 파일 hash·map·native DLL·환경'],
 ['물리 raw','정확도 run/runtime-angles.csv, runtime-summary.csv, runtime-accuracy.json, native-origin-diagnostic.json'],
 ['성능 raw','두 run/capture-metrics.csv, request-schedule.csv, phase-boundaries.csv, transitions.csv'],
 ['자동화 / 외부 수신','각 run/automation/index.json, runner.log, subscriber.log, receipt.json'],
 ['단계 기록','Docs/PhysicalModels/noise/stage-records/N-AR-01*.md, N-AR-02.md, N-AR-03.md, progress.json'],
 ['이전 시각화','Artifacts/NoisePosedVisuals/final-20261025/Noise_Pose_StreetCanyon_Comparison.zip 및 원본 run'],
],[.25,.75])
add('native DLL SHA256<br/>'+M['nativeDllSha256'],'small')
add('StreetCanyon map SHA256<br/>'+M['mapSha256'],'small')
add('시작 HEAD '+M['head']+' (작업 트리 변경을 포함하므로 HEAD만으로 재현하지 않는다.)','small')
src('기준 경로 C:/Users/user/Desktop/GP. 기존 Content/native DLL 교체 없음. 이전 실패·중단 raw 보존')

page('완료 범위와 남은 작업','부분 기능의 검증과 전체 연구 목표를 구분한다.')
table(['구분','현재 상태','다음 작업'],[
 ['Angular-ray 계산·운영','검증. 순수 계산/실제 I-C/U-C, 키·원점·zero·분포·외부수신','동적 장면·추가 센서 사양의 검증 확대'],
 ['개별 API/CPU 성능','두 World 조건의 반복별 실제 판정 기록','더 높은 부하의 포화·drop 곡선'],
 ['통합 API/CPU 성능','보류. native U 원점/축 및 공통profile 제약','물리 의미가 검증된 U-N 기준선 확보'],
 ['CPU 각도+native 거리','비영 Distance 조합 거부','원점 의미를 보존하는 adapter 설계·회귀'],
 ['Noise 나머지 하위 모델','Angular-hitpoint/Distance CPU 미구현','ReturnOccurrence·signed distance 계약의 별도 stage'],
 ['Divergence / Intensity','이번 구현 범위에서 변경 없음','각 독립 모듈 계획과 후보/field 검증'],
 ['Sim-to-Real','실센서 비교 미수행','실측 데이터와 calibration/오차 비교'],
],[.25,.38,.37])
section('기록과 회귀의 한계')
add('기능 회귀는 현재 정적 StreetCanyon과 테스트 fixture의 생명주기·경로 전환을 다룬다. 모든 동적 World/asset/리턴 정책을 검증했다는 뜻은 아니다. FIRST의 unique ray_idx를 검사했으며 multi-return 후보·정책 보존의 완료로 확대하지 않는다.')
add('첫 실행의 yield 필드 누락, 이전 비동기 진단 회수 전 drain 누락, 테스트 Editor World 오염은 수정 후 최종 회귀에서 통과했다. 재생성run01의 PIE 종료 예약 문제는 종료 완료 장벽으로 수정했다. run02의 수신 검사는 World 시각 초기화를 이전 World와 비교해 실패했으므로 성공으로 바꾸지 않았다. 최종 checker는 명시적 World UTC 경계와 DDS source timestamp로 World/topic 내 시간 순서를 검사한다. 실제 DDS 회귀에서 새 World 초기화 통과와 같은 World 역행 거부를 확인했다. 실패 raw를 보존하고 최종 통계는 최종 실행 ID만 사용했다.','small')
add('PPT는 본 보고서의 발표 초안이며 데이터 표와 차트를 편집할 수 있다. 이전 화면은 명시한 prototype 범위의 실제 캡처다. 이번 성능은 headless NullRHI 실행이며 새 렌더링 FPS 또는 이번 runtime의 rviz2 영상으로 표시하지 않는다.','small')
src('Docs/EXPERIMENT_PROTOCOL.md / SENSOR_MODEL_IMPLEMENTATION_PLAN.md / Noise01·02·04 및 단계 기록')

def footer(canvas,doc):
 canvas.saveState();canvas.setStrokeColor(LINE);canvas.line(44,40,W-44,40)
 canvas.setFont('Malgun',8);canvas.setFillColor(GRAY);canvas.drawString(44,26,'GP · Angular-ray 운영 구현 및 검증 · 2026-10-25')
 canvas.drawRightString(W-44,26,str(doc.page));canvas.restoreState()
SimpleDocTemplate(str(OUT),pagesize=A4,rightMargin=44,leftMargin=44,topMargin=42,bottomMargin=53,title='GP Angular-ray 운영 구현·검증 보고서',author='GP Project').build(story,onFirstPage=footer,onLaterPages=footer)
print(OUT)
