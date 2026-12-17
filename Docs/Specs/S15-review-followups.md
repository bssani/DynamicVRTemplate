# S15 리뷰 후속 — 부품 정리 경고를 항목마다, README 한 줄

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S15. 시험 없음(Quest 시험 바뀌지 않음) |
| 결정 근거 | S14 리뷰 R1-1, S13 리뷰 R1-1(사용자 2026-12-17: 제안 2건을 명세로 넘김) |
| 베이스 브랜치 | 이 명세 커밋이 들어간 `main` |
| 작업 브랜치 | `codex/S15-review-followups` |
| 리뷰 파일 | `Docs/Reviews/S15-review-followups.md` |
| 에디터 작업 | 없음 |
| 상태 | 명세 — 구현 전(2026-12-17) |

**동작은 바꾸지 않는다.** 어떤 부품이 빠지고 남는지는 S14 D3 그대로다. 로그 문구와 README만 바뀐다.

## 0. 확인한 사실

- 부품 정리는 `ADvtStaticCarSet::InitializeVariants`(`Source/DynamicVRTemplate/Cars/DvtStaticCarSet.cpp:89-123`)에서 한다.
  - 첫 번째 `RemoveAll`(`:95`)이 null·루트 자신·그 차 루트 밑이 아님·중복을 뺀다.
  - 두 번째 `RemoveAll`(`:105`)이 중첩을 뺀다.
  - 경고는 끝에 차마다 개수 한 줄뿐이다(`:120`, `Removed %d invalid variant part entries from car %s.`).
- 시험 `DynamicVRTemplate.S14.E5.CleanParts`가 그 한 줄을 기대한다(`Tests/DvtStaticViewTests.cpp:341`, `AddExpectedError(... "Removed 6 invalid variant part entries from car" ..., 1)`).
- 차 루트 정리 경고는 이미 항목마다 한 줄이다(`DvtStaticCarSet.cpp:43`·`:50`·`:60`). 여기에 맞춘다.
- README "Operator window"(`README.md:119-121`)에 정렬 레벨에서는 창이 열리지 않는다는 말이 없다. 정렬 레벨은 엔진 PlayerController를 쓰므로 창을 열지 않는다(S4 D5, 창은 `ADvtPlayerController`가 있어야 열림 — `Operator/DvtOperatorModel.cpp:15`).

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **빠진 부품마다 Warning 한 줄** | 개수 한 줄을 지우고, 빠진 항목마다 `UE_LOG(LogDvtStaticCarSet, Warning, …)` 한 줄을 남긴다. 한 줄에 넣을 것: 차(루트 Actor 이름), variant(번호와 `DisplayName`), 부품(Actor 이름, null이면 `None`), 이유. 이유 낱말 5개: `null`, `car root`, `not under car root`, `duplicate`, `nested`. 예: `Skipping variant part Hood_01 in car Car_A variant 1 (Hood High): duplicate.` 문구 모양은 구현자가 정하되 위 다섯 가지가 다 있어야 한다 |
| D2 | **README 한 줄** | "Operator window" 절에 "Neither calibration level opens this window."(또는 같은 뜻) 한 문장 |

## 2. 지켜야 할 조건

- 부품 정리 결과(남는 부품, variant 개수, 보이기)는 S14와 같다. S14 시험의 기대값은 로그 기대만 바꾼다.
- 헤드셋 글 없음. 로그는 `UE_LOG`만.
- 코드·로그 문구는 영어.

## 3. 구현자가 정할 것

- 로그 문구 모양(D1의 다섯 가지 포함).
- 이유를 어디서 정하는지(첫 `RemoveAll` 안에서 분기).

## 4. 경계 상황과 시험(자동화)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | S14 E5 부품 세트 그대로 | 빠진 6개가 각각 한 줄씩, 이유가 맞음: null 1, car root 1, not under car root 1, duplicate(같은 variant·다른 variant) 2, nested 1. 시험 이름이나 지금 시험 안에서 `AddExpectedError`를 이유별 개수로 바꾼다. S14 E5의 위 숫자가 실제 시험 데이터와 다르면 시험 데이터를 따르고 보고에 적는다 |
| E2 | 빠진 게 없음 | 부품 Warning 없음(S14 E1 시험에서 예상 밖 경고가 없음) |

## 5. 범위 밖

- 부품 정리 규칙 바꾸기, 에디터 안 검증(Map Check 등), 진행자 창에 경고 보이기.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity. 프로젝트 `Source/` 경고 0(MetaXR 예외).
- `DynamicVRTemplate.*` 전체 시험 통과.
- README D2.

## 7. 로컬에서 확인할 것

- 없음(에디터·Quest 작업 없음). 회사 PC에서 부품을 잘못 넣으면 Output Log에 항목별 이유가 나오는지 볼 수 있다.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-17 | 처음 | 작성(S14 R1-1, S13 R1-1) |
