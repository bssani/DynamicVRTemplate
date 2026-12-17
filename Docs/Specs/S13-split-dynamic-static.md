# S13 주행·정적 나누기 — 정렬 레벨과 정렬 저장값 따로

| 항목 | 값 |
|---|---|
| 단계 | 계획서 §6 S13. 시험 T-04·T-10(바뀜) |
| 결정 근거 | 계획서 D-16(사용자 2026-12-17: 주행(dynamic)과 정적(static)을 아예 나누고, 정렬 레벨도 따로, `Alignment.json`도 따로). D-01(정렬), D-06(헤드셋 글 — 정렬 레벨 예외), D-15(정적 보기) |
| 베이스 브랜치 | 이 명세 커밋이 들어간 `main` |
| 작업 브랜치 | `codex/S13-split-dynamic-static` |
| 리뷰 파일 | `Docs/Reviews/S13-split-dynamic-static.md` |
| 에디터 작업 | 맵 옮기기·이름 바꾸기, `L_StaticCalibrate` 새로, `BP_DvtStaticCarSet` 새로, 다시 저장(§7) |
| 상태 | 명세 — 구현 전(2026-12-17) |

**주행·정적 보기의 Play 동작(차 고르기·주행·진행자 창·관전 화면·해)은 바꾸지 않는다.** 바뀌는 것은 정렬 값을 어디에 저장하고 읽는지, 정렬 레벨, 맵 위치·이름뿐이다.

## 0. 확인한 사실

- **저장 경로는 키트의 virtual 함수 하나에서 나온다:** `UVRCalAlignmentComponent::CalibrationDirectory()`(`Plugins/VRCalibrationKit/Source/VRCalibrationCore/Public/VRCalAlignmentComponent.h:61`, `protected virtual`)의 기본값은 `Saved/Calibration`이다(`Private/VRCalBuckProfiles.cpp:13-16`). 이 디렉터리에서 나오는 파일:
  - `Alignment.json`: `SavedAlignmentPath`(`VRCalAlignmentComponent.cpp:38-41`). 읽기는 `:64`, 쓰기는 `VRCalBuckProfiles.cpp:167-168`. 앵커 저장도 같은 경로를 받는다(`VRCalAnchorAlignment.cpp:56`·`:105`).
  - `Bucks/<이름>.json`: `VRCalBuckProfiles.cpp:18-21`.
  - `ActiveBuck.txt`: `:86`·`:99`.
  - 키트 안에서 `ProjectSavedDir`를 쓰는 곳은 이 기본값 하나다(시험 제외).
- 그래서 **하위 클래스가 `CalibrationDirectory()`만 override하면** 읽기·쓰기·앵커·buck 파일이 모두 그 폴더로 간다. 키트는 고치지 않는다.
- **정렬 도구는 레벨에 정렬 component가 정확히 하나여야 한다:** `AVRCalMarkerCalibrator`는 world의 Actor를 돌며 `FindComponentByClass<UVRCalAlignmentComponent>()`로 찾고, 둘 이상이면 `"Multiple vehicle alignment components"`로 멈춘다(`Plugins/VRCalibrationKit/Source/VRCalibrationMarker/Private/VRCalMarkerCalibrator.cpp:82-90`). `FindComponentByClass`는 하위 클래스도 찾는다.
- 정렬 component는 C++ 생성자에서 만든다: 차량 `Drive/DvtVehicle.cpp:20`, 차 세트 `Cars/DvtStaticCarSet.cpp:12`. 둘 다 이름은 `Alignment`다.
- 저장값은 **owner 로컬 좌표**다(S12 §0). 그래서 지금 정적 보기는 차 세트의 점·원점을 `BP_SampleVehicle`과 같게 맞춰야 `L_Calibrate` 값을 쓸 수 있다(S12 D4, README "Static view"). 저장값이 나뉘면 이 조건이 없어진다.
- 지금 맵:
  - `Content/Samples/Maps/L_DriveTest`
  - `L_Calibrate`: `ADvtCalibrationGameMode`, `BP_SampleVehicle`(`Cars` 비움), `AVRCalMarkerCalibrator`. S4 D5.
  - `L_StaticView`: `ADvtStaticCarSet` 인스턴스를 C++ 클래스 그대로 놓음.
  - `Config/DefaultEngine.ini:4-5` `GameDefaultMap`·`EditorStartupMap` = `L_DriveTest`.

## 1. 결정

| # | 결정 | 내용 |
|---|---|---|
| D1 | **정렬 component 하위 클래스** | `UDvtAlignmentComponent : UVRCalAlignmentComponent`. 모드 값 `EDvtAlignmentMode { Dynamic, Static }`(`VisibleAnywhere`, 에디터에서 못 바꿈)을 갖는다. `CalibrationDirectory()` = `Saved/Calibration/Dynamic` 또는 `Saved/Calibration/Static`. 그 밖의 키트 동작은 그대로(override는 이 함수와 D4의 BeginPlay뿐) |
| D2 | **모드는 owner가 정한다** | `ADvtVehicle` 생성자가 `Alignment`를 `UDvtAlignmentComponent`(Dynamic)로, `ADvtStaticCarSet` 생성자가 Static으로 만든다. 이름 `Alignment`·`UPROPERTY` 이름·점 4개·`DriverOrigin`은 그대로. 프로퍼티 타입은 `UDvtAlignmentComponent`로 바꿔도 되고 그대로 둬도 된다(§3) |
| D3 | **저장 파일** | 주행 `Saved/Calibration/Dynamic/Alignment.json`, 정적 `Saved/Calibration/Static/Alignment.json`. buck 파일(`Bucks/`·`ActiveBuck.txt`)도 모드 폴더 안에 생긴다. 한쪽을 저장해도 다른 쪽 파일은 바뀌지 않는다 |
| D4 | **옛 파일 알림** | BeginPlay에서, `Bucks`가 비어 있고 자기 `Alignment.json`이 없는데 옛 `Saved/Calibration/Alignment.json`이 있으면 `UE_LOG` Warning 한 줄: 옛 파일을 찾았으니 `Dynamic/`로 옮기거나 다시 정렬하라는 내용(두 경로를 적음). **자동으로 옮기거나 읽지 않는다**(어느 모드 값인지 모름). 헤드셋에 글 없음 |
| D5 | **맵 나누기** | `Content/Samples/Maps/Dynamic/`: `L_DynamicDrive`(옛 `L_DriveTest`), `L_DynamicCalibrate`(옛 `L_Calibrate`). `Content/Samples/Maps/Static/`: `L_StaticView`(옮김), `L_StaticCalibrate`(새로). 옛 맵 파일은 남기지 않는다. `DefaultEngine.ini`의 두 맵 줄 = `L_DynamicDrive` |
| D6 | **정적 정렬 레벨 `L_StaticCalibrate`** | `L_DynamicCalibrate`와 같은 구성: World Settings GameMode = `ADvtCalibrationGameMode`, `AVRCalMarkerCalibrator` 하나, 바닥·빛. 차량 대신 `BP_DvtStaticCarSet` 하나(`Cars` 비움). 정렬 component는 레벨에 이것 하나(§0 도구 조건). `L_StaticView`와 차 세트 Actor transform이 같다 |
| D7 | **차 세트 BP `BP_DvtStaticCarSet`** | `Content/Samples/Blueprints/BP_DvtStaticCarSet`(`ADvtStaticCarSet` 자식). 정렬점 4개·`DriverOrigin`·`Alignment.FloorLocalZCm`은 **이 BP에만** 둔다. `L_StaticView`·`L_StaticCalibrate`가 둘 다 이 BP를 놓아서 정렬 레벨과 보기 레벨의 점 값이 늘 같다. 샘플 값은 지금 `L_StaticView` 인스턴스 값 그대로(= `BP_SampleVehicle` 값). `L_StaticView`의 C++ 인스턴스는 이 BP 인스턴스로 바꾸고 `Cars`·`InitialCar`·transform은 옮겨 넣는다 |
| D8 | **정적 점은 차량과 같지 않아도 된다** | S12 D4의 "점·`DriverOrigin`이 `BP_SampleVehicle`과 같아야 한다"는 조건을 지운다. 정적 차 세트는 자기 좌표에서 벅 마커를 잰 점을 쓰고 `L_StaticCalibrate`에서 정렬한다. 차 세트를 월드 어디에 두든 된다(Datasmith 차들의 자리 기준) |

## 2. 지켜야 할 조건

- 키트·Meta 플러그인 파일은 고치지 않는다.
- 주행·정적 보기의 Play 동작과 기존 시험은 그대로다. 정렬 레벨은 키 M·G·H·S 그대로, 주행 입력 없음(S4 D5).
- 헤드셋 글 예외는 두 정렬 레벨의 정렬점 번호 1–4뿐이다. 주행·정적 보기 레벨에는 예외가 없다.
- 시험은 진짜 `Saved/Calibration/` 아래 파일을 만들거나 지우지 않는다(사용자 정렬값이 있을 수 있음). 임시 폴더를 쓴다.
- 회사 맵·CAD·Datasmith 에셋을 리포에 넣지 않는다.
- 코드·UI·로그 문구는 영어.

## 3. 구현자가 정할 것

- `UDvtAlignmentComponent` 파일 위치(`Calibration/` 권장), 모드 enum 이름.
- 차량·차 세트의 `Alignment` 프로퍼티 타입(키트 타입 그대로 또는 하위 타입).
- 시험에서 경로를 확인할 방법. 예: 폴더를 만드는 순수 함수 `(모드, 루트) → 경로`를 두고 시험은 임시 루트로 부른다. component가 실제로 그 함수를 쓰는지는 공개 읽기 함수로 본다.
- D4 판정을 순수 함수로 뺄지.

## 4. 경계 상황과 시험(자동화, `DynamicVRTemplate.S13.*`)

| ID | 상황 | 기대 |
|---|---|---|
| E1 | 모드 | `ADvtVehicle` CDO·`BP_SampleVehicle` CDO의 `Alignment` = `UDvtAlignmentComponent`, Dynamic. `ADvtStaticCarSet` CDO·`BP_DvtStaticCarSet` CDO = Static |
| E2 | 경로 | Dynamic → `<루트>/Dynamic`, Static → `<루트>/Static`. 두 경로가 다름. component가 쓰는 폴더 = `ProjectSavedDir/Calibration/<모드>` |
| E3 | 저장 나뉨 | 임시 루트에서 Dynamic 폴더에 `FVRCalAlignmentStore::Save`로 값 A, Static 폴더에 값 B → 각각 `Load`하면 A·B. 한쪽을 다시 저장해도 다른 쪽 그대로. 시험 뒤 임시 폴더 지움 |
| E4 | 옛 파일 알림 | (자기 파일 없음, 옛 파일 있음, buck 없음) → 알림. 자기 파일 있음 → 없음. 옛 파일 없음 → 없음. buck 있음 → 없음. 옛 파일을 읽거나 옮기지 않음 |
| E5 | 정적 BP 점 | `BP_DvtStaticCarSet` CDO: 정렬점 4개, `Order` 1–4, 퍼짐 ≥ `PointMinSpanCm`, 루트 scale (1,1,1) |
| E6 | 기존 시험 | `DynamicVRTemplate.*` 기존 시험 그대로 통과. 맵 경로를 쓰는 시험이 있으면 새 경로로 |

## 5. 범위 밖

- 옛 `Alignment.json` 자동 옮기기(D4는 알림만).
- 진행자 창·관전 화면 바꾸기(정렬 줄은 지금처럼 그 레벨 component의 상태를 보인다).
- 정렬 레벨에서 차 보기, 정적 정렬 레벨에 Datasmith 차 놓기(회사 PC에서 `Content/Local/`에 복사본을 만들 수 있음 — README에 한 줄).
- 키트 buck 프로필 쓰기.

## 6. 완료 조건

- 빌드: non-unity `-DisableUnity -Module=DynamicVRTemplate` + unity. 프로젝트 `Source/` 경고 0(`Plugins/MetaXR` 폐기 경고는 예외, Agent-Workflow §2.3).
- `DynamicVRTemplate.*` 전체 시험 통과(S13 E1–E6 추가).
- `README.md`:
  - 맵 이름·경로를 새것으로.
  - "Buck alignment": 주행은 `L_DynamicCalibrate`, 정적은 `L_StaticCalibrate`. 저장 폴더 `Saved/Calibration/Dynamic/`·`Static/`. 옛 파일은 `Dynamic/`로 옮기거나 다시 정렬. 다시 보정 표와 복원 판정은 모드마다 그 정렬 레벨에서.
  - "Static view": `BP_DvtStaticCarSet`을 놓고, 점은 BP에 넣고, `L_StaticCalibrate`에서 정렬. "점을 `BP_SampleVehicle`과 같게"는 지운다.

## 7. 로컬에서 확인할 것

- **에디터 단계(MCP), C++ 빌드 뒤:**
  1. `BP_SampleVehicle`과 모든 맵을 열어 `Alignment` 클래스가 `UDvtAlignmentComponent`이고 점·`FloorLocalZCm` 값이 전과 같은지 MCP로 읽고 다시 저장한다.
  2. 맵을 D5대로 옮기고 이름을 바꾼다. 에디터 Rename/Move를 쓰고, 옛 위치에 redirector가 남으면 정리한다.
  3. `BP_DvtStaticCarSet`을 만들고 `L_StaticView`의 인스턴스를 바꾼다(D7).
  4. `L_StaticCalibrate`를 만든다(D6).
  5. 저장 뒤 `git status`에는 맵 이동·새 맵·새 BP·`BP_SampleVehicle`·`DefaultEngine.ini`만 보여야 한다.
- **PIE(헤드셋 없이):**
  - 네 레벨이 오류 없이 시작하는지.
  - `L_DynamicDrive`·`L_StaticView`에서 `Alignment` `Reason`이 각자 폴더 경로로 `No saved value`인지.
  - `L_StaticCalibrate`에서 `Multiple vehicle alignment components`가 없는지.
- **Quest 3 (T-04·T-10):**
  - `L_DynamicCalibrate`에서 정렬하면 `Dynamic/Alignment.json`만 생기는지.
  - `L_StaticCalibrate`에서 정렬하면 `Static/`만 생기는지.
  - 각 보기 레벨에서 자기 값으로 벅 자리가 맞는지.
  - 앵커 복원 판정(M만, 2 cm)을 두 정렬 레벨에서 각각.

## 개정

| 날짜 | 회차 | 내용 |
|---|---|---|
| 2026-12-17 | 처음 | 작성(사용자 요청: 주행·정적을 나누고 정렬 레벨·`Alignment.json`도 따로) |
