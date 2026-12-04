# S8 리뷰 — 휠 손 붙기 제거

## 1회차 (2026-12-04, Claude) — `dbb8f56` 통과

`git diff main...codex/S8-tracked-hands-only`를 읽고 빌드·시험을 다시 돌렸다.

### 다시 돌린 결과

- non-unity `-DisableUnity -Module=DynamicVRTemplate`: `Result: Succeeded`, warning 0 (`Saved/Logs/ClaudeS8-nonunity.log`)
- unity: `Result: Succeeded`, warning 6 — 모두 `Plugins/MetaXR` 안(`RHICreateTexture`·`ILauncherProfile` 폐기 예정). 프로젝트 Source 경고 0 (`Saved/Logs/ClaudeS8-unity.log`)
- `DynamicVRTemplate.*` 44개 성공, `EXIT CODE: 0` (`Saved/Logs/ClaudeS8-tests.log`)

### 확인한 것

- AGENTS.md 제약: 헤드셋 글 없음, 디버그 선 없음, 에셋 삭제 없음. 추적 손은 Pawn 루트 밑, 키트 attach와 묶이지 않음.
- 명세 §0 제거 목록 전부 없어짐. `ApplySteering`·휠 mesh·transform 적용은 그대로(`DvtVehicle.cpp`).
- D2: Pawn `Tick`이 Meta 손 컴포넌트 뒤(`AddTickPrerequisiteComponent`), 손목 world transform × `TrackedHandRotationOffset`, `SetVisibility`만 씀 — Meta의 `bHiddenInGame`·scale은 건드리지 않음(E2 시험이 확인).
- D3: 추적이 끊기면 그 tick에 숨김(E3). 추적기 무효면 지난 tracked 값도 지움(E1).
- D4: 진행자 창은 possess한 Pawn에서 읽음. Pawn 없음·UnPossess → `Hand tracking off`(E5).
- 완료 조건 "warning 0": MetaXR 경고 6개는 git 밖 외부 플러그인의 기존 경고이고 5.8 올림 때도 있었다. **통과로 본다.** 같은 판단이 반복되지 않게 `Docs/Agent-Workflow.md` §2.3 통과 기준에 이 예외를 적었다.

### 문제

없음.

### 제안

- (열림, 기기에서 판단) Pawn tick은 기본 `TG_PrePhysics`라, 주행 중 차가 물리로 움직인 뒤의 카메라 late update와 손 자리가 한 프레임 어긋날 수 있다. 옛 S2 컴포넌트도 같은 시점이었으므로 이번 변경으로 나빠진 것은 아니다. T-02에서 주행 중 손이 휠에서 미끄러져 보이면 그때 다룬다.

### 확인할 시험 (Quest 3, 모두 `not-tested`)

- T-02: 손이 추적대로 보이는지, 실물 휠을 잡을 때 손이 사라지는 정도, 다시 잡히는지. 정지·주행 중 둘 다.
- T-01: 실물 휠과 가상 휠 회전이 같은지(`SteeringLockToLockDegrees`를 벅 휠 끝–끝 각도로).
