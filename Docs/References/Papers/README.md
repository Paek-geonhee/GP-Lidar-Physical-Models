# 모듈별 참조 논문 보관함

자료 조사에서 기존 Noise·Divergence·Intensity `01/02/03` 문서에 인용한 학술 논문을 모듈별로 보관한다. 원문 PDF와 서지 카드를 함께 관리하며, 공개 PDF가 없는 항목도 출처를 잃지 않도록 카드로 남긴다.

- 정리일: 2026-10-18 (Asia/Seoul)
- 학술 논문: 10편 / PDF 확보 4편 / PDF 미확보 6편
- 최초 조사일: 2026-10-17. 이번 보관일과 구분한다.

## 디렉터리

```text
Docs/References/Papers/
  README.md                 전체 색인과 보관 규칙
  catalog.json              서지·출처·확보 상태·경로·해시
  references.bib            기존 인용 논문 10편의 BibTeX
  supporting-sources.md     논문 외 기술서·API 출처
  noise/                    Noise 논문 PDF와 서지 카드
  divergence/               Divergence 논문 PDF와 서지 카드
  intensity/                Intensity 논문 PDF와 서지 카드
```

## 모듈별 목록

| 모듈 | 인용 논문 | PDF 확보 | PDF 미확보 |
|---|---:|---:|---:|
| [Noise](noise/README.md) | 2 | 1 | 1 |
| [Divergence](divergence/README.md) | 4 | 2 | 2 |
| [Intensity](intensity/README.md) | 4 | 1 | 3 |

## 상태와 보관 규칙

- `pdf_saved`: 출판사 또는 공공·기관 저장소에서 PDF를 저장하고 제목·DOI·페이지 수·SHA-256을 확인했다. 논문 전체 검토나 센서 모델 검증 완료를 의미하지 않는다.
- `reference_only`: DOI·출처·기존 조사 문서와 미확보 사유를 저장했다. 초록·서지 페이지를 PDF 원문으로 취급하지 않는다.
- 파일명은 `연도_저자_주제.pdf`, 대응 서지 카드는 같은 이름의 `.md`로 통일한다. 문헌 식별 ID는 `N-Pxx`, `D-Pxx`, `I-Pxx`를 사용하고 기존 ID를 재할당하지 않는다.
- 새 논문은 DOI 중복을 확인하고 해당 모듈 폴더·서지 카드·`catalog.json`·`references.bib`·모듈 목록·관련 `03` 요약을 함께 갱신한다. 같은 논문을 여러 모듈이 사용하면 원본 하나를 보관하고 다른 모듈 목록에서 링크한다.
- PDF는 수정하거나 기존 판본 위에 덮어쓰지 않는다. 새로운 판본은 날짜·버전 접미사로 구분하고 다운로드 URL·확인일·해시를 따로 기록한다.
- 저자 기탁본과 출판본을 구분한다. 공개 접근 및 원본의 권리 고지는 별도 재배포 허용과 동일하지 않다. 공개·배포 시 해당 라이선스를 따른다.
- 논문 내용의 설계 적용·한계는 기존 모듈 `01/02/03` 문서에 유지한다. 논문 보관으로 `progress.json` 단계나 물리 모델 완료 상태를 승격하지 않는다.
- 기술서·공식 문서·로컬 헤더는 [논문 외 출처 목록](supporting-sources.md)에 둔다.

## 목록 파일

- [catalog.json](catalog.json): 프로젝트 루트 기준 PDF 경로, DOI, 원문 안내 URL, 실제 다운로드 URL, 상태·버전·해시·다운로드 실패 기록.
- [references.bib](references.bib): 논문 식별 ID를 citation key로 사용한 서지 목록. 원문이 없는 논문도 포함한다.
- [문서 진입점](../../README.md)

## 논문 인용과 구현 계획의 연결

[논문→구현 계획 추적표](implementation-citation-map.md)에 10편의 근거 위치·채택 내용·단계·시험 ID를 정리했다. 각 논문 카드에는 확인 범위와 직접 가져오지 않은 내용·남은 공백도 기록한다. [JSON](implementation-citation-map.json)으로도 확인할 수 있다.
