# S12 정적 보기 레벨 — 월드에 놓인 차 보이기 바꾸기

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S12. 시험 T-10 |
| 결정 근거 | 계획서 D-15(사용자 2026-12-10: Datasmith로 월드에 이미 맞는 자리에 놓인 차 여러 대를 BP로 만들지 않고 보이기만 바꿔 본다. 주행·상호작용·variant 없음. 손은 보이고 mesh를 바꿀 수 있게. 진행자 창·관전 화면은 차 이름만, 해 방향 조절은 있음. 레벨 하나 추가). D-01(정렬), D-05(추적 손), D-06(헤드셋 글 없음), D-07·D-08, S9(해) |
| 베이스 브랜치 | 이 명세 커밋이 들어간 `main` |
| 작업 브랜치 | `codex/S12-static-view` |
| 리뷰 파일 | `Docs/Reviews/S12-static-view.md` |
| 에디터 작업 | `L_StaticView` 레벨, 샘플 차 세트, `BP_DvtVRPawn`(§7) |
| 상태 | 명세 — 구현 전(2026-12-10) |

**주행 방식(`L_DriveTest`, `ADvtVehicle`)의 동작은 하나도 바꾸지 않는다.** 정적 보기는 같은 GameMode·controller·Pawn을 쓰고, 레벨에 차량 대신 "차 세트" Actor가 있을 때 그 모드가 된다.

## 0. 확인한 사실

- **controller가 차량에 묶여 있다:** `ADvtPlayerController::BeginPlay`가 `ADvtVehicle`이 정확히 하나가 아니면 에러 로그를 남기고 바로 돌아간다(`Drive/DvtPlayerController.cpp:34-55`). 그래서 Pawn attach와 입력 매핑도 안 된다. 해 찾기(`FindSun`)는 그보다 먼저 돈다(`:37`).
- **진행자 창도 차량에 묶여 있다:** `DvtOperator::FindController`가 drive vehicle이 없으면 null을 돌려준다(`Operator/DvtOperatorModel.cpp:15`). 그러면 창이 열리지 않는다(`Operator/DvtOperatorSubsystem.cpp:39`). 정렬 상태는 `Vehicle->Alignment`에서 읽는다(`DvtOperatorModel.cpp:42`·`:88`·`:123`).
- **관전 화면도 차량에 묶여 있다:** `DvtSpectator::FindVehicle`이 `ADvtVehicle`이 정확히 하나이고 차가 골라져 있어야 패널을 띄운다(`Spectator/DvtSpectatorModel.cpp:25-34`). variant가 0개면 variant 칸은 이미 숨는다(`:45`).
- **정렬 키트:** `UVRCalAlignmentComponent`는 BeginPlay 때 Player 0 Pawn을 잡아 두고(`Plugins/VRCalibrationKit/Source/VRCalibrationCore/Private/VRCalAlignmentComponent.cpp:24`), 저장값이 있으면 Pawn을 **component의 owner Actor에 attach**한다(`:129`). 정렬점은 owner의 `UVRCalAlignPointComponent`들이고, 위치는 owner 로컬로 읽는다(`:140`·`:163`). 그래서 **저장된 정렬값은 owner 로컬 좌표계 기준**이다. 정적 세트의 정렬점·원점이 차량과 같은 로컬 값이어야 `L_Calibrate`에서 저장한 값을 그대로 쓸 수 있다. 차량은 정렬 component와 점 4개를 생성자에서 만든다(`Drive/DvtVehicle.cpp:20-26`). 키트 attach가 없을 때 Pawn이 붙는 자리는 `DriverOrigin`(`:31`, controller `AttachVRPawn` `DvtPlayerController.cpp:115-122`).
- **손 mesh:** `UOculusXRHandComponent`(`Plugins/MetaXR/Source/OculusXRInput/Public/OculusXRHandComponent.h:28`, `UPoseableMeshComponent`)는 BeginPlay 때 skeletal mesh가 이미 정해져 있으면 그것을 custom mesh로 쓰고, 없으면 Meta 런타임 손 mesh를 만든다(`Private/OculusXRHandComponent.cpp:34-48`). custom mesh 뼈 연결은 `BoneNameMappings`(`.h:70`, `EditAnywhere`), 재질은 `MaterialOverride`(`.h:66`, `EditDefaultsOnly`)다. 우리 Pawn은 손 component를 C++에서 만든다(`Drive/DvtVRPawn.cpp:16-30`, `VisibleAnywhere`). 그래서 **Pawn의 BP 자식**에서 손 component를 골라 위 값을 넣으면 mesh를 바꿀 수 있다. C++는 필요 없다. 손목 자리 회전 보정은 이미 `TrackedHandRotationOffset`(`DvtVRPawn.h:26`)이 있다.
- **GameMode:** `ADvtGameMode`가 Pawn = `ADvtVRPawn`, controller = `ADvtPlayerController`이고, Stage 원점과 WorldToMeters 100을 정한다(`Drive/DvtGameMode.cpp`). 샘플 BP `Content/Samples/Blueprints/BP_DvtGameMode`.
- **차 고르기 로직:** `DvtSelection::FSelection`(`Cars/DvtSelectionLogic.h`)이 차 번호·쿨다운·판정을 갖는다. variant 개수 0으로 쓸 수 있다.

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **차 세트 Actor `ADvtStaticCarSet`** | 레벨에 하나 놓는다. 목록 `Cars`(`EditInstanceOnly`): 항목 = `Root`(레벨의 아무 Actor — Datasmith로 들어온 차의 루트) + `DisplayName`(`FText`). `InitialCar`(기본 0), `SwitchCooldownSeconds`(기본 0.5 s). BP·`ADvtCarBody`를 만들 필요가 없다 |
| D2 | **보이기만 바꾼다** | 고른 차는 `Root`와 그 밑에 attach된 모든 Actor(재귀)를 보이고, 나머지 차는 같은 방식으로 숨긴다(`SetActorHiddenInGame`). 위치·충돌·물리·컴포넌트별 visibility는 건드리지 않는다. BeginPlay에서 각 Actor의 원래 hidden 값을 기억하고 EndPlay에서 되돌린다. 원래 숨겨져 있던 Actor는 그 차를 골라도 숨긴 채로 둔다(S3 D3과 같은 규칙) |
| D3 | **목록 정리(BeginPlay, 한 번)** | `Root`가 null인 항목, 같은 Actor가 두 번 나온 항목, 다른 항목의 `Root` 밑에 attach된 `Root`(중첩)는 빼고 `UE_LOG` Warning 한 줄씩. 남은 차가 0이면 아무것도 숨기지 않는다. 그 뒤 목록은 바뀌지 않는다 |
| D4 | **정렬·Pawn 자리** | `ADvtStaticCarSet`이 차량과 같은 이름·구조로 `UVRCalAlignmentComponent` `Alignment` 하나, `UVRCalAlignPointComponent` 4개(`AlignPoint1`–`4`, `Order` 1–4), `DriverOrigin`을 갖는다. 정적 세트 Actor의 원점이 차량 원점과 같은 자리(SgRP 기준)에 오고, 점·`DriverOrigin` 로컬 값이 `BP_SampleVehicle`과 같으면 `L_Calibrate`에서 저장한 정렬값이 그대로 맞는다. 정렬 레벨은 따로 만들지 않는다. Pawn attach 규칙은 주행과 같다(키트 우선, 없으면 `DriverOrigin`) |
| D5 | **모드 고르기(controller BeginPlay)** | `ADvtVehicle` 하나 + `ADvtStaticCarSet` 없음 → 주행(지금과 같음). `ADvtVehicle` 없음 + `ADvtStaticCarSet` 하나 → 정적 보기. 그 밖(둘 다, 어느 쪽이든 둘 이상, 아무것도 없음) → 지금처럼 Error 로그를 남기고 아무 모드도 켜지 않는다(해 조절만 됨). 정적 보기에서는 입력 매핑을 같은 `DriveMappingContext`로 넣는다. 페달·휠·Reset·variant·정차 명령은 차량이 없어서 아무것도 하지 않는다. 차 키 `PageUp`/`PageDown`은 차 세트로 간다 |
| D6 | **차 고르기 명령은 하나로** | 차 명령(`SelectCar`·`NextCar`·`PreviousCar`)과 읽기(`GetCarCount`·`GetCarIndex`·`GetCarName`·`GetCarNameAt`·`CanSelectCar`·`CanStepCar`)를 C++ 인터페이스 하나로 묶는다. `ADvtVehicle`과 `ADvtStaticCarSet`이 둘 다 구현한다. controller·진행자 창·관전 화면은 차 부분을 이 인터페이스로만 읽는다. 쿨다운·판정 문구는 `DvtSelection::FSelection` 그대로(variant 개수 0) |
| D7 | **진행자 창(정적 보기)** | 같은 창이 열린다. 보이는 섹션: 머리줄(차 이름 `(k/N)`만, variant 줄 없음), `Car`(이전·다음·목록), `Alignment`(차 세트의 `Alignment`, `Reapply alignment`), `Hands`, `Sun`. **`Variant`·`Vehicle` 섹션은 보이지 않는다**(collapse). 주행 레벨의 창은 지금과 같다 |
| D8 | **관전 화면(정적 보기)** | 같은 패널, 차 이름만. 차가 하나 이상 있고 골라져 있을 때 시작하는 규칙은 지금과 같다(차 원천은 D6 인터페이스, 레벨에 원천이 정확히 하나) |
| D9 | **해** | S9 그대로. `L_StaticView`의 DirectionalLight는 Movable + `bAtmosphereSunLight` |
| D10 | **손 mesh 바꾸기** | `Content/Samples/Blueprints/BP_DvtVRPawn`(`ADvtVRPawn` 자식, 값은 C++ 기본 그대로 = Meta 런타임 손)을 만들고, `BP_DvtGameMode`의 Default Pawn을 그것으로 바꾼다. 주행·정적 레벨 모두 이 BP를 쓴다. 손 mesh를 바꾸려면 이 BP의 `LeftTrackedHand`/`RightTrackedHand`에서 Skeletal Mesh·`BoneNameMappings`·`MaterialOverride`를 정한다(README에 순서). Play 중 바꾸기는 하지 않는다. C++ 손 코드는 바꾸지 않는다 |
| D11 | **샘플 레벨 `L_StaticView`** | `Content/Samples/Maps/L_StaticView`: 바닥, `L_DriveTest`와 같은 하늘·빛(DirectionalLight Movable), `ADvtStaticCarSet` 하나(원점·정렬점·`DriverOrigin`은 `BP_SampleVehicle` 값과 같게), 샘플 차 둘. 샘플 차는 Datasmith 모양을 흉내 낸다: 빈 Actor 루트 하나 + 그 밑에 attach한 StaticMeshActor 몇 개(리포에 이미 있는 Vehicle 템플릿 mesh, 둘이 구별되게 — 예: 한 대는 차체만, 한 대는 차체+바퀴). 두 차는 같은 자리에 겹쳐 둔다. World Settings GameMode = `BP_DvtGameMode` |

## 2. 지켜야 할 조건

- 주행 레벨 동작·진행자 창·관전 화면은 지금과 같다(기존 시험 그대로 통과).
- 헤드셋에는 글이 없다(D-06). 정적 보기에도 예외 없음.
- Datasmith 에셋·회사 맵·CAD를 리포에 넣지 않는다. 샘플은 리포에 있는 에셋만 쓴다.
- 차 세트는 Actor 위치·attach를 바꾸지 않는다.
- 키트·Meta 플러그인 파일은 고치지 않는다.
- 코드·UI 문구는 영어.

## 3. 구현자가 정할 것

- D6 인터페이스 이름·위치(`UINTERFACE` C++ 전용 또는 순수 C++ 추상 클래스).
- `ADvtStaticCarSet` 파일 위치(`Cars/` 또는 새 폴더).
- D7 섹션 숨김 방법.
- 샘플 차 두 대의 mesh 구성(D11 범위 안).

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S12.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 고르기 | 차 3대(루트 + 자식 Actor 각 2개) → 시작 때 0번 루트·자식만 보임. `SelectCar(2)` → 2번만 보임. `NextCar`는 쿨다운, 끝에서 감음(기존 S3 규칙) |
| E2 | 원래 숨김 | 시작 전에 숨겨 둔 자식 Actor는 그 차를 골라도 숨김. EndPlay 뒤 모든 Actor hidden 값이 시작 전과 같음 |
| E3 | 목록 정리 | null 항목, 중복, 중첩 루트 → 빠지고 Warning. 남은 개수가 맞음. 남은 차 0 → 아무것도 숨기지 않음, `GetCarCount()` 0 |
| E4 | 위치 그대로 | 고르기 전후 모든 루트·자식 Actor의 world transform·attach 부모가 같음 |
| E5 | 모드 고르기 | 차량만 → 주행(기존 시험). 차 세트만 → 정적: controller의 차 원천 = 차 세트, Pawn attach 부모 = 차 세트 `DriverOrigin`(저장값 없을 때), drive vehicle 없음. 둘 다/둘 이상/없음 → 모드 없음, Error 로그 |
| E6 | 진행자 창 | 정적: 창이 열림(창 모델이 controller를 찾음), `Variant`·`Vehicle` 섹션 안 보임, 머리줄 차 이름만, Car 목록·이전·다음 버튼이 차 세트 명령을 부름, 정렬 상태가 차 세트 `Alignment`에서 옴. 주행: 기존 S6·S10 시험 그대로 |
| E7 | 관전 화면 | 정적: 패널 차 이름만(variant 칸 없음), 이름 없으면 `Car k`. 원천이 둘이면 시작 안 함 |
| E8 | 해 | 정적 레벨에서 `SetSunAngles`가 동작(S9 시험 방식) |

## 5. 범위 밖

- 정적 보기의 variant·주행·정차·운전대 회전·Reset, Play 중 손 mesh 바꾸기, 정적 레벨에서 정렬하기(정렬 도구는 `L_Calibrate`에만), Datasmith 자동 인식(루트는 사람이 목록에 넣음), 회사 맵 만들기.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity, 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(S12 E1–E8 추가, 기존 시험 그대로).
- `README.md`: "Static view" 절(차 세트 놓기 — 원점을 차량 원점 자리에, 정렬점 값은 `BP_SampleVehicle`과 같게, `Cars`에 Datasmith 루트 넣기, 중첩 금지, 조작은 `PageUp`/`PageDown`·진행자 창), "Hand mesh" 절(D10 순서).

## 7. 로컬에서 확인할 것

- 에디터 단계(MCP): `BP_DvtVRPawn`, `BP_DvtGameMode` Default Pawn 바꾸기, `L_StaticView`(D11). 저장 뒤 `git status`에 새 맵·새 BP·`BP_DvtGameMode`만 보이는지.
- PIE(`L_StaticView`, 헤드셋 없이): 처음에 한 대만 보이는지, `PageUp`/`PageDown`과 진행자 창으로 바뀌는지, 창에 `Variant`·`Vehicle`이 없는지, 해 슬라이더. `L_DriveTest`는 전과 같은지.
- 사용자 PC(회사 맵): Datasmith 차 5대 루트를 차 세트 `Cars`에 넣고, 차 세트 원점을 차량 원점 자리에 맞춤. `L_Calibrate`에서 정렬한 값으로 위치가 맞는지.
- Quest 3 (T-10): 정적 레벨에서 정렬된 자리, 차 바꾸기, 손이 보이는지(T-02와 같음), 관전 화면 차 이름, 헤드셋에 글 없음.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-10 | 처음 | 작성(사용자 요청: Datasmith 차를 월드에 둔 채 보이기만 바꾸는 정적 보기 레벨) |
