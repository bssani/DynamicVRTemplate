# S10 리뷰 — 정차 모드

## 1회차 (2026-12-09, Claude) — `092b990` 통과

`git diff main...codex/S10-parked-mode`를 읽고 빌드·시험을 다시 돌렸다.

### 다시 돌린 결과

- non-unity `-DisableUnity -Module=DynamicVRTemplate`: `Result: Succeeded`, 프로젝트 `Source/` 경고 0 (`Saved/Logs/ClaudeS10-nonunity.log`)
- unity: `Result: Succeeded`, 프로젝트 `Source/` 경고 0, `Plugins/MetaXR` 폐기 경고만(§2.3 예외) (`Saved/Logs/ClaudeS10-unity.log`)
- `DynamicVRTemplate.*` 53개 성공, `EXIT CODE: 0` (`Saved/Logs/ClaudeS10-tests.log`)

### 확인한 것

- D1: `ApplyParkedState`가 throttle·brake 0 뒤 Chaos `SetParked`. 자체 핸드브레이크 없음, 물리 끄기·sleep 없음.
- D2: `bParked` 차량 속성(`EditAnywhere`, `BlueprintReadOnly`, `Drive`), `BeginPlay`에서 속도 조건 없이 적용(E5). Play 중 변경은 `SetParked`뿐.
- D3: 페달 차단은 차량 `ApplyThrottle`·`ApplyBrake` 한 곳, controller가 그것을 부름. `ApplySteering`은 그대로(E2).
- D4·D7: `Drive`는 페달 0으로 풀고 다음 입력에서 이어짐(E3). Reset·교체 뒤 정차 유지(E6) — Chaos `ResetVehicleState`가 `bParkEnabled`를 건드리지 않음.
- D5: `CanParkAtSpeed`가 엔진 없는 순수 함수, 전진·후진 경계 시험(E4). `CanPark`/`CanDrive`를 창 판정과 명령이 같이 씀. 거절 이유 `Stop the car first`, 같은 상태는 `Current`(기존 `Style`이 Current 모양으로 그림).
- D6: `Park()`·`Drive()` 절대 명령, 토글·키 없음.
- D8: `Vehicle` 섹션 = 상태 줄 → `Drive`/`Park`(`Pair`) → `Reset vehicle`. 기존 `Button`이라 초점을 받지 않고 누른 뒤 초점 복원(E8).
- 헤드셋·관전 화면 변경 없음, 문구 영어, 범위 밖 기능 없음. README에 `bParked`·`ParkMaxSpeedKmh`·표 줄.

### 문제

없음.

### 제안

- (열림, 작음) `bParked`가 `EditAnywhere`라 PIE 중 Details에서 바꾸면 Chaos 정차와 어긋날 수 있다(값만 바뀜). 명세 D2가 그렇게 정했고 진행자 창 경로는 맞으므로 지금은 그대로 둔다. 헷갈리면 나중에 `PostEditChangeProperty`에서 Play 중이면 `SetParked`를 부르게 한다.

### 확인할 시험 (Quest 3, `not-tested`)

- T-09: 정차 중 벅 페달 무시, 벅 휠로 가상 휠·앞바퀴 회전, 달리는 중 `Park` 흐림, `Drive` 뒤 바로 주행, `bParked` 시작.
- T-06: `Drive`/`Park`를 눌러도 운전 입력이 끊기지 않는지.
