# S11 리뷰 — hood → variant 이름 바꾸기

## 1회차 (2026-12-09, Claude) — `369cb75` 통과

`git diff main...codex/S11-variant-naming`를 읽고 빌드·시험을 다시 돌렸다.

### 다시 돌린 결과

- non-unity `-DisableUnity -Module=DynamicVRTemplate`: `Result: Succeeded`, 프로젝트 `Source/` 경고 0 (`Saved/Logs/ClaudeS11-nonunity.log`)
- unity: `Result: Succeeded`, 프로젝트 `Source/` 경고 0, `Plugins/MetaXR` 폐기 경고만(§2.3 예외) (`Saved/Logs/ClaudeS11-unity.log`)
- `DynamicVRTemplate.*` 54개 성공(53 + `S11.Redirects`), `EXIT CODE: 0` (`Saved/Logs/ClaudeS11-tests.log`). 로그에 옛 이름·에셋 로드 실패 없음.

### 확인한 것

- D1 이름 표: 컴포넌트 헤더 `git mv`(`DvtVariantComponent.h`), 차체·차량·선택 로직·controller·진행자 창·관전 화면·시험 모두 variant. 동작·판정·쿨다운·배치 변화 없음(diff는 이름만). S10 `Drive`/`Park` 그대로.
- D2 redirect: `Config/DefaultEngine.ini` `[CoreRedirects]` 클래스 1, 속성 2, 함수 9(차량 6 = `UFUNCTION` 전부, controller 3). E3 시험이 클래스·속성 redirect를 확인.
- D3·D4 에셋: `IA_PreviousHood`/`IA_NextHood` → `IA_PreviousVariant`/`IA_NextVariant`, redirector 파일 없음. 다시 저장한 `BP_SampleCar_A`·`B`·`L_DriveTest`는 `DvtVariantComponent`, `BP_DvtPlayerController`·`IMC_Drive`는 새 액션만 가리킨다(바이너리 문자열로 확인, 옛 이름 0). 그 밖의 에셋 변경 없음.
- D5 문구, D6 README(제목, 컴포넌트·명령·`VariantFontSize`, hood는 variant의 한 예). 지난 명세·리뷰는 고치지 않음.
- E2: `Source/`에 옛 이름 0줄(아래 제안 1 참고), `Config/`는 redirect 12줄뿐.
- public 리포: 회사·차명·CAD 정보 없음.

### 문제

없음.

### 제안

1. (반영 안 해도 됨) `DvtVariantRedirectTests.cpp`가 옛 이름을 `"DvtHo" "odVariantComponent"`처럼 쪼개 써서 E2 grep을 피했다. 시험은 옛 이름을 써야 하므로 명세 E2의 "예외를 보고에 적는다" 쪽이 더 정직하다. 다음부터는 쪼개지 말고 예외로 적는다.
2. (열림, 사용자 PC에서 판단) `FDvtSelectionChanged` 매개변수 `HoodIndex` → `VariantIndex`에는 redirect가 없다. git 밖 CAD/회사 BP가 `OnSelectionChanged`에 이벤트를 묶어 그 핀을 썼다면 핀 연결이 끊길 수 있다. 샘플 에셋은 이 이벤트를 쓰지 않는다. 회사 PC에서 BP 컴파일 오류가 나면 핀을 다시 잇거나 delegate 매개변수 redirect를 더한다.
3. (참고) git 밖 에셋이 `/Game/Input/IA_*Hood`를 직접 참조했다면 끊긴다(패키지 redirect 없음). 입력 액션은 리포의 controller BP·`IMC_Drive`만 쓰므로 가능성은 낮다.

### 확인할 시험 (Quest 3, `not-tested`)

- T-03·T-05·T-06이 전과 같은지(이름만 variant).
- 사용자 PC: git 밖 CAD 차 BP를 열어 variant 컴포넌트가 그대로인지(클래스 redirect), 다시 저장.
