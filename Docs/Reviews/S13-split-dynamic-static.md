# S13 리뷰 — 주행·정적 나누기

명세: [Docs/Specs/S13-split-dynamic-static.md](../Specs/S13-split-dynamic-static.md) · 브랜치 `codex/S13-split-dynamic-static`

## 1회차 (2026-12-17, `44b3d13`) — 통과

### 확인한 것

- **AGENTS.md 제약**
  - 키트·Meta 파일 변경 없음. diff 16개 파일에 `Plugins/` 없음.
  - 코드·로그 문구는 영어.
  - 헤드셋 글 없음. 경고는 `UE_LOG`만.
  - 회사·차 이름 없음.
- **명세 범위**
  - D1: `UDvtAlignmentComponent`가 `CalibrationDirectory()`만 override한다(`Calibration/DvtAlignmentComponent.cpp:12-15`). 모드는 `VisibleAnywhere` private이다.
  - D2: 차량은 기본 Dynamic, 차 세트는 생성자에서 Static.
  - D3: 저장 폴더가 모드마다 따로다.
  - D4: 옛 파일 경고. buck이 있거나 자기 파일이 있으면 내지 않고, 옛 파일을 읽거나 옮기지 않는다.
  - D5: 맵 폴더·이름, `DefaultEngine.ini` 두 줄.
  - D6·D7: 맵 바이너리에서 참조를 문자열로 확인했다.
    - `L_StaticView`·`L_StaticCalibrate`가 `BP_DvtStaticCarSet`을 참조한다.
    - `L_StaticCalibrate`에만 `AVRCalMarkerCalibrator`·`DvtCalibrationGameMode`가 있다(`L_DynamicCalibrate`와 같음).
    - 정적 맵에는 `BP_SampleVehicle`이 없다(정렬 도구가 component 하나를 요구, 키트 `VRCalMarkerCalibrator.cpp:82-90`).
    - `BP_SampleVehicle`·`BP_DvtStaticCarSet`이 `DvtAlignmentComponent`로 다시 저장됐다.
  - D8: README "Static view"에서 "점을 `BP_SampleVehicle`과 같게"가 빠지고 `L_StaticCalibrate` 순서가 들어갔다.
- **시험 격리**
  - S13 시험은 `UserTempDir` 아래 GUID 폴더만 쓰고 지운다.
  - 시험 뒤 `Saved/Calibration/`이 생기지 않았다(로컬 확인).
- **로컬 빌드·시험(Claude)**
  - non-unity `-DisableUnity -Module=DynamicVRTemplate`: exit 0, 경고 0.
  - unity: exit 0, 경고 6개는 모두 MetaXR 폐기 경고(예외).
  - `DynamicVRTemplate.*` 63개 모두 Success, Fail 0. S13 E1·E2E3·E4·E5 포함.
  - 로그: `Saved/Logs/ClaudeS13-nonunity.log`, `ClaudeS13-unity.log`, `ClaudeS13-tests.log`.

### 문제

없음.

### 제안

| # | 내용 | 상태 |
|---|---|---|
| R1-1 | README "Operator window"에서 "The calibration level does not open this window."가 빠졌다. 지금도 사실이다(정렬 GameMode는 엔진 PlayerController). "Neither calibration level opens this window."로 다시 넣으면 좋다. 머지를 막지 않는다 | 반영함 (`10d3742`, S15) |
| R1-2 | 명세 §7은 PIE `Reason`에 폴더 경로가 보이길 기대했다. 키트 실패 문구에는 경로가 없다(Codex 보고 ③). 실제 경로는 E2가 확인하므로 받아들인다. 명세 쪽 기대가 틀렸다 | 받아들임 |

### 확인할 시험 (Quest 3, `not-tested`)

- **T-04**
  - `L_DynamicCalibrate`에서 M → G → S 하면 `Saved/Calibration/Dynamic/Alignment.json`만 생기는지.
  - `L_DynamicDrive`에서 그 값으로 자리가 맞는지.
  - 앵커 M만 판정이 2 cm 안인지.
- **T-10**
  - `L_StaticCalibrate`에서 정렬하면 `Static/`만 생기고 `Dynamic/` 파일은 그대로인지.
  - `L_StaticView`에서 벅 자리가 맞는지.
  - 앵커 판정을 따로 하는지.
- **회사 PC**
  - 옛 `Saved/Calibration/Alignment.json`이 있으면 두 보기 레벨 Play 때 경고 로그가 한 줄씩 나오는지.
  - `Dynamic/`로 옮긴 뒤 주행에서 `Applied`인지.
