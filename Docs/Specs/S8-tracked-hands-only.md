# S8 휠 손 붙기 제거 — 손은 추적 손만

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S8. 시험 T-02(바뀜) |
| 결정 근거 | 계획서 D-05(2026-12-03 바뀜, 사용자): 손이 휠에 붙는 표현을 없앤다. 참가자는 실물 휠을 잡고, 가상 휠은 벅 휠 입력으로 돈다(이미 S1 `ApplySteering`). 손은 추적 손만 보인다 |
| 베이스 브랜치 | **UE 5.8 올림(`claude/ue58-upgrade`)이 `main`에 머지된 뒤의 `main`** |
| 작업 브랜치 | `codex/S8-tracked-hands-only` |
| 리뷰 파일 | `Docs/Reviews/S8-tracked-hands-only.md` |
| 에디터 작업 | BP 다시 저장(§7). 에셋 삭제 없음 |
| 상태 | 명세 — 구현 전(2026-12-03) |

## 0. 확인한 사실

- **가상 휠 회전은 이미 벅 입력이다.** 조향 입력 → `ADvtPlayerController::Steer`(`Drive/DvtPlayerController.cpp:109-111`) → `ADvtVehicle::ApplySteering` → `SteeringWheelPivot`를 `SteeringSpinAxis` 축으로 `입력 × SteeringLockToLockDegrees / 2` 돌린다(`Drive/DvtVehicle.cpp:194-203`, `Drive/DvtDriveLogic.h:11`, `Drive/DvtVehicle.h:96-98`). **이 부분은 바꾸지 않는다.**
- **S2 컴포넌트가 하는 일 둘:** ① 잡기 판정·붙은 손 보이기(없앨 것) ② **추적 손 자리 잡기** — Meta 손 컴포넌트는 손가락만 포즈하고 컴포넌트 위치는 그대로 두므로(S2 명세 §0), 매 tick `IHandTracker` 손목 keypoint의 world transform으로 옮긴다(`Grip/DvtSteeringGripComponent.cpp:114-134`, 회전 보정 `TrackedHandRotationOffset` `Grip/DvtSteeringGripComponent.h:41`). ②는 남겨야 한다 — 없으면 손이 Pawn 루트에 서 있다.
- 손 추적 API: `IHandTracker::IsHandTrackingStateValid`·`GetAllKeypointStates`(엔진 `Runtime/HeadMountedDisplay/Public/IHandTracker.h:41`·`:50`). 모듈러 피처로 찾는 법은 지금 코드 그대로(`DvtSteeringGripComponent.cpp:115-117`). 모듈 의존 `HeadMountedDisplay`·`OculusXRInput`은 이미 있다(`DynamicVRTemplate.Build.cs:12`).
- 추적 손: `ADvtVRPawn::LeftTrackedHand`·`RightTrackedHand`(`Drive/DvtVRPawn.h:19-21`). 생성자에서 `ConfidenceBehavior = None`, 처음엔 숨김(`Drive/DvtVRPawn.cpp:18-25`). Meta 손 컴포넌트는 손 추적이 꺼져 있거나 손 interaction profile이 아니면 스스로 `SetHiddenInGame(true)`한다(`Plugins/MetaXR/Source/OculusXRInput/Private/OculusXRHandComponent.cpp:106-152`) — `bHiddenInGame`은 Meta 몫, 우리는 `SetVisibility`만 쓴다(지금과 같음).
- 붙기에 걸린 곳(모두 없앤다):
  - `Grip/DvtGripLogic.h`, `Grip/DvtSteeringGripComponent.h/.cpp`(에디터 scene proxy 포함)
  - `Drive/DvtVehicle.h:10`·`:89-94`, `Drive/DvtVehicle.cpp:4`·`:39-47`·`:144-147`
  - `Cars/DvtCarBody.h:24-29`(`RimRadiusCm`·`LeftGripHandTransform`·`RightGripHandTransform`)
  - `Drive/DvtPlayerController.cpp:7`·`:45`·`:59`·`:62-69`, `.h:83`(`ConnectTrackedHands`)
  - `Operator/DvtOperatorModel.cpp:4`·`:80-83`·`:100-106`, `.h:38`
  - 시험: `Tests/DvtGripTests.cpp`, `Tests/DvtGripTestReceiver.h`, `Tests/DvtSelectionTests.cpp:8`·`:236-258`(S3 E13)·`:313-315`, `Tests/DvtOperatorTests.cpp:10`·`:36-37`·`:240-249`·`:289`

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **붙기 기능 전부 제거** | §0 목록의 판정·붙은 손 mesh·휠 반지름·손 자리·에디터 범위 표시·`OnGripChanged`·로그를 지운다. `Grip/` 폴더가 빈다. 차체의 `SteeringWheelMesh`·`SteeringWheelMeshTransform`과 휠 회전은 그대로 |
| D2 | **추적 손 자리 잡기는 `ADvtVRPawn`으로** | Pawn이 매 tick 손마다: 추적기 있음·유효 + 그 손 추적됨 → 손목 world transform으로 옮기고(회전에 `TrackedHandRotationOffset`을 곱함, 지금 식 그대로) 보임. 아니면 → 숨김(마지막 자리에 멈춘 손을 남기지 않는다). Pawn에 `TrackedHandRotationOffset`(기본 0) 프로퍼티. 판정은 엔진 없이 시험할 수 있게 `ApplyHandSample(Hand, bTrackerValid, bTracked, WristTransform)` 같은 함수로 뺀다 |
| D3 | **추적이 끊기면 숨긴다** | 옛 "끊김 = 잡은 상태 유지"는 없어진다. 실물 휠을 잡아 손이 가려지면 손이 사라질 수 있다 — 사용자 결정(2026-12-03), T-02에서 본다 |
| D4 | **진행자 창 손 줄** | 손마다 `Tracked` / `Not tracked` / `Hand tracking off`만. `On wheel`·`Off wheel` 없음. 값은 Pawn의 마지막 표본을 읽는 const 함수(`IsHandTracked(Hand)`·`IsHandTrackingAvailable()`)에서. Pawn이 없으면 `Hand tracking off`. 다른 줄·배치는 S6 그대로 |
| D5 | **에셋은 지우지 않는다** | `Content/VR_SteeringV2/VR_Steering/Hands/`는 참조가 없어져도 둔다(AGENTS.md 에셋 삭제 금지, 지울지는 사용자가 정한다) |

## 2. 지켜야 할 조건

- `ApplySteering`·`SteeringWheelPivot`·`SteeringWheelMesh`·차 교체 때 휠 mesh·transform 적용(`DvtVehicle.cpp:141-143`)은 바꾸지 않는다.
- 추적 손은 Pawn 루트(Stage 원점) 밑 그대로. 키트 attach(S4 D3)와 묶지 않는다.
- 헤드셋에 글 없음(D-06). 디버그 선 없음.
- `ConfidenceBehavior = None` 유지(Meta가 Pawn 전체를 숨기지 않게).

## 3. 구현자가 정할 것

- D2 함수 이름·위치(Pawn 안 private + 시험용 friend, 또는 순수 함수 헤더).
- Pawn tick을 Meta 손 컴포넌트 tick 뒤로 둘지(옛 S2 선행 조건 이유 확인 뒤).

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S8.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 추적기 없음 / 무효 | 두 손 숨김, `IsHandTrackingAvailable()` 거짓 |
| E2 | 왼손 추적, 오른손 끊김 | 왼손 보임 + 손목 자리(회전 보정 포함), 오른손 숨김 |
| E3 | 추적됐다가 끊김 | 끊긴 손 숨김(마지막 자리에 남지 않음) |
| E4 | 차 교체 | 휠 mesh·transform은 바뀌고(S3 E13에서 손·반지름 항목만 뺌), 추적 손 상태는 그대로 |
| E5 | 진행자 창 | E1 → `Hand tracking off`, E2 → `Tracked`·`Not tracked`. `On wheel`·`Off wheel` 문자열이 코드에 없음 |
| E6 | 지운 것 | `UDvtSteeringGripComponent`·`EDvtHandGrip`·`LeftGripHand`·`RimRadiusCm`이 Source에 없음(grep) |

## 5. 범위 밖

- 손 모양·포즈 바꾸기, 손 대신 다른 표시, 손과 가상 휠 충돌.
- `SteeringLockToLockDegrees` 값 조정(벅 휠 각도에 맞추는 것은 BP 값, 사용자).
- 에셋 삭제.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity, `warning`·`error` 0.
- `DynamicVRTemplate.*` 전체 시험 통과(S2 시험은 지워짐, S8 E1–E6 추가, S3·S6 고친 시험 통과).
- §0 목록이 모두 없어짐.
- `README.md:35`(차마다 `RimRadiusCm`·손 transform·`SteeringGrip` 설명)과 `:91`(진행자 창 "wheel grip state")을 새 동작에 맞춘다. `:35`에는 `SteeringLockToLockDegrees`를 벅 휠의 실제 끝–끝 각도로 맞춘다는 한 줄을 넣는다.

## 7. 로컬에서 확인할 것

- 에디터 단계(MCP): `BP_SampleVehicle`·`BP_SampleCar_A`·`BP_SampleCar_B`를 열어 지워진 컴포넌트·프로퍼티 경고가 없는지 보고 다시 저장. `L_DriveTest` 로드 경고 확인.
- Quest 3 (T-02): 손이 추적대로 보이는지, 실물 휠을 잡았을 때 손이 얼마나 사라지는지, 가상 휠이 실물과 같이 도는지(T-01).

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-03 | 처음 | 작성(사용자 결정: 휠 손 붙기 안 함, 휠은 벅 입력으로 돌고, 손은 그냥 추적 손) |
