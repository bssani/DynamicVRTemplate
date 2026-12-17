# S14 정적 보기 variant — 월드에 놓인 차의 부품 바꾸기

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S14. 시험 T-10(바뀜) |
| 결정 근거 | 계획서 D-17(사용자 2026-12-17: 정적 보기에서도 차를 바꾸고, 주행처럼 부품(variant)을 바꿀 수 있어야 한다). D-02(variant 규칙), D-15(정적 보기), D-16(나누기), S3 D3·D6(보이기·번호 유지), S11(이름) |
| 베이스 브랜치 | **S13이 머지된** `main` + 이 명세 커밋 |
| 작업 브랜치 | `codex/S14-static-variants` |
| 리뷰 파일 | `Docs/Reviews/S14-static-variants.md` |
| 에디터 작업 | `L_StaticView` 샘플 차에 variant 넣기(§7) |
| 상태 | 명세 — 구현 전(2026-12-17) |

**주행 레벨의 동작은 바꾸지 않는다.** 정적 보기에 주행과 같은 variant 명령·키·창·관전 칸을 연다. 위치·attach는 여전히 건드리지 않고 보이기만 바꾼다.

## 0. 확인한 사실

- **고르기 로직은 이미 variant를 안다:**
  - `DvtSelection::FSelection`(`Source/DynamicVRTemplate/Cars/DvtSelectionLogic.h`)이 차마다 variant 개수(`VariantCounts`)를 갖는다.
  - 번호 유지(`RequestedVariantIndex`, 새 차에 그 번호가 없으면 마지막 번호), variant 쿨다운, 판정 문구도 이미 있다.
  - 정적 차 세트도 이 구조체를 쓰지만 개수를 0으로 넣는다(`Cars/DvtStaticCarSet.h`, `GetCarCount` = `Selection.VariantCounts.Num()`).
- **차 고르기 인터페이스에는 차만 있다:** `IDvtCarSelection`(`Cars/DvtCarSelection.h`)은 차 명령·읽기 9개뿐이다. variant 함수는 `ADvtVehicle`에만 있다(`Drive/DvtVehicle.h:63-86`: `SelectVariant`·`NextVariant`·`PreviousVariant`·`GetVariantIndex`·`GetVariantCount`·`GetVariantName`·`CanSelectVariant`·`CanStepVariant`·`GetVariantNameAt`).
- **variant를 차량에서 직접 읽는 곳:**
  - controller: variant 명령이 `Vehicle`로만 간다(`Drive/DvtPlayerController.cpp:205-208`). `[`·`]` 입력은 정적 보기에서도 이미 매핑된다(S12 D5).
  - 진행자 창 모델: `Operator/DvtOperatorModel.cpp:27`·`:29`(판정), `:130-133`(머리줄).
  - 진행자 창 패널:
    - variant 목록을 `Vehicle`에서 만든다(`Operator/SDvtOperatorPanel.cpp:144-160`).
    - 정적 모드에서는 `DrivingOnly`로 variant 머리줄과 `Variant` 섹션을 숨긴다(`:175`, `:216`, `:219`).
  - 관전 화면: `Cast<ADvtVehicle>`일 때만 variant 칸을 연다(`Spectator/DvtSpectatorModel.cpp:40-47`).
- **주행 variant 보이기 규칙**(`Cars/DvtCarBody.cpp:30-47`):
  - 고르지 않은 variant의 component와 그 밑에 attach된 것은 숨긴다.
  - 나머지는 원래 visibility로 둔다. 원래 숨겨진 부품은 그 variant를 골라도 숨긴 채다(S3 D3).
- **정적 차 보이기:** 차 루트와 그 밑 Actor 전부를 모아 `SetActorHiddenInGame`으로 바꾸고, 원래 hidden 값을 기억해 EndPlay에서 되돌린다(`Cars/DvtStaticCarSet.cpp:93-105`).

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **variant 데이터** | `FDvtStaticCar`에 `Variants` 배열을 더한다. 항목 = `DisplayName`(`FText`) + `Parts`(레벨 Actor 배열 — Datasmith로 들어온 부품 Actor). 목록 순서가 번호다(정렬 안 함). 차마다 variant 수가 달라도 되고 0개여도 된다 |
| D2 | **보이기 규칙** | 고른 차에서, 고르지 않은 variant의 `Parts` Actor와 그 밑에 attach된 Actor(재귀)는 숨긴다. 나머지는 지금 규칙 그대로다(원래 숨김은 숨긴 채, S3 D3과 같음). 고르지 않은 차는 지금처럼 전부 숨긴다. 위치·attach·충돌은 건드리지 않는다 |
| D3 | **목록 정리(BeginPlay, 한 번, 차 정리 뒤)** | 차마다 `UE_LOG` Warning 한 줄씩 내고 부품을 뺀다. 빼는 경우: null 부품, 그 차 루트 밑에 있지 않은 부품(루트 자신 포함), 같은 차의 다른 variant(또는 같은 variant)에 이미 나온 부품(뒤에 나온 것을 뺌), 같은 차의 다른 부품 밑에 attach된 부품(중첩). **부품이 0개가 된 variant는 남긴다**("기본" 같은 빈 선택지가 될 수 있음) |
| D4 | **번호·쿨다운** | `FSelection` 그대로다. 차를 바꿔도 variant 번호를 유지하고, 새 차에 그 번호가 없으면 마지막 번호다. 상대 명령은 차·variant 따로 쿨다운이며 `SwitchCooldownSeconds`를 같이 쓴다(차량과 같음). 처음 variant = 0 |
| D5 | **인터페이스에 variant 추가** | `IDvtCarSelection`에 variant 명령·읽기를 더한다: `SelectVariant`·`NextVariant`·`PreviousVariant`·`GetVariantCount`·`GetVariantIndex`·`GetVariantName`·`GetVariantNameAt`·`CanSelectVariant`·`CanStepVariant`. `ADvtVehicle`은 지금 함수를 override로 표시한다(동작 그대로, `UFUNCTION` 지정 그대로). `ADvtStaticCarSet`이 새로 구현한다 |
| D6 | **controller** | variant 명령(`SelectVariant`·`NextVariant`·`PreviousVariant`)은 지금 차 원천(`GetCarSelection()`)으로 간다. 키 `[`/`]`는 정적 보기에서도 동작한다 |
| D7 | **진행자 창** | 정적 보기에서도 머리줄 variant 줄과 `Variant` 섹션이 보인다. 둘 다 인터페이스로 읽는다. 내용·빈 상태 문구(`No variants`)는 주행과 같다. **정적 보기에서 숨기는 것은 `Vehicle` 섹션뿐이다** |
| D8 | **관전 화면** | 원천이 무엇이든 variant 개수 > 0이면 variant 칸을 연다(인터페이스로 읽음). 이름이 비면 `Variant k`. 주행과 같다 |

## 2. 지켜야 할 조건

- 주행 레벨 동작, 진행자 창·관전 화면, 기존 시험은 그대로다.
- 정적 차 세트는 Actor 위치·attach·충돌을 바꾸지 않는다. EndPlay에서 모든 Actor hidden 값을 시작 전으로 되돌린다(부품 포함).
- 헤드셋 글 없음. 알림은 `UE_LOG`.
- 키트·Meta 플러그인 파일은 고치지 않는다. 회사 맵·CAD·Datasmith 에셋을 리포에 넣지 않는다.
- 코드·UI·로그 문구는 영어.

## 3. 구현자가 정할 것

- variant 구조체 이름. `Parts`의 에디터 표시(Actor picker).
- D2 보이기를 계산할 자료 구조. 예: Actor마다 "속한 차 번호 + 속한 variant 번호(없으면 -1)"를 BeginPlay에 한 번 만들어 둔다.
- 진행자 창 `DrivingOnly`를 고치는 방법.
- 샘플 variant 구성(§7 범위 안).

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S14.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 기본 보이기 | 차 2대. 0번 차 variant 2개, 각 variant 부품 Actor 1개 + 그 밑 자식 1개. 1번 차 variant 0개 → 시작 때 0번 차의 공통 부품과 variant 0 부품만 보이고 variant 1 부품·자식은 숨음. 1번 차 전부 숨음 |
| E2 | variant 바꾸기 | `SelectVariant(1)` → variant 1만 보이고 variant 0 숨음. 공통 부품 그대로 보임. `NextVariant` 쿨다운·끝에서 감기(S3 규칙). variant 0개 차에서 variant 명령 → 판정 `No variants`, 아무것도 안 바뀜 |
| E3 | 번호 유지 | variant 3개 차에서 2번 → variant 2개 차로 → 1번(마지막) → 다시 3개 차로 → 2번 |
| E4 | 원래 숨김 | 시작 전에 숨겨 둔 variant 부품은 그 variant를 골라도 숨김. EndPlay 뒤 모든 Actor hidden 값이 시작 전과 같음 |
| E5 | 목록 정리 | null 부품, 다른 차 밑 부품, 루트 자신, 중복(같은 variant·다른 variant), 중첩 부품 → 빠지고 Warning. 빈 variant는 남고 개수에 들어감 |
| E6 | 위치 그대로 | variant 바꾸기 전후 모든 Actor의 world transform·attach 부모가 같음 |
| E7 | controller·창·관전 | 정적: controller `NextVariant`·`SelectVariant`가 차 세트에 감. 진행자 창 모델이 variant 판정·머리줄을 차 세트에서 읽음. 패널이 정적 모드에서 `Variant` 섹션을 보이고 `Vehicle` 섹션은 숨김. 관전 패널 variant 칸이 정적에서 열리고 이름 없으면 `Variant k`. 주행: 기존 S3·S5·S6·S11·S12 시험 그대로 |

## 5. 범위 밖

- 정적 보기의 주행·정차·운전대 회전·Reset.
- variant 여러 묶음 동시에 고르기(예: hood와 바퀴를 따로). 주행처럼 차마다 목록 하나.
- 부품 자동 찾기(이름 규칙 등). 부품은 사람이 목록에 넣는다.
- 회사 맵 만들기.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity. 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(S14 E1–E7 추가). S12 시험 중 "정적은 variant 없음"을 기대하던 것은 이 명세 규칙으로 바꾸고 보고에 적는다.
- `README.md` "Static view":
  - `Cars` 항목의 `Variants`(이름 + 부품 Actor)를 넣는 법.
  - 부품은 그 차 루트 밑이어야 함, 중첩 금지, 빈 variant 허용.
  - 키 `[`/`]`, 진행자 창 `Variant`, 관전 화면 variant 이름.
  - "no variants" 같은 옛 문장은 지운다.

## 7. 로컬에서 확인할 것

- **에디터 단계(MCP):**
  - `L_StaticView` 샘플 차에 variant를 넣는다. 적어도 한 대는 variant 2개(서로 다른 부품 Actor, 리포에 있는 mesh), 한 대는 variant 0개.
  - 필요하면 샘플 차 밑에 부품 StaticMeshActor를 더한다.
  - 저장 뒤 `git status`에 `L_StaticView`만 보이는지.
- **PIE(`L_StaticView`, 헤드셋 없이):**
  - `[`/`]`와 진행자 창 `Variant` 목록으로 부품이 바뀌는지.
  - variant 없는 차에서 `No variants`인지.
  - 차를 바꿀 때 번호 유지.
  - `L_DynamicDrive`는 전과 같은지.
- **사용자 PC(회사 맵):** Datasmith 차마다 `Variants`에 부품 Actor를 넣고 바뀌는지.
- **Quest 3 (T-10):** 정적 레벨에서 variant 바꾸기, 관전 화면 variant 이름, 헤드셋에 글 없음.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-17 | 처음 | 작성(사용자 요청: 정적 보기에서도 차와 부품을 주행처럼 바꿈) |
