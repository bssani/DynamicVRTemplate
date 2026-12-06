# S9 진행자 창 태양 방향 — DirectionalLight 높이·방위 슬라이더

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S9. 시험 T-08 |
| 결정 근거 | 계획서 D-12(주 콘텐츠는 hood가 어떻게 보이느냐 — 빛 방향이 hood 반사·그림자를 바꾼다), D-08·§5(진행자 창), S6 D2(창은 초점을 가져가지 않는다). 사용자 2026-12-06: 진행자 창에서 Play 중 DirectionalLight 방향을 바꾼다. 형태는 **태양 높이·방위 슬라이더**, 방위는 **월드 기준** |
| 베이스 브랜치 | `main@2e738b5` 이후의 `main` (이 명세 커밋 포함) |
| 작업 브랜치 | `codex/S9-sun-direction` |
| 리뷰 파일 | `Docs/Reviews/S9-sun-direction.md` |
| 에디터 작업 | 샘플 맵 두 개의 DirectionalLight가 Movable인지 확인(§7) |
| 상태 | 명세 — 구현 전(2026-12-06) |

## 0. 확인한 사실

- **샘플 맵 조명:** `L_DriveTest`·`L_Calibrate` 둘 다 `DirectionalLight_0` + `SkyAtmosphere_0` + `SkyLight_0`이 있다(맵 파일 문자열로 확인, Mobility·`bAtmosphereSunLight`는 기본값이라 파일에 없음 → 에디터에서 확인, §7). `MapBuildData`가 없다(구운 조명 없음).
- **태양 고르기 API:** `UDirectionalLightComponent::bAtmosphereSunLight`·`AtmosphereSunLightIndex`(엔진 `Runtime/Engine/Classes/Components/DirectionalLightComponent.h:164`·`:170`). SkyAtmosphere는 이 표시가 있는 빛의 방향으로 하늘색을 그린다.
- **Mobility:** `USceneComponent::Mobility`(`Runtime/Engine/Classes/Components/SceneComponent.h:302`). Static 빛은 Play 중 움직일 수 없고, Stationary는 움직이면 구운 그림자가 틀린다.
- **슬라이더:** `SSlider`(`Runtime/Slate/Public/Widgets/Input/SSlider.h`): `MinValue`·`MaxValue` `:80`·`:82`, `IsFocusable` `:85`(기본 참 `:41`), `OnMouseCaptureBegin`·`OnMouseCaptureEnd` `:88`·`:91`, `OnValueChanged` `:100`.
- **진행자 창 초점 규칙(S6 D2, 머지됨):** 버튼은 `IsFocusable(false)`(`Operator/SDvtOperatorPanel.cpp:54`), 스크롤도(`:186`), 스크롤 뒤 `RestoreGameFocus()`(`:153`, 구현 `Operator/DvtOperatorSubsystem.cpp:59`). 벅 RawInput은 Slate 초점을 따라가므로 창이 초점을 쥐면 운전이 끊긴다(S6 §0).
- **명령 자리(S6 D3):** 창 버튼과 키는 controller의 public `UFUNCTION`을 같이 부른다(`Drive/DvtPlayerController.h:25-40`). 창 명령 목록 `DvtOperator::ECommand`(`Operator/DvtOperatorModel.h:11`). 패널 배치 `Operator/SDvtOperatorPanel.cpp:150-183`(`Vehicle` 섹션 `:172`).

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **값 둘: 높이·방위(도)** | 높이 `ElevationDeg` 0–90(0 = 지평선, 90 = 머리 위). 방위 `AzimuthDeg` 0–360, **해가 있는 쪽**의 월드 yaw(0 = 월드 +X, 90 = 월드 +Y). 빛 회전 = `FRotator(Pitch = −Elevation, Yaw = Azimuth + 180, Roll = 0)`(빛은 해에서 바닥 쪽으로 간다). 변환과 역변환은 엔진 없이 시험할 수 있는 순수 함수로(`ToRotation(E, A)`, `FromRotation(R)` — 높이는 0–90으로 자르고 방위는 [0, 360)으로 감음) |
| D2 | **어느 빛** | 레벨의 DirectionalLight 중 `bAtmosphereSunLight`이고 `AtmosphereSunLightIndex == 0`인 첫 번째, 없으면 첫 DirectionalLight. 고른 빛은 Play 시작 때 한 번 찾고 기억한다. 원래 회전(`FRotator` 그대로)을 저장한다 |
| D3 | **명령(controller public `UFUNCTION`)** | `SetSunAngles(float ElevationDeg, float AzimuthDeg)` — D1 범위로 맞춘 뒤 빛 회전을 바꾼다. `ResetSun()` — 저장한 원래 회전으로. 읽기 `GetSunAngles(float& E, float& A) const`와 `HasControllableSun() const`. 키보드 단축키는 없다(창 전용) |
| D4 | **움직일 수 있을 때만** | 빛이 없거나 Mobility가 Movable이 아니면 명령은 아무것도 하지 않고 `UE_LOG` 한 줄(처음 한 번), 창은 Sun 섹션을 흐리게 하고 상태 줄에 `No sun in this level` / `Sun light is not movable`. Mobility를 Play 중에 바꾸지 않는다 |
| D5 | **창 배치** | `Vehicle` 섹션 아래 새 `Sun` 섹션. 줄 둘: `Elevation`·`Azimuth` — 이름(왼쪽, `Hands` 줄과 같은 64 px 칸), `−` 버튼, 슬라이더(남은 폭), `+` 버튼, 값 `35°`(정수, 오른쪽). 아래 `Level default` 보조 버튼. `−`/`+`는 1°씩(방위는 360을 넘으면 감음, 높이는 0·90에서 멈추고 그 끝에서 그 버튼 흐림). 슬라이더 값은 1° 단위로 반올림해 명령에 넣는다. 색·모양은 S6 D9 팔레트·보조 버튼 모양 |
| D6 | **초점(S6 D2 그대로)** | 슬라이더 `IsFocusable(false)`. 끌기가 끝나면(`OnMouseCaptureEnd`) `RestoreGameFocus()`. `−`/`+`/`Level default`는 기존 버튼 함수(`SDvtOperatorPanel::Button`)를 써서 누른 뒤 초점이 돌아간다. 끄는 동안 값은 바로 빛에 들어간다(`OnValueChanged` → `SetSunAngles`) |
| D7 | **표시는 실제 빛에서** | 창 값은 매 tick 빛의 지금 회전을 `FromRotation`으로 읽어 보인다(에디터·BP가 바꿔도 맞게). 끄는 중에는 슬라이더 자신의 값을 보인다 |
| D8 | **저장 안 함** | 값은 그 Play에서만. 레벨이 다시 열리면 레벨 값으로 돌아간다. 헤드셋·관전 화면에는 아무것도 보이지 않는다(D-06) |

## 2. 지켜야 할 조건

- S6 D2: 창이 키보드 초점을 쥐지 않는다. 버튼·슬라이더를 만져도 운전 입력이 끊기지 않는다(기존 S6 시험 그대로 통과).
- 차·hood·정렬·Reset·손 동작은 바꾸지 않는다.
- SkyLight·SkyAtmosphere·안개 설정은 바꾸지 않는다(하늘은 SkyAtmosphere가 알아서 따라간다).
- 빛 Mobility를 런타임에 바꾸지 않는다.
- 코드·UI 문구는 영어.

## 3. 구현자가 정할 것

- 빛을 찾고 원래 회전을 기억하는 자리(controller 안, 또는 작은 world subsystem — controller 명령이 그것을 부름).
- 변환 함수 헤더 위치·이름.
- 슬라이더 모양(트랙·핸들 색은 S6 팔레트 안에서).

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S9.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 변환 | `(35, 120)` → `FRotator(−35, 300, 0)`, 되돌리면 `(35, 120)`. `(0, 0)`·`(90, x)`·`(10, 359.6)` 경계. Pitch가 +10(지평선 아래)인 빛은 높이 0으로 읽음 |
| E2 | 범위 밖 명령 | `SetSunAngles(120, −30)` → 높이 90, 방위 330 |
| E3 | 빛 고르기 | 태양 표시 빛 + 보통 빛 → 태양 표시 빛. 표시 없음 → 첫 빛. 빛 없음 → `HasControllableSun()` 거짓, 명령은 아무것도 안 함 |
| E4 | Mobility | Stationary 빛 → 회전 그대로, `HasControllableSun()` 거짓, 상태 줄 `Sun light is not movable` |
| E5 | 되돌리기 | 회전을 바꾼 뒤 `ResetSun()` → 원래 `FRotator`와 같음(높이 범위 밖이던 원래 값도 그대로) |
| E6 | 창 | 슬라이더·버튼이 초점을 받지 않음(S6 시험과 같은 방식), 높이 0에서 `−` 흐림, 90에서 `+` 흐림, 빛 없을 때 Sun 섹션 흐림 |

## 5. 범위 밖

- 시간대·날짜로 해 위치 계산, 해 색·세기·그림자 설정, SkyLight 실시간 캡처, 프리셋 버튼, 키보드 단축키, 값 저장, 관전 화면 표시.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity, 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(S9 E1–E6 추가, S6 시험 그대로 통과).
- `README.md` 진행자 창 절에 Sun 섹션 한 단락(높이·방위 뜻, 월드 기준, Movable 빛만, Play 동안만).

## 7. 로컬에서 확인할 것

- 에디터 단계(MCP): 두 샘플 맵의 `DirectionalLight_0`이 Movable이고 `bAtmosphereSunLight`가 켜져 있는지 읽는다. 아니면 Movable로 바꾸고 저장(이 명세가 허락하는 레벨 수정은 이것뿐). 회사 맵(`Content/Local/`)은 건드리지 않는다 — 그 맵 빛이 Movable이 아니면 창에 `Sun light is not movable`이 나온다(README에 적음).
- PIE: 슬라이더를 끌면 그림자·하늘이 바뀌는지, 끈 뒤 키보드 주행이 바로 되는지.
- Quest 3 (T-08): 벅 휠·페달로 운전하는 중에 슬라이더를 끌고 버튼을 눌러도 운전이 끊기지 않는지. 끄는 동안 창이 활성 창이 되어 RawInput이 멈추는지(S6 §0의 확인 안 된 점)도 본다.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-06 | 처음 | 작성(사용자 요청: 진행자 창에서 DirectionalLight 회전 조절. 형태·기준은 사용자가 고름) |
