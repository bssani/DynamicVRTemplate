# S12 리뷰 — 정적 보기 레벨

## 1회차 (2026-12-10, Claude) — `1062822` 통과

`git diff main...codex/S12-static-view`를 읽고 빌드·시험을 다시 돌렸다.

### 다시 돌린 결과

- non-unity `-DisableUnity -Module=DynamicVRTemplate`: `Result: Succeeded`, 프로젝트 `Source/` 경고 0 (`Saved/Logs/ClaudeS12-nonunity.log`)
- unity: `Result: Succeeded`, 프로젝트 `Source/` 경고 0, `Plugins/MetaXR` 폐기 경고만(§2.3 예외) (`Saved/Logs/ClaudeS12-unity.log`)
- `DynamicVRTemplate.*` 59개 성공(54 + S12 5개), `EXIT CODE: 0` (`Saved/Logs/ClaudeS12-tests.log`)

### 확인한 것

- D1–D3 `ADvtStaticCarSet`: `Cars` = `Root` + `DisplayName`, 루트와 attach된 Actor(재귀)를 `SetActorHiddenInGame`으로만 바꿈. 원래 hidden 값 기억·EndPlay 복원, 원래 숨김은 계속 숨김. null·중복·중첩 루트는 빼고 Warning. 위치·attach를 건드리지 않음.
- D4: 정렬 component·점 4개(`Order` 1–4)·`DriverOrigin`이 차량과 같은 이름·구조. Pawn attach는 키트 우선, 없으면 `DriverOrigin`(`ShouldAttachToDriver`를 owner로 일반화).
- D5: `IDvtCarSelection::FindSingleSource`가 차량·차 세트를 합쳐 정확히 하나일 때만 원천을 돌려줌. 둘 다·둘 이상·없음 → Error, 모드 없음. 해 찾기는 그 전에 돎. 정적에서도 같은 입력 매핑, 페달·variant·정차·Reset은 차량이 없어 아무것도 안 함.
- D6: C++ 전용 `UINTERFACE`, 차량·차 세트가 구현. controller·창·관전이 차 부분을 이 인터페이스로 읽음. 쿨다운·판정은 `FSelection`(variant 0).
- D7: 정적이면 머리줄 variant 줄, `Variant`·`Vehicle` 섹션 collapse. 정렬은 `GetAlignment()`(차량 또는 차 세트). 주행 창은 그대로(S6·S10 시험 통과).
- D8: 관전 패널은 원천에서 차 이름, variant 칸은 차량일 때만.
- D10: `BP_DvtVRPawn`(C++ 기본값), `BP_DvtGameMode` Default Pawn = 그것. C++ 손 코드 변경 없음. README "Hand mesh" 절.
- D11: `L_StaticView`는 `BP_DvtGameMode`, 리포의 SportsCar mesh(차체·유리 / 차체·바퀴)만 참조. 회사·CAD 에셋 참조 없음(에셋 안 `/Game/` 경로로 확인).
- README "Static view" 절: 원점을 차량 원점에, 점·`DriverOrigin`·`FloorLocalZCm`를 `BP_SampleVehicle`과 같게, 루트 중첩 금지.
- 헤드셋 글 없음, 문구 영어, 범위 밖 기능 없음.

### 문제

없음.

### 제안

1. (작음) `DvtDrive::HasSingleVehicle`(`Drive/DvtDriveLogic.h:8`)은 이제 제품 코드에서 안 쓰이고 시험(`DvtDriveTests.cpp:134-136`)만 남았다. 다음에 그 파일을 만질 때 지운다.
2. (참고) `L_StaticView` 안에 `/Game/Samples/Maps/L_DriveTest` 문자열이 있다(맵을 복제해 만든 흔적으로 보임). 로드·시험에는 문제없다. 에디터 Reference Viewer에서 실제 참조로 나오면 그때 정리한다.
3. (사용자 PC에서 판단) 차 세트 원점을 차량 원점과 같은 자리에 두는 것은 사람이 맞춘다. 어긋나면 정렬된 벅 자리와 차가 그만큼 어긋난다. 첫 설치 때 `L_DriveTest`의 차량과 같은 좌표로 차 세트를 놓는다.

### 확인할 시험 (Quest 3, `not-tested`)

- T-10: `L_Calibrate` 정렬값으로 정적 레벨 벅 자리, 차 바꾸기, 추적 손(바꾼 mesh 포함), 관전 화면 차 이름, 해, 헤드셋 글 없음.
- T-03·T-05·T-06·T-09: 주행 레벨이 전과 같은지.
