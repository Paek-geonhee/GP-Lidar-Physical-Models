from pathlib import Path
from xml.sax.saxutils import escape
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle, PageBreak
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.pagesizes import A4

ROOT=Path('C:/Users/user/Desktop/GP')
OUT=ROOT/'Docs/Reports/GP_Physical_Models_Preparation_2026-10-17_v1.2.pdf'
pdfmetrics.registerFont(TTFont('Malgun','C:/Windows/Fonts/malgun.ttf'))
pdfmetrics.registerFont(TTFont('MalgunBold','C:/Windows/Fonts/malgunbd.ttf'))
pdfmetrics.registerFontFamily('Malgun',normal='Malgun',bold='MalgunBold')
NAVY=colors.HexColor('#153047'); TEAL=colors.HexColor('#147D82')
GRAY=colors.HexColor('#536475'); LIGHT=colors.HexColor('#EEF4F7'); LINE=colors.HexColor('#D5E0E6')
W,H=A4; WIDTH=W-88
styles={
 'body':ParagraphStyle('body',fontName='Malgun',fontSize=10.1,leading=16,spaceAfter=8,wordWrap='CJK',textColor=NAVY),
 'small':ParagraphStyle('small',fontName='Malgun',fontSize=8.4,leading=13,spaceAfter=6,wordWrap='CJK',textColor=GRAY),
 'h1':ParagraphStyle('h1',fontName='MalgunBold',fontSize=23,leading=32,spaceAfter=14,textColor=NAVY,wordWrap='CJK'),
 'h2':ParagraphStyle('h2',fontName='MalgunBold',fontSize=13,leading=20,spaceBefore=10,spaceAfter=7,textColor=TEAL),
 'cell':ParagraphStyle('cell',fontName='Malgun',fontSize=9,leading=14,wordWrap='CJK',textColor=NAVY),
 'head':ParagraphStyle('head',fontName='MalgunBold',fontSize=9,leading=14,wordWrap='CJK',textColor=colors.white),
}
story=[]
page_index=0
def p(t,style='body'): return Paragraph(t,styles[style])
def add(t,style='body'): story.append(p(t,style))
def section(t): add(t,'h2')
def table(head,rows,widths):
 data=[[p(escape(x),'head') for x in head]]+[[p(x,'cell') for x in row] for row in rows]
 obj=Table(data,colWidths=[WIDTH*x for x in widths],hAlign='LEFT',repeatRows=1)
 obj.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),NAVY),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),9),('RIGHTPADDING',(0,0),(-1,-1),9),('TOPPADDING',(0,0),(-1,-1),8),('BOTTOMPADDING',(0,0),(-1,-1),8),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,LIGHT]),('LINEBELOW',(0,0),(-1,0),1,TEAL),('LINEBELOW',(0,1),(-1,-1),.4,LINE)]))
 story.extend([obj,Spacer(1,8)])
def callout(title,text):
 obj=Table([[p(title,'h2')],[p(text)]],colWidths=[WIDTH])
 obj.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,-1),LIGHT),('BOX',(0,0),(-1,-1),.6,LINE),('LEFTPADDING',(0,0),(-1,-1),13),('RIGHTPADDING',(0,0),(-1,-1),13),('BOTTOMPADDING',(0,-1),(-1,-1),10)]))
 story.extend([obj,Spacer(1,8)])
def page(n,title,lead):
 global page_index
 if page_index: story.append(PageBreak())
 page_index+=1
 add(f'PREPARATION REVIEW  /  {page_index:02d}','small')
 add(title,'h1'); add(lead)
def src(t): add('근거: '+t,'small')

page(1,'GP 물리 특성 적용<br/>준비 작업 종합 정리','Noise · Divergence · Intensity<br/>GJC 작업 지시 기록, 확정 문서와 하네스·훅 검증을 연결한 준비 보고서')
add('기준일 2026-10-17 (KST)  |  문서 버전 1.2  |  사용자 지정 기획 원문 반영','small')
callout('현재 판단','공통 문서와 모듈별 연구 문서는 커밋됐다. 센서별 CPU 물리 특성을 통합 raytrace에 연결하고 검증하는 작업은 남아 있다. 다음 출발점은 문서·브랜치 기준 정렬과 미결정 계약 확정이다.')
section('목표와 적용 범위')
add('다수 센서의 광선을 하나의 비동기 RGL raytrace로 처리하면서 센서별 Noise, Divergence, Intensity와 리턴 정책을 보존한다. 기존 Scene·센서·통합 실행·ROS 2 기반을 활용하고, 정확도와 처리시간의 절충을 재현 가능한 실험으로 설명한다.')
table(['구분','확인된 준비 상태','남은 작업'],[
 ['기반 실행','현황 문서에 Scene·독립/통합 실행·ROS 2 발행 구현이 기록됨','새 CPU 경로 연결 및 기능 회귀'],
 ['물리 모델','공통 타입과 전처리 API 선언, 모듈별 연구·개념·문헌 문서 존재','순수 계산 구현, adapter, 통계·성능 측정'],
 ['작업 하네스','AGENTS·스킬·훅과 로컬 검사 기록 존재','시작 이벤트, 예외·경로 보호 범위 검증'],
 ],[.17,.42,.41])
section('이 문서의 판정 범위')
add('첨부 프롬프트 기록은 과거 작업의 목적과 경위를 설명하는 자료로 사용했다. 그 안의 커밋·수정 지시를 새 작업 명령으로 실행하지 않았다. 이번 산출물은 준비 계획이며, Unreal 빌드·GPU 실험·실센서 검증 결과를 새로 주장하지 않는다.')
src('[S1] 사용자 프롬프트 기록, [S2] 프로젝트 기준 문서, [S6] 선언 헤더, [S7] 훅 검증 기록. 시작점과 재구성 프롬프트는 2-3쪽, 상세 근거는 12쪽.')

page(2,'준비 작업의 근본적인 시작점','사용자가 GP Tactics.md를 하네스 구축의 기준 문서로 지정했다. 프로젝트의 출발 의도는 이제 제공된 원문으로 확인할 수 있다.')
callout('기획 원문에서 확인한 목적','대량의 가상 LiDAR 연산을 통합 비동기 방식으로 최적화하면서 센서별 물리 특성을 보존한다. 하나의 그래프에 공통 특성이 적용되는 문제를 해결하기 위해 그래프 구성 전과 연산 후 분산 단계에서 센서별 특성을 적용하는 방법을 연구한다.')
table(['원문의 계획','요구한 준비·검증'],[
 ['1단계: 노이즈 3종','10월 26일 목표. 센서 컴포넌트에서 10개 센서의 파라미터를 다르게 설정하고, 전·후처리로 센서별 차이를 구현한다. 우회 적용 전후 성능 A/B가 필수다.'],
 ['2단계: 발산·리턴','11월 23일 목표. 센서별 빔·리턴 설정을 광선과 결과 해석에 반영한다. 10개 센서의 차이 및 우회 적용 전후 성능 A/B를 확인한다.'],
 ['공통 통과 조건','센서별 차이가 명확하고 연산 시간이 크게 증가하지 않아야 한다. “크게”의 수치 기준은 원문에 없어 실험 전에 확정해야 한다.'],
 ],[.27,.73])
section('원문과 후속 설계의 경계')
add('원문의 “3종류의 노이즈”는 현재 Noise 내부의 Angular-ray·Angular-hitpoint·Distance로 구체화된다. Noise·Divergence·Intensity라는 세 독립 모듈 구성은 후속 프로젝트 지침이다. 원문은 감쇠를 언급하지만 Intensity 독립 모듈이나 확대 감쇠 모델을 1단계 필수로 지정하지 않는다.')
add('AGENTS·스킬·SessionStart·PreToolUse, 세부 데이터 계약과 수치 판정 기준도 후속 구체화다. 원문의 날짜에는 연도가 없어 2026년은 현재 프로젝트 기준 해석이다. 원문에 서술된 효율성 확인은 원시 데이터·실행 ID를 갖춘 새 측정 증거로 취급하지 않는다.')
section('하네스로 이어지는 준비 작업 [해석]')
add('이 목적을 에이전트가 일관되게 수행하도록 참조 문서, 모듈 범위, 계약, 검증 절차와 보호 규칙을 연결한다. 기획 기준은 확인됐지만 GJC에 입력한 실제 최초 프롬프트는 확인되지 않았으므로 다음 쪽은 재구성안으로 유지한다.')
src('[S8] 사용자 지정 GP Tactics.md 원문, [S1] 문서 정비 요청 기록, [S2-S5] 후속 프로젝트·모듈 설계.')

page(3,'하네스 작업 시작 프롬프트','[재구성안] 기준 문서의 목적을 현재 작업 지시로 전환한 초안이다. 기획 원문과 후속 설계를 함께 반영했으며 실제 GJC 최초 프롬프트의 인용이나 복원본은 아니다.')
callout('기준 문서를 작업 지시로 전환한 초기본','GP Tactics.md를 기준으로 통합 비동기 LiDAR 연산의 효율성과 센서별 물리 특성을 함께 보존하려고 한다. 먼저 노이즈 3종, 이어 발산·리턴의 전·후처리와 10개 센서 데모, 우회 전후 A/B를 준비해줘. 현재 추가된 Intensity 모듈 범위도 구분하고, 이를 일관되게 수행할 문서·지침·스킬·하네스 및 훅을 정비해줘.')
section('재구성한 작업 요구사항')
add('<b>1. 현재 상태부터 확인해줘.</b> 실제 소스·설정·기존 검증 기록을 대조해 이미 있는 기반, API 선언만 있는 부분, 아직 연결되지 않은 기능과 미검증 항목을 구분해줘. 누락 문서와 근거 공백은 명시하고 측정값을 추정하지 말아줘.')
add('<b>2. 공통 기준 문서를 준비해줘.</b> 현황, 목표·순서, 데이터·좌표·스레드 계약, 실험·판정 기준을 역할별로 정리하고 읽기 순서를 정해줘. 문서와 코드가 다르면 차이를 기록하고 후속 수정 항목을 남겨줘.')
add('<b>3. 세 물리 모듈의 독립 작업 범위를 정해줘.</b> Noise 안의 세 하위 모델을 구분하고, Divergence 후보 생성과 리턴 선택, Intensity 입력·평가 경계를 정리해줘. 모듈마다 연구 계획·핵심 개념·문헌 요약을 준비하고 작업 브랜치와 공통 파일의 협업 경계를 명시해줘.')
add('<b>4. 작업 지침을 하네스와 훅에 연결해줘.</b> 세션 시작 시 읽을 기준과 현재 작업 범위를 안내하고, 도구 사용 전에 보호 경로 변경을 검사하도록 구성해줘. 훅의 허용·차단·실패 동작과 한계를 문서화하고 정상 작업을 막는지도 확인해줘.')
add('<b>5. 구현과 검증으로 이어질 준비 조건을 정해줘.</b> zero/native/CPU 기준선, 안정된 센서·capture·ray 식별자, native 중복 적용 방지, 원시 데이터 보존 규칙을 고정해줘. 순수 계산, 독립 경로, 통합 경로, ROS 수신, 정확도·성능 비교로 이어질 완료 조건을 정리해줘.')
add('<b>6. 사용자가 검토 가능한 결과를 남겨줘.</b> 변경한 문서·설정·훅, 확인한 근거, 실행한 검사와 보류 항목을 묶어 보고해줘. 각 워크트리의 문서와 커밋을 추적하고 기존 자산·native 바이너리·원시 기록을 보호해줘.')
section('재구성의 근거와 사용 제한')
add('기본 목적·단계는 기획 원문 [S8], 요구사항 1·2·6은 제공된 문서 정비·커밋 기록 [S1], 3·5는 프로젝트 지침과 모듈 문서 [S2-S5], 4는 실제 훅의 역할 [S7]을 바탕으로 합성했다. 세부 규칙이 최초 요청에 모두 있었는지는 확인되지 않는다. 이 초안은 준비 작업의 목적 설명 또는 새 작업 계획의 출발점으로 사용할 수 있으며, 과거 지시의 증거나 새 실행 승인으로 취급하지 않는다.','small')

page(2,'문서와 워크트리의 현재 기준','파일 존재, 확정 커밋, 내용의 최신성을 각각 확인해야 한다. 문서가 커밋됐다는 사실만으로 구현이나 측정이 완료되지는 않는다.')
table(['워크트리 / 브랜치','HEAD','확정된 문서'],[
 ['GP / main','2d94c4e','공통 기준 문서 세트. 새 문서 5개가 이 커밋에 포함되며 PROJECT_ROADMAP은 기존 추적 문서다.'],
 ['GP-noise / feature/noise-preprocessing','8404d22','Noise 01·02·03. 최근 문헌 보강 커밋 483d067'],
 ['GP-divergence / feature/divergence-preprocessing','5a030b3','Divergence 01·02·03. 최근 문헌 보강 커밋 ce913c6'],
 ['GP-intensity / feature/intensity-preprocessing','21cbf38','Intensity 01·02·03. 최근 문헌 보강 커밋 e523e9e'],
 ],[.42,.16,.42])
section('공통 문서 세트의 역할')
add('<b>README</b>는 진입점, <b>PROJECT_STATUS</b>는 현황, <b>PROJECT_ROADMAP</b>은 목표·순서, <b>SENSOR_MODEL_IMPLEMENTATION_PLAN</b>은 데이터·좌표·스레드 계약, <b>EXPERIMENT_PROTOCOL</b>은 비교·측정·판정 기준이다. <b>PROJECT_TACTICS_SOURCE</b>는 사용자 지정 기획 원문과 출처·후속 설계의 경계를 기록한다.')
section('착수 전에 정리할 불일치')
add('1. 세 feature 브랜치와 main의 merge base는 9ee904a다. 공통 문서 커밋 2d94c4e를 아직 포함하지 않으므로, 후속 구현 전에 브랜치에 반영하고 모듈 문서의 “공통 문서 누락” 설명도 갱신한다. [계획]')
add('2. 기준 문서는 2d94c4e에 커밋됐다. 이번에 기획 원문을 반영하고 PROJECT_STATUS의 오래된 미추적 표기를 정정했다. 이번 보완은 아직 로컬 변경이며 feature 브랜치에는 반영하지 않았다.')
add('3. 로드맵에는 과거 클래스명과 초기 기반을 다음 구현 대상으로 둔 문장, Intensity를 후속 후보로 둔 내용이 남아 있다. 현재 AGENTS의 3종 모듈 방향 및 현황과 대조해 목표·완료 조건을 갱신한다. [계획]')
src('[S2] 공통 문서, [S3-S5] 모듈 문서. Git worktree/HEAD/merge-base를 이번 작성에서 재확인. 브랜치 병합은 실행하지 않음.')

page(3,'GJC 작업 기록과 하네스·훅','하네스는 작업 범위와 근거 확인을 돕는다. 물리 모델의 정확도 판정에는 별도의 실행 결과가 필요하다.')
table(['층','준비된 내용','확인 또는 후속 작업'],[
 ['사용자 작업 기록','현황 문서 생성 → 누락 문서 보완 → 각 워크트리 커밋 → 프롬프트 기록','과거 요청의 기록이다. 기획 원문이나 실험 증거로 대체하지 않는다.'],
 ['AGENTS / 스킬','문서 읽기 순서, 모듈별 범위, 좌표·스레드·원시 기록 규칙','공통 계약과 모듈 01·02를 같이 읽고 03으로 출처·한계를 추적한다.'],
 ['SessionStart','AGENTS와 현황·로드맵·설계·실험 문서 경로 안내','README·원문 상태·현재 모듈 문서 안내 및 누락 경고를 검토한다.'],
 ['PreToolUse','보호 경로 검사. 이번 제작 중 실제 도구 호출 차단 확인','허용·차단·오탐·간접 경로와 정상 문서 작업의 범위를 검증한다.'],
 ],[.20,.38,.42])
section('로컬 검사와 이번 실제 관찰')
add('기존 기록에는 설정 파싱, Python 구문, 문맥 출력, 직접 보호 경로 차단, 일반 편집 허용, 잘못된 JSON의 fail-open 검사가 통과한 것으로 남아 있다. Windows 명령은 py -3에서 python -c로 조정됐고 아직 main의 로컬 변경이다.')
add('이번 PDF 제작 중 tmp/pdfs 및 output/pdf 폴더 생성 요청이 PreToolUse 훅에 차단됐다. 실제 shell 호출 차단은 확인했으나 SessionStart와 전체 도구 경로 검증은 남아 있다. 정상 문서 산출물은 Docs/Reports에 저장했다. 훅의 보호 범위가 허가된 문서 작업까지 제한하는 사례로 기록한다.')
section('후속 검증 절차 [계획]')
add('정의·Python 런타임 확인 → 사용자 검토·신뢰 상태 확인 → 루트/하위 폴더 시작 이벤트 → 합성 입력과 무해한 임시 대상의 허용·차단 → 오류·시간초과 기록 순으로 진행한다. 정의 해시, 입력/출력, 종료 코드, 실행 ID를 보존한다. 문자열 검사는 변수 경로를 해석하지 못하고 .codex 전체를 보호하지 않으며 승인된 단일 편집도 차단할 수 있어 정책 정합화가 필요하다.')
src('[S1] 프롬프트 기록, [S7] 훅 설정·스크립트·검증 기록, 이번 도구 실행의 PreToolUse 차단 결과.')

page(4,'공통 파이프라인과 데이터 계약','모듈별 순수 계산을 연결하기 전에 좌표 상태, 식별자, 공유 Scene 수명과 native/CPU 선택을 확정한다.')
table(['순서','처리 단계','핵심 계약'],[
 ['01','Game Thread snapshot','센서 설정·pose·ID·capture sequence를 값으로 복사'],
 ['02','Noise angular-ray','센서-local 방향 교란 후 Divergence sample 생성'],
 ['03','RGL raytrace / compact','공유 Scene 교차 → ray index로 sidecar 복원 → 후보 선택'],
 ['04','Noise 후처리 / Intensity','angular-hitpoint → distance → 최종 intensity 평가'],
 ['05','출력 변환 / publish','센서-local 출력·XYZ/distance·topic/frame/timestamp 정합'],
 ],[.10,.34,.56])
section('보존해야 할 값')
add('SensorId, CaptureSequence, LocalRayIndex, DivergenceSampleIndex를 capture 불변 메타데이터로 둔다. RGL_FIELD_RAY_IDX_U32는 실제 제출 ray와 sidecar를 연결한다. dual return의 중복 ray index는 정상이며 출력 배열 위치로 센서를 추정하지 않는다.')
add('UObject 조회와 pose·설정 스냅샷은 Game Thread에서 하고 worker에는 값·배열만 전달한다. process-global Scene의 갱신·run·readback·release 순서를 함께 보장한다. pending 작업 중 graph를 수정·파괴하지 않고 모드 변경·센서 해제·World 종료를 처리한다. busy 정책은 DropNewest, depth 1을 기준으로 한다.')
section('구현 전 반드시 확정할 경계 [계획]')
add('UE 위치는 cm·왼손, native 입력은 RGL m·오른손이며 변환은 FRGLCoordinateConverter를 따른다. 공통 snapshot의 Position/Origin 길이 단위와 DistanceMeters의 관계, 센서-local 후처리와 마지막 출력 변환 경계는 더 구체화해야 한다. 각 버퍼의 frame·길이 단위·변환 시점을 표로 고정해 100배 오차와 중복 변환을 예방한다.')
add('Strongest 선택은 최종 Intensity 평가보다 앞에 있다. 선택 점수로 쓸 native 후보 intensity/reflectivity의 출처를 별도로 확정해야 한다. 최종 intensity를 선택에 쓰도록 순서를 바꾸려면 공통 설계와 실험 기준을 함께 개정한다.')
src('[S2] 구현 계획·AGENTS, [S3-S5] 모듈 개념, [S6] 공통 타입. 도식은 목표 경로이며 현재 graph 연결 상태를 뜻하지 않음.')

page(5,'Noise 준비 작업','Angular-ray, Angular-hitpoint, Distance는 Noise 모듈의 세 하위 모델이다. 각 하위 모델의 적용 위치와 검증 결과를 독립적으로 관리한다.')
table(['하위 모델','입력·적용 위치','필수 불변식'],[
 ['Angular-ray','센서-local 방향의 수평·수직 Gaussian 오차. raytrace 전 적용','교란 방향으로 실제 교차를 다시 계산한다.'],
 ['Angular-hitpoint','hit compact·후보 선택 뒤 센서 원점 기준 hit 방향 회전','raytrace 재실행 없음. 표면 이탈 가능성을 별도 평가한다.'],
 ['Distance','각도 후처리 결과의 방사 방향을 유지하며 거리 편향·표준편차 적용','XYZ와 distance 동시 갱신. 앞선 각도 결과를 보존한다.'],
 ],[.23,.40,.37])
section('알고리즘·재현성 계약 [계획]')
add('거리 표준편차 후보는 sigma(d) = base + rise × d이며 base는 m, rise는 m/m다. 보정 방향은 현재 hit에서 계산하고 P_new = O + d_new × u_new를 유지한다. 위치가 cm이면 거리 m와의 변환을 명시해야 한다. 설정 각도는 degree, 내부 삼각함수는 radian으로 구분한다.')
add('난수 키는 안정 SensorId + CaptureSequence + LocalRayIndex + ModelTag를 포함한다. sample별 noise가 필요한 단계는 DivergenceSampleIndex도 포함하되, angular-ray는 sample 확장 전에 적용된다는 순서와 일치시킨다. native RNG와 CPU의 bitwise 일치를 요구하지 않는다.')
section('착수 전 결정')
add('Gaussian 생성 방식, 각도 평균의 축별 의미, 수직 방향·wrap/clamp 처리, d=0 hit 정책, 음수 거리 보정의 clamp 편향, invalid 입력 처리, 하위 모델별 on/off 설정을 확정한다. 공통 구조에는 모듈 bEnabled가 있으므로 하위 모델 선택 전달 방식도 구현 계약으로 남긴다.')
section('구현·검증 산출물')
add('세 Apply API의 순수 계산 구현과 snapshot adapter를 준비한다. zero identity, 고정 키 재현성, finite 값, 비음수 거리, XYZ-distance 동기화, non-hit 보존, compact·dual-return 메타데이터를 검사한다. 5/20/50 m 평면과 경계 표적에서 bias·표준편차·분위수를 기록하고 angular 모델별로 비교한다.')
callout('완료 판정','순수 함수 통과 → native/CPU 중복 제거 → 독립·통합 비교 → 센서별 분포와 처리비용 기록. 문헌 조사나 API 선언만으로 완료 처리하지 않는다.')
src('[S3] Noise 01·02·03, [S2] 실험 프로토콜, [S6] Noise API/설정 선언.')

page(6,'Divergence와 리턴 정책 준비','빔 footprint 안에서 실제 ray 교차 후보를 만들고 원래 ray별로 모은 뒤 출력 리턴을 선택한다.')
section('후보 생성과 재매핑 [계획]')
add('중심 ray는 sample index 0으로 보존하고 보조 ray에 고유 sample index를 부여한다. 센서-local 직교기저로 H/V footprint 방향을 만든 후 RGL 입력으로 변환한다. 제출 ray index → sidecar → (SensorId, CaptureSequence, LocalRayIndex) 그룹 순으로 결과를 복원한다.')
table(['확정할 항목','준비할 결정 및 증거'],[
 ['각도 정의','전각/반각을 설정에 명시. 전각 선택 시 반축 후보 A(r)=r×tan(H/2), B(r)=r×tan(V/2). native와 같은 정의라고 가정하지 않는다.'],
 ['샘플 정책','중심 유지, 보조 개수·타원/선형 domain·stratified 또는 저분산 규칙·경계 포함 여부·seed를 고정한다.'],
 ['후보와 리턴','실제 hit만 First/Second/Last/Strongest·dual 선택에 사용. 동률 정렬, 부족 후보, 중복 표면 및 return occurrence 규칙을 정한다.'],
 ['선택 점수','Strongest에 필요한 후보 intensity/reflectivity 출처와 선택 시점을 Intensity 계약과 함께 고정한다.'],
 ],[.22,.78])
section('시험 장면과 비용')
add('큰 평면, 얇은 기둥·와이어, 두 깊이 판, 모서리·가림, 빈 공간에서 hit/miss·entity·거리·후보 수·footprint coverage를 기록한다. N=0/1/3/5/9는 연구 문서의 보조 ray 후보 개수이며 확정 기본값이 아니다. 실제 ray 배수와 readback·후처리 비용을 함께 측정한다.')
section('zero/native/CPU 판정')
add('zero는 단일 중심 ray identity, native는 기존 RGL divergence·return 기준선, CPU는 중심+보조 ray 생성 및 명시적 후보 선택 경로다. H 또는 V 한 축만 0인 조건, sample 중복, 고정 seed 재현성, compact와 dual return 재매핑을 포함한다.')
callout('완료 판정','실제 후보 trace, 안정된 메타데이터, 리턴 선택 근거, N별 정확도·비용 비교를 보존한다. 숨은 표면 리턴을 기존 hit 복제로 만들지 않는다. native 결과도 비교 기준선이며 실세계 정답은 아니다.')
src('[S4] Divergence 01·02·03, [S2] 공통 구현·실험 문서, [S6] BuildSamples 선언.')

page(7,'Intensity 준비 작업','기본값·native intensity·material reflectivity를 서로 다른 입력으로 관리하고, 값의 출처가 최종 PointCloud와 ROS 2까지 이어지게 한다.')
section('우선순위와 현재 미결정 사항')
add('연구 문서의 후보 우선순위는 유효 native/entity intensity → material 모델 → DefaultIntensity다. ReflectivityAlpha와 material reflectivity는 같은 값이 아니다. 결합식·입력 스케일·상한·비활성 의미는 아직 확정되지 않았다. 거리 감쇠·입사각 보정·calibration 확대는 별도 범위다.')
table(['결정 항목','구현 전 확인할 내용'],[
 ['센서별 효과','유효 native가 항상 우선하면 센서별 CPU default/alpha가 결과에 영향을 주지 않을 수 있다. native 통과 모드와 센서별 재계산 모드를 명시한다.'],
 ['입력 유효성','FRGLIntensityInput의 Reflectivity 기본값은 1.0이고 별도 존재 플래그가 없다. 미제공과 실제 reflectivity=1을 구분하는 계약을 정한다.'],
 ['재질 adapter','Game Thread에서 material/entity 정보를 snapshot으로 추출하고 worker에는 값만 전달한다. 결합식은 데이터와 검증 근거가 확보된 뒤 정한다.'],
 ['disabled / invalid','native 보존 또는 입력 identity를 확정한다. NaN/Inf·음수·non-hit·fallback 처리와 출처 기록을 정의한다.'],
 ],[.23,.77])
section('출력 계약과 검증')
add('모듈은 좌표·거리·ray index·point count를 바꾸지 않는다. 출력 intensity는 유한해야 하며 비음수 정책을 확정한다. raw/native 스케일을 보정된 reflectance 단위로 표현하지 않는다. 난수는 사용하지 않는 결정론적 경로를 기본 후보로 둔다.')
add('기본 평면, 서로 다른 재질, 동일 재질의 거리 차이, invalid·non-hit 입력을 준비한다. native/default/material 우선순위와 센서별 차이를 검사하고, PointCloud와 실제 ROS 2 수신 메시지의 intensity 값·datatype·offset·point_step·frame·timestamp·point count를 대조한다.')
callout('완료 판정','입력 출처와 fallback이 명확하고 센서별 설정 변화가 설계대로 반영돼야 한다. native/CPU 이중 보정 없이 독립·통합 결과와 publisher/subscriber field 정합성을 확인한다.')
src('[S5] Intensity 01·02·03, [S6] FRGLIntensityInput 및 Apply 선언. 충돌 항목은 문서·헤더 대조에서 도출한 설계 검토 사항.')

page(8,'실행 순서와 단계별 완료 조건','아래 순서는 이번 종합 정리의 실행 제안이다. 기존 문서의 목표와 판정 기준을 연결하며 새 완료 사실이나 일정 확약을 뜻하지 않는다.')
table(['단계','작업과 산출물','다음 단계 진입 조건'],[
 ['A 기준 정렬','공통 문서 반영, 과거 표기 정정, 3종 모듈 범위와 원문·후속 설계 구분','작업 브랜치에서 공통 문서와 모듈 01·02·03에 접근 가능'],
 ['B 계약 확정','단위·frame·capture·seed·sidecar·return 점수·Intensity 결정표','처리 순서와 입출력 의미에 충돌 없음'],
 ['C 순수 함수','Noise 3종, Divergence sample, Intensity 함수 및 기능 테스트','identity·경계값·재현성·메타데이터 검사 통과'],
 ['D 실행 연결','독립 adapter 확인 후 통합 graph 연결. native/CPU 선택과 Scene 수명 처리','재분배 정합, 모드 전환·센서 해제·World 종료 회귀 통과'],
 ['E 데모·측정','10개 센서 데모와 센서 수 확장. P0/P1, 정확도·시간·ROS 수신 기록','사전 tolerance·누락률 만족, raw data·반복 통계 보존'],
 ['F 결과 확정','현황·로드맵·모듈 문서 갱신 및 변경 범위별 커밋','구현·검증·측정·보류를 구분한 재현 보고서'],
 ],[.13,.45,.42])
section('일정과 범위 관리')
add('원문 [S8]의 날짜에는 연도가 없다. 현재 프로젝트 해석에 따라 AGENTS에는 2026-10-26 Noise 3종·10개 센서 데모·통계/A-B, 2026-11-23 보조 ray·리턴 선택·정확도/성능 비교 목표가 있다. 기존 로드맵의 단계·Intensity 위치에는 오래된 내용이 남아 있어 먼저 정합화해야 한다. Intensity 최소 계약·기능 확인을 준비하되 감쇠 모델 확대를 Noise 일정의 선행 조건으로 만들지 않는다.')
add('공유 타입·센서·Unified adapter는 세 모듈이 동시에 접촉하는 파일이다. 통합 담당과 수정 순서를 정하고 모듈별 변경 후 공통 경계 회귀를 수행한다. CUDA kernel, RGL fork, native DLL 교체는 측정으로 필요성이 확인되거나 별도 범위가 정해졌을 때 검토한다.')
src('[S2] AGENTS·로드맵·구현 계획, [S3-S5] 단계별 계획. 본 PDF 작성 중 구현·브랜치 통합은 실행하지 않음.')

page(9,'검증 조건과 기록 준비','실험 전에 비교군, 허용오차, 누락률, 실행 환경을 고정한다. 결과를 본 뒤 판정 한계를 맞추지 않는다.')
table(['항목','프로토콜 기준 또는 추가 준비'],[
 ['비교군','I=독립, U=통합, Z=zero, N=공통 native, C=센서별 CPU. 최소 I-Z / I-N / U-Z / U-C 및 I-N 대 U-C. 모듈별 조건을 따로 둔다.'],
 ['확장 비교 [계획]','I-C 대 U-C를 추가하면 모델 차이와 통합 구조 차이를 분리할 수 있다. 추가 조건은 실행 전 프로토콜에 기록한다.'],
 ['반복·센서 수','1/2/4/8/16개, 예산 허용 시 32개. warm-up 10초, 측정 30-60초, 조건당 최소 3회. 10개 데모는 별도 목적 조건으로 기록한다.'],
 ['공통 환경','동일 Scene·pose·ray pattern·range·return·profile·scan rate. P0=publish off / P1=on, RHI·전원·clock·버전 고정.'],
 ['기능·통계','센서/ray 재분배 오류·topic/frame 혼선·non-finite 0건. tolerance·scan 누락 허용률은 실행 전 확정. min/max/mean/median/p95/p99/표준편차 기록.'],
 ],[.23,.77])
section('시간 측정 경계')
add('Game Thread snapshot·전처리, worker 대기, graph 제출, GPU 완료/terminal yield 대기, readback, CPU 후처리, ROS format/publish, 전체 capture latency를 분리한다. rgl_graph_run 호출 시간만으로 GPU 완료 시간을 보고하지 않는다. native publish 완료와 외부 subscriber 수신도 별도로 확인한다.')
section('실행 기록 묶음')
add('&lt;raw-root&gt;/&lt;run-id&gt;/ 아래 manifest.json, conditions.json, unreal.log, insights.utrace, ros2/, pointcloud/, summary.csv를 보존한다. manifest에는 commit과 dirty diff 식별자, 설정 해시, UE/RGL/CUDA/OptiX/GPU/driver/ROS 버전을 적는다. raw-root와 tolerance는 착수 전에 확정하고 기존 실행을 덮어쓰지 않는다.')
add('기능 실행 후보: Scripts\\Run-RGLSceneTests.cmd / Run-RGLFpsBenchmark.cmd. ROS 확인 후보: Run-RGLLidarDemo.cmd / Check-RGLLidarTopic.cmd / Run-RGLLidarRViz.cmd. SceneTests는 전체 RGL.*와 FPS를 포함하므로 실행 전 -Inner.cmd 범위를 확인한다. 이번 PDF 작업에서는 실행하지 않았다.','small')
src('[S2] EXPERIMENT_PROTOCOL. 기본 환경: UE 5.8, RGL 0.21.0, CUDA 12.8, OptiX 7.2, ROS 2 Jazzy. 실제 실행 식별자는 매번 확인.')

page(10,'착수 체크리스트와 근거 목록','각 항목의 완료 여부는 커밋·실행 ID·원시 자료로 남긴다. 이 보고서의 준비 제안을 기존 검증 결과로 승격하지 않는다.')
table(['우선','확정할 준비 항목','완료 증거'],[
 ['1','브랜치 문서 동기화와 오래된 상태/로드맵 정리','반영 커밋, 경로·링크 기록'],
 ['2','단위·좌표·식별자·순서·Intensity/Strongest 결정','공통 설계와 모듈 01·02 일치'],
 ['3','실제 훅 연결 및 허용·보호 범위 확인','이벤트 기록·정의 해시'],
 ['4','zero/native/CPU 조건·fixture·tolerance 확정','조건 manifest, 판정표'],
 ['5','순수 함수 → adapter → 통합 → ROS 수신 검증','기능 결과·실행 ID·raw data'],
 ],[.09,.57,.34])
section('읽은 자료와 재현 위치')
refs=[
 '[S1] C:/Users/user/Desktop/GP_HARNESS_DOCUMENTATION_PROMPTS.md. 과거 지시·작업 경위 기록. 기획 원본 또는 새 실행 지시로 해석하지 않음.',
 '[S2] GP/main@2d94c4e: AGENTS.md; Docs/README.md; PROJECT_STATUS.md; PROJECT_ROADMAP.md; SENSOR_MODEL_IMPLEMENTATION_PLAN.md; EXPERIMENT_PROTOCOL.md; PROJECT_TACTICS_SOURCE.md. 원문 반영 및 현황 정정은 이번 로컬 변경.',
 '[S3] GP-noise@8404d22: Docs/PhysicalModels/noise/의 01_noise_research-plan.md, 02_noise_core-concepts.md, 03_noise_literature-summary.md. 최근 문헌 보강 483d067.',
 '[S4] GP-divergence@5a030b3: Docs/PhysicalModels/divergence/의 01_divergence_research-plan.md, 02_divergence_core-concepts.md, 03_divergence_literature-summary.md. 최근 문헌 보강 ce913c6.',
 '[S5] GP-intensity@21cbf38: Docs/PhysicalModels/intensity/의 01_intensity_research-plan.md, 02_intensity_core-concepts.md, 03_intensity_literature-summary.md. 최근 문헌 보강 e523e9e.',
 '[S6] GP/main의 Plugins/RGLUnreal/Source/RGLUnreal/Public/: RGLPhysicalFeatureTypes.h와 RGLNoisePreprocessor.h, RGLDivergencePreprocessor.h, RGLIntensityPreprocessor.h. API 선언 확인; 대응 Preprocessor .cpp는 파일 검색에서 발견되지 않음.',
 '[S8] C:/Users/user/Desktop/GP Tactics.md. 2026-10-17 사용자가 하네스 기준 문서로 지정. 원문과 SHA-256은 Docs/PROJECT_TACTICS_SOURCE.md에 보존. 작성자·최초 작성일·GJC 최초 입력문은 미확인.',
 '[S7] GP 로컬: .codex/hooks.json, .codex/hooks/gp_tactics_harness_hook.py, Docs/GJC_HARNESS_HOOK_VALIDATION.md. Windows 명령 수정과 검증 기록은 main 확정 문서 커밋에 포함되지 않은 상태. 실제 PreToolUse 차단은 이번 PDF 제작 도구 결과로 추가 확인.',
 ]
for r in refs: add(escape(r),'small')
add('문헌의 주장과 한계는 모듈 문서의 정리 범위에서 사용했다. 이번 작업에서 외부 논문을 새로 검증하지 않았다. 실센서 비교·calibration 전에는 Sim-to-Real 검증 완료로 판정하지 않는다.','small')

def decor(c,doc):
 c.setFillColor(TEAL);c.rect(44,H-35,30,3,fill=1,stroke=0)
 c.setFont('Malgun',8);c.setFillColor(GRAY);c.drawString(82,H-36,'GP  /  PHYSICAL MODEL PREPARATION')
 c.setStrokeColor(LINE);c.line(44,43,W-44,43)
 c.setFont('Malgun',8);c.drawString(44,29,'2026-10-17  |  근거·계획·검증 상태 구분')
 c.drawRightString(W-44,29,f'{doc.page:02d} / {page_index:02d}')
doc=SimpleDocTemplate(str(OUT),pagesize=A4,rightMargin=44,leftMargin=44,topMargin=58,bottomMargin=58,title='GP 물리 특성 적용 준비 작업 종합 정리',author='GP 프로젝트 문서 정리',pageCompression=1)
doc.build(story,onFirstPage=decor,onLaterPages=decor)
print(OUT)
