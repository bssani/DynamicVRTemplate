# S11 hood → variant 이름 바꾸기

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S11. 시험 T-03·T-05·T-06(그대로 통과해야 함) |
| 결정 근거 | 사용자 2026-12-09: 차마다 바꾸는 것은 hood만이 아니라 다른 부품도 될 수 있다. 이름을 일반적으로. 계획서 D-02(바뀜), §4. 주 콘텐츠가 hood 보기라는 D-12는 그대로 |
| 베이스 브랜치 | S10이 머지된 `main` |
| 작업 브랜치 | `codex/S11-variant-naming` |
| 리뷰 파일 | `Docs/Reviews/S11-variant-naming.md` |
| 에디터 작업 | 입력 액션 두 개 이름 바꾸기, 샘플 에셋 다시 저장(§7) |
| 상태 | 명세 — 구현 전(2026-12-09) |

**동작은 하나도 바꾸지 않는다.** 이름만 바꾼다. 새 이름은 **variant**(변형)다. 차의 한 부품 묶음을 바꿔 끼우는 선택지 하나를 뜻한다.

## 0. 확인한 사실

- `Hood`가 들어간 코드: `Cars/` `Drive/` `Operator/` `Spectator/` `Tests/` 23개 파일(`grep -rn Hood Source/`).
- **에셋이 C++ 이름을 저장하고 있다:**
  - `BP_SampleCar_A`·`BP_SampleCar_B`, `L_DriveTest`: `DvtHoodVariantComponent` 클래스.
  - `BP_DvtPlayerController`: `PreviousHoodAction`·`NextHoodAction` 속성 값.
  - `Content/Input/IA_PreviousHood`·`IA_NextHood`: 에셋 이름. `IMC_Drive`가 참조한다.
  - git 밖의 `Content/CAD/`·`Content/Local/` 차 BP들도 `DvtHoodVariantComponent`를 쓴다. 이 리포에서는 보이지 않으므로 **redirect를 영구로 둔다.**
- 샘플 BP에서 `SelectHood` 같은 함수를 부르는 그래프는 없다(바이너리 문자열로 확인). 그래도 git 밖 BP를 위해 함수 redirect를 둔다.
- `HoodFontSize`는 `Config` 속성인데, 리포 `Config/`에는 그 키가 없다(README 예시에만 있음).
- redirect 자리: `Config/DefaultEngine.ini` `[CoreRedirects]`(지금은 `ActiveGameNameRedirects`만 있음, `:93-94`).

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **이름 바꾸기 표** | 아래 표대로. 표에 없는 `Hood`가 들어간 이름(지역 변수, 시험 이름, 로그 문구 포함)도 같은 규칙(`Hood`→`Variant`, `hood`→`variant`)으로 바꾼다 |
| D2 | **redirect(영구)** | `Config/DefaultEngine.ini`의 `[CoreRedirects]`: `ClassRedirects` 하나(컴포넌트), `PropertyRedirects` 둘(controller 입력 액션), `FunctionRedirects`(D1 표의 `UFUNCTION` 전부, 차량·controller). 지우지 않는다(git 밖 에셋) |
| D3 | **입력 액션 에셋** | `IA_PreviousHood`→`IA_PreviousVariant`, `IA_NextHood`→`IA_NextVariant`. 에디터에서 이름을 바꾸고 redirector를 정리한다(redirector 파일을 남기지 않음). 키(`[`/`]`)는 그대로 |
| D4 | **샘플 에셋 다시 저장** | redirect를 거친 뒤 `BP_SampleCar_A`·`BP_SampleCar_B`·`BP_DvtPlayerController`·`L_DriveTest`·`IMC_Drive`를 다시 저장해서 새 이름을 직접 담게 한다. 다른 에셋 내용·배치·값은 바꾸지 않는다. 샘플 차 컴포넌트 **인스턴스 이름**과 `DisplayName` 값(예: hood 모양 이름)은 내용이므로 그대로 둔다 |
| D5 | **화면 문구** | 진행자 창 섹션 `Hood`→`Variant`, `Previous hood`/`Next hood`→`Previous variant`/`Next variant`, `No hoods`→`No variants`, `Only one hood`→`Only one variant`, `Invalid hood index`→`Invalid variant index`, 이름 없을 때 `Hood k`→`Variant k`(진행자 창·관전 화면). 관전 `NSLOCTEXT` 키 `HoodFallback`→`VariantFallback` |
| D6 | **문서** | `README.md`의 hood 교체 설명을 variant로(제목 `Cars and hoods`→`Cars and variants`, 컴포넌트·명령·config 키 이름, "hood 하나 = variant의 한 예" 한 줄). `Docs/Specs`·`Docs/Reviews`의 지난 문서는 고치지 않는다(기록). 계획서·AGENTS.md는 Claude가 이 명세와 같이 고쳤다 |

### 이름 표

| 지금 | 새 이름 |
|---|---|
| `UDvtHoodVariantComponent` (`Cars/DvtHoodVariantComponent.h`) | `UDvtVariantComponent` (`Cars/DvtVariantComponent.h`) |
| `ADvtCarBody::ApplyHood`·`GetHoodCount`·`GetHoodName`·`Hoods` | `ApplyVariant`·`GetVariantCount`·`GetVariantName`·`Variants` |
| `ADvtVehicle::SelectHood`·`NextHood`·`PreviousHood`·`GetHoodIndex`·`GetHoodCount`·`GetHoodName`·`GetHoodNameAt`·`CanSelectHood`·`CanStepHood`·`StepHood` | `…Variant…` |
| `FDvtSelectionChanged` 매개변수 `HoodIndex` | `VariantIndex` |
| `DvtSelection::HoodLess`·`HoodCounts`·`HoodIndex`·`RequestedHoodIndex`·`LastHoodTime`·`HoodCount`·`ApplyRequestedHood`·`CanSelectHood`·`CanStepHood`·`SelectHood`·`StepHood` | `…Variant…` |
| `ADvtPlayerController::PreviousHood`·`NextHood`·`SelectHood`·`PreviousHoodAction`·`NextHoodAction` | `PreviousVariant`·`NextVariant`·`SelectVariant`·`PreviousVariantAction`·`NextVariantAction` |
| `DvtOperator::ECommand::PreviousHood`·`NextHood`·`SelectHood`, `FStatus::Hood`, `SDvtOperatorPanel` `HoodList`·`LastHoodCount` | `…Variant…` |
| `DvtSpectator` 패널 `Hood`·`bShowHood`, `UDvtSpectatorSubsystem::HoodFontSize` | `Variant`·`bShowVariant`·`VariantFontSize` |

## 2. 지켜야 할 조건

- 동작·순서·쿨다운·판정·UI 배치·색·키는 그대로. 기존 시험은 이름만 바뀌고 같은 내용으로 통과해야 한다(시험 개수 그대로, 기대값 그대로).
- 다른 에셋을 지우거나 옮기지 않는다. redirector를 지우는 것 말고는 에셋을 삭제하지 않는다.
- S10 정차 기능은 건드리지 않는다.
- 코드·UI 문구는 영어.

## 3. 구현자가 정할 것

- redirect 줄의 순서·묶음.
- 이름 바꾸기를 한 커밋으로 할지 코드/에셋 두 커밋으로 나눌지.

## 4. 경계 상황과 시험(자동화)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 기존 시험 | `DynamicVRTemplate.*` 전부 통과, 개수는 S10 머지 뒤와 같음 |
| E2 | 이름이 남지 않음 | `grep -rni hood Source/ Config/`가 0줄. 예외: `Config/DefaultEngine.ini` redirect의 옛 이름. (주석에서 D-12처럼 "hood 보기"를 말하는 곳이 있으면 그 줄만 남기고 리뷰 보고에 적는다) |
| E3 | 옛 클래스 이름 | `/Script/DynamicVRTemplate.DvtHoodVariantComponent`를 `FCoreRedirects`로 찾으면 `UDvtVariantComponent`가 나온다(시험 하나 추가, `DynamicVRTemplate.S11.Redirects`). 입력 액션 속성 redirect 두 개도 같은 시험에서 |
| E4 | 샘플 에셋 | 다시 저장한 샘플 차 BP를 불러 variant 개수가 전과 같음(A 3개, B 2개 — 기존 S3 시험이 확인하면 그것으로) |

## 5. 범위 밖

- 동작 변경, variant 종류 구분(hood/범퍼 등 그룹 여러 개), 새 키, UI 모양 변경, 지난 명세·리뷰 고치기.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity, 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(E3 하나 추가).
- E2 grep 결과를 보고에 붙인다.
- `README.md` D6.

## 7. 로컬에서 확인할 것

- 에디터 단계(MCP, 에디터는 새 빌드로 연다): D3 입력 액션 이름 바꾸기 + redirector 정리, D4 다시 저장. 저장 뒤 `git status`에 그 에셋들과 이름 바뀐 두 `IA_` 파일만 보이는지.
- PIE: `[`/`]`로 variant가 바뀌는지, 진행자 창 `Variant` 섹션 목록·이전/다음, 관전 화면 이름 칸.
- 사용자 PC(git 밖 CAD 차 BP): 에디터에서 열었을 때 variant 컴포넌트가 그대로 있는지(redirect 확인). 한 번 다시 저장하면 새 이름으로 담긴다.
- Quest 3: T-03·T-05·T-06이 전과 같이 되는지.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-09 | 처음 | 작성(사용자 요청: hood 교체를 일반 이름으로) |
