# S10 정차 모드 — `bParked`와 진행자 창 Drive/Park

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S10. 시험 T-09 |
| 결정 근거 | 계획서 D-14(사용자 2026-12-09: 서 있는 차를 보는 용도로도 쓴다. 차량에 `bParked`, 진행자 창에 정차 전환 버튼), D-04(입력은 controller가 차량으로 넘김), §4(입력 → 같은 명령), S6 D2(창은 초점을 가져가지 않음) |
| 베이스 브랜치 | 이 명세 커밋이 들어간 `main` |
| 작업 브랜치 | `codex/S10-parked-mode` |
| 리뷰 파일 | `Docs/Reviews/S10-parked-mode.md` |
| 에디터 작업 | 없음(샘플 맵 차량은 기본값 `bParked = false` 그대로) |
| 상태 | 명세 — 구현 전(2026-12-09) |

## 0. 확인한 사실

- **Chaos에 정차가 있다:** `UChaosVehicleMovementComponent::SetParked(bool)` (`Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public/ChaosVehicleMovementComponent.h:923`), `IsParked() const` (`:988`). 켜면 **모든 바퀴**에 각 바퀴의 `HandbrakeTorque`를 건다. 바퀴의 `bAffectedByHandbrake`와 상관없다(`Private/ChaosWheeledVehicleMovementComponent.cpp:827-830`).
- **Reset이 정차를 풀지 않는다:** `ResetVehicle()` (`.h:992`) → `ResetVehicleState()`는 raw 입력만 지우고(`ClearRawInput`) `bParkEnabled`는 그대로다(`Private/ChaosVehicleMovementComponent.cpp:605`는 생성자 초기값).
- **우리 바퀴:** 앞·뒤 모두 `MaxHandBrakeTorque = 6000` (`Drive/DvtVehicleWheels.cpp:13`·`:28`). 그래서 정차 때 네 바퀴가 다 잡힌다.
- **속도:** `GetForwardSpeed()` cm/s (`.h:963`).
- **페달 경로:** controller `Throttle`·`Brake`가 이동 컴포넌트의 `SetThrottleInput`·`SetBrakeInput`을 바로 부른다(`Drive/DvtPlayerController.cpp:174-186`). `Triggered`로 묶여 있어서 페달을 밟고 있는 동안 매 tick 들어온다(`:137`·`:142`).
- **조향:** `ADvtVehicle::ApplySteering` (`Drive/DvtVehicle.cpp:180-189`). 이동 컴포넌트 조향 입력과 운전대 mesh 회전을 같이 한다.
- **Reset:** `ADvtVehicle::TeleportForReset` (`Drive/DvtVehicle.cpp:191-198`).
- **진행자 창:** 명령 목록 `DvtOperator::ECommand` (`Operator/DvtOperatorModel.h:11`), 판정 `Evaluate` (`Operator/DvtOperatorModel.cpp:28`), `Vehicle` 섹션 (`Operator/SDvtOperatorPanel.cpp:222`, 지금은 `Reset vehicle` 버튼 하나). 판정 결과 `FDvtCommandDecision` (`UI/DvtCommandDecision.h`).

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **정차 = Chaos `SetParked(true)`** | 정차 동안 throttle 입력 0, brake 입력 0을 이동 컴포넌트에 넣고 `SetParked(true)`. 정차를 풀면 `SetParked(false)`. 자체 핸드브레이크 로직을 만들지 않는다 |
| D2 | **차량 속성** | `ADvtVehicle::bParked` (`EditAnywhere`, `BlueprintReadOnly`, `Category="Drive"`, 기본 거짓) — Play 시작 때의 상태. `BeginPlay`에서 그 값으로 D1을 적용한다(속도 조건 없음). Play 중 값은 `SetParked(bool)`로만 바꾼다. 읽기 `IsParked() const` |
| D3 | **정차 중 입력** | 가속·브레이크 페달 입력은 무시한다(이동 컴포넌트에 넣지 않음). **조향은 그대로** — 운전대 mesh와 앞바퀴가 벅 휠을 따라 돈다. 페달 무시는 차량 쪽 함수 하나에서(예: `ApplyPedals`/`ApplyThrottle`·`ApplyBrake`), controller는 그 함수를 부른다 |
| D4 | **정차를 풀 때** | `SetParked(false)`, throttle·brake 0. 페달을 밟고 있었다면 다음 `Triggered`에서 바로 이어진다(따로 기억하지 않음) |
| D5 | **움직이는 중에는 정차 안 됨** | `SetParked(true)`는 `|GetForwardSpeed()| ≤ ParkMaxSpeedKmh`일 때만(`ParkMaxSpeedKmh` `EditAnywhere`, 기본 5 km/h, `meta=(Units="km/h")`). 넘으면 아무것도 하지 않고 판정 이유 `Stop the car first`. 정차를 푸는 것은 언제나 된다. 판정 함수 `CanPark() const`/`CanDrive() const` → `FDvtCommandDecision` (창 버튼 흐림·툴팁과 명령이 같은 판정을 씀, S6 규칙) |
| D6 | **명령(controller public `UFUNCTION`)** | `Park()`·`Drive()` — 절대 명령(이미 그 상태면 아무것도 안 함). 토글 명령은 두지 않는다(두 번 누름에 안전). 키보드 단축키는 없다 |
| D7 | **Reset·교체와 함께** | Reset(`TeleportForReset`) 뒤에도 정차 상태는 그대로다(D1을 다시 적용해도 됨). 차·hood 교체는 정차에 영향 없음 |
| D8 | **진행자 창** | `Vehicle` 섹션 맨 위에 `Drive`·`Park` 두 버튼(기존 `Pair` 배치). 지금 상태의 버튼은 **Current** 모양으로 흐림(차 목록과 같음). 그 아래 기존 `Reset vehicle`. 상태 머리줄(차·hood 이름 아래)은 바꾸지 않고, `Vehicle` 섹션 안 버튼 위에 한 줄 `Parked` / `Driving`. 헤드셋·관전 화면에는 아무것도 없다 |

## 2. 지켜야 할 조건

- 정차가 아닐 때 주행은 지금과 똑같다(기존 S1 입력 시험 그대로 통과).
- 조향·운전대 회전·정렬·attach·손·태양·관전 화면은 바꾸지 않는다.
- 물리를 끄거나(`SetSimulatePhysics(false)`) 차를 sleep시키지 않는다. Chaos 정차만 쓴다.
- S6 D2: 새 버튼도 `Button` 함수로 만들어 초점을 가져가지 않는다.
- 코드·UI 문구는 영어.

## 3. 구현자가 정할 것

- 페달 무시 함수의 이름과 모양(D3).
- `Parked`/`Driving` 줄의 글꼴 크기·색(S6 팔레트 안).

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S10.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 정차 중 페달 | `Park()` 뒤 throttle 0.7·brake 0.3 입력 → 이동 컴포넌트 throttle 0, brake 0, `IsParked()` 참(Chaos도 참) |
| E2 | 정차 중 조향 | `ApplySteering(0.4)` → 이동 컴포넌트 조향 0.4, 운전대 pivot 회전이 정차 아닐 때와 같음 |
| E3 | 풀기 | `Drive()` → Chaos `IsParked()` 거짓, 다음 throttle 0.7 입력 → 0.7 |
| E4 | 속도 | 속도 > 5 km/h에서 `CanPark()` 거짓·이유 `Stop the car first`, `Park()` 해도 그대로. `Drive()`는 늘 됨. 속도 판정은 엔진 없이 시험할 수 있는 순수 함수로 |
| E5 | 시작값 | `bParked = true`로 둔 차량 → `BeginPlay` 뒤 정차 |
| E6 | Reset | 정차 중 `TeleportForReset` → 여전히 정차(Chaos `IsParked()` 참) |
| E7 | 같은 명령 반복 | 정차 중 `Park()`·주행 중 `Drive()` → 상태·입력 그대로 |
| E8 | 창 | `Drive`/`Park` 버튼이 controller 명령을 부름, 지금 상태 버튼이 Current, 속도 조건일 때 `Park` 흐림·툴팁 이유, 초점을 받지 않음(S6 시험과 같은 방식) |

## 5. 범위 밖

- 키보드 단축키, 관전 화면 표시, 정차 때 엔진 소리·계기 변화, 기어(P) 표시, 정차 상태 저장, 경사에서 미끄러짐 보정.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity, 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(S10 E1–E8 추가, 기존 시험 그대로 통과).
- `README.md`: 진행자 창 표에 `Drive` / `Park` 줄, 차량 설정에 `bParked`·`ParkMaxSpeedKmh` 한 단락(정차 중 페달 무시·조향은 됨·5 km/h 넘으면 안 됨).

## 7. 로컬에서 확인할 것

- PIE: 키보드로 달리다 `Park`가 흐린지, 멈춘 뒤 `Park` → 가속 키가 안 먹고 조향 키로 운전대·앞바퀴가 도는지, `Drive` → 다시 달리는지. 샘플 차량에 `bParked`를 켜고 Play하면 처음부터 서 있는지.
- Quest 3 (T-09): 정차 중 벅 페달을 밟아도 차가 안 움직이고, 벅 휠로 가상 운전대가 도는지. `Drive`로 바꾼 뒤 바로 주행되는지. 버튼을 눌러도 운전 입력이 끊기지 않는지(T-06과 같음).

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-09 | 처음 | 작성(사용자 요청: 정차해서 보기. `bParked` + 진행자 창 버튼) |
