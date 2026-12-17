# DynamicVRTemplate 계획서

작성 2026-11-24 (Claude). 결정이 바뀌면 이 문서를 고치고 아래 "개정 이력"에 남긴다.

## 1. 한 줄

참가자가 실물 시팅 벅(시트·휠·가속·브레이크 페달)에 앉아 VR 속 차를 몰며 앞쪽 hood 높이를 본다. 차(차체 디자인)는 여러 대이고 차마다 부품 변형(variant — hood 등)이 있다. 진행자가 Play 중에 차와 variant를 바꾼다. 관전자는 PC 모니터에서 지금 차·variant를 보고, 헤드셋에는 글이 하나도 없다. 달리지 않고 서 있는 차를 볼 수도 있다(정차, D-14).

## 2. 결정 (사용자 2026-11-24)

| ID | 결정 | 내용 |
|---|---|---|
| D-01 | **정렬 = VRCalibrationKit, 설치 때 한 번** | vBoR에서 빼낸 마커(ArUco 4개) + 앵커(선택) 정렬 플러그인(`C:\Git\VRCalibrationKit`)을 쓴다. 마커는 **시팅 벅의 고정된 곳**에 붙인다. 키트는 VR Pawn을 차량 Actor에 attach하므로 차가 달려도 같은 정렬이 유지된다(키트 `Docs/Integration-Guide.md` §1·§11). 정렬값은 주행·정적이 따로다(D-16) |
| D-02 | **모든 차의 SgRP·주행 특성은 같다** | 다른 것은 차체 디자인과 부품 변형(variant)이다. 그래서 **차량 Actor는 하나**이고, 차 교체 = 그 안의 차체 mesh 세트 교체, variant 교체 = 그 차의 부품 mesh 묶음 교체다(hood가 주 예, 다른 부품도 됨 — 사용자 2026-12-09, [S11](Specs/S11-variant-naming.md)). 정렬점·눈 위치·물리·휠 위치는 그대로다. **같은 레벨에서, 주행 중에도** 바꿀 수 있다(물리·정렬을 건드리지 않으므로 위험이 없다). 차마다 레벨을 따로 두지 않는다 |
| D-03 | **주행 입력 = 벅의 휠·가속·브레이크 페달, RawInput** | 벅 장치는 simracing 소프트웨어를 거쳐 엔진 `RawInput` 플러그인으로 읽는다(사용자 2026-11-24 Q-01). 장치 VID/PID·축 설정은 `Config/DefaultInput.ini`의 `[/Script/RawInput.RawInputSettings]`(AI_Driving `Config/DefaultInput.ini:1-2` 예시), 축 → 조향·가속·브레이크 연결은 Enhanced Input. **포스 피드백 없음.** 키보드 주행은 개발용 |
| D-04 | **VR Pawn과 차량을 나눈다** | 플레이어는 카메라·손만 가진 VR Pawn을 possess한다. PlayerController가 휠·페달 입력을 차량의 `ChaosWheeledVehicleMovementComponent`로 넘긴다. 키트는 "Player 0 Pawn 루트를 차에 attach"하므로(키트 `VRCalAlignmentComponent.cpp:24`·`:123`) 차량을 possess하면 차 자체가 옮겨진다 — 그래서 나눈다. 키트는 고치지 않는다 |
| D-05 | **휠 손 붙기 없음 — 손은 추적 손만** (2026-12-03 바뀜, 사용자) | 참가자는 실물 휠을 잡는다. 가상 휠은 벅 휠 입력으로 돈다(S1 `ApplySteering`, `SteeringLockToLockDegrees`를 벅 휠 각도에 맞춘다). 손은 추적 손만 보이고, 추적이 끊기면 숨긴다(휠을 잡아 손이 가려지면 사라질 수 있음 — 받아들임). 옛 결정(AI_Driving 방식 고정 포즈 손이 휠에 붙음, S2)은 [S8](Specs/S8-tracked-hands-only.md)에서 지운다 |
| D-06 | **헤드셋 안에 어떤 메시지도 없음** | 디버그·경고·안내 글 전부. 알림은 `UE_LOG`. 진행자 창·관전 화면은 PC에만. 예외: 정렬 레벨(`L_DynamicCalibrate`·`L_StaticCalibrate`, D-16)에서 키트 정렬 도구가 G~H 사이에 보이는 정렬점 번호 1–4(설치 담당자용, 사용자 2026-11-24, [S4](Specs/S4-calibration.md) D6) |
| D-07 | **관전(spectator) 화면** | PC 모니터에 참가자 시야 + 지금 **차 이름**과 **variant 이름**만(사용자 2026-11-24 Q-05). 경로는 AI_Driving·vBoR P5h/P5k 방식(Slate → 렌더 타깃 → `ISpectatorScreenController` `TexturePlusEye`, 뷰포트에 올리지 않음 — 올리면 헤드셋에만 간다, AI_Driving `README.md`). 배치는 vBoR P5k(시야 4:3 왼쪽, 오른쪽 칸) |
| D-08 | **진행자(operator) 창** | vBoR P5i 방식의 따로 뜨는 OS 창(`SWindow`) + 에디터 툴바 버튼(P5j). 버튼 = 키보드와 같은 명령. 내용은 §5 |
| D-09 | **이 리포 = 기능만, 맵은 회사 PC에서** | 사용자가 이 프로젝트를 회사 PC로 옮겨 회사 평지 도로 맵과 CAD를 붙인다(사용자 2026-11-24 Q-02). 리포에는 기능 시험용 단순 평지 맵과 샘플 차만 둔다(샘플 차 에셋은 Epic Vehicle 템플릿, 리포에 올림 — 사용자 2026-11-24, [S1](Specs/S1-drive-rig.md) D11). 회사 쪽 에셋은 `Content/CAD/`·`Content/Local/`(git 밖) |
| D-10 | **프로젝트** | `C:\Git\DynamicVRTemplate`, GitHub `bssani/DynamicVRTemplate` **public**. UE 5.8.4, Meta XR 1.209.0(git 밖), 에디터 MCP는 엔진 내장 Epic `ModelContextProtocol`(2026-12-02, 사용자 요청) |
| D-11 | **작업 방식 = vBoR·ReachStudy와 같음** | Claude 명세·리뷰, Codex 앱 구현. 아주 작은 일은 Claude가 직접 |
| D-12 | **주 콘텐츠는 hood가 주행 중 어떻게 보이느냐** | 주행은 수단이다(사용자 2026-11-24). 주행 감각·차량 튜닝·속도 표시에 일을 들이지 않는다. Chaos 차량은 템플릿 기본값에서 시작하고, 흔들림·멀미가 hood 보기를 방해할 때만 손본다 |
| D-13 | **차량 Reset = 가까운 reset point로, 페이드** | 차가 박거나 길을 벗어나면 진행자가 Reset한다(키 `Backspace` + 진행자 창 버튼). 레벨에 놓은 reset point Actor(화살표 = 차 방향) 중 **차에서 가장 가까운 곳**으로 옮긴다. 하나도 없으면 Play 시작 때 차의 자리로. 순서: 검게 페이드 아웃 → 이동·속도 0 → 페이드 인(`PlayerCameraManager::StartCameraFade`, AI_Driving `AI_DrivingPawn.cpp:595-640`의 즉시 검게 → 페이드 인을 아웃·인으로). **AI_Driving과 달리 recenter하지 않는다**(정렬이 깨짐). VR Pawn은 차에 붙어 있어 같이 옮겨진다. 페이드는 글이 아니므로 D-06에 걸리지 않는다. 자동 충돌 감지 없음 |
| D-14 | **정차 모드** (사용자 2026-12-09) | 서 있는 차를 보는 용도로도 쓴다. 차량 `bParked`(Play 시작 상태) + 진행자 창 `Drive`/`Park`. 정차 = Chaos `SetParked`(네 바퀴 잡음), 페달 무시, **조향은 됨**(가상 휠·앞바퀴가 벅 휠을 따름). 움직이는 중(> 5 km/h)에는 정차 안 됨. Reset 뒤에도 유지. 키 없음 ([S10](Specs/S10-parked-mode.md)) |
| D-15 | **정적 보기 레벨** (사용자 2026-12-10) | Datasmith 등으로 월드에 이미 맞는 자리에 놓인 차들을 BP로 만들지 않고 **보이기만 바꿔** 본다. 레벨에 차량 대신 차 세트 Actor(`ADvtStaticCarSet`, 목록 = 차 루트 Actor + 이름)를 두면 정적 보기가 된다. 주행·페달·Reset·정차·운전대 회전 없음. variant는 D-17. 정렬점·`DriverOrigin`은 차 세트 BP에, 정렬은 정적 정렬 레벨에서 따로(D-16). 추적 손 보임, 손 mesh는 `BP_DvtVRPawn`에서 바꿈(주행에도 같음). 진행자 창·관전 화면은 차·variant 이름(D-17), 해 조절 있음. 샘플 `L_StaticView` ([S12](Specs/S12-static-view.md)) |
| D-16 | **주행(dynamic)·정적(static) 나누기** (사용자 2026-12-17) | 맵을 `Content/Samples/Maps/Dynamic/`(`L_DynamicDrive`·`L_DynamicCalibrate`)과 `Static/`(`L_StaticView`·`L_StaticCalibrate`)으로 나눈다. 정렬 component는 owner가 정하는 모드에 따라 `Saved/Calibration/Dynamic/Alignment.json` 또는 `Static/Alignment.json`에 저장·읽기(키트 `CalibrationDirectory` override, 키트는 고치지 않음). 정적 점은 차량과 같을 필요 없음 — 차 세트 BP `BP_DvtStaticCarSet`에 두고 두 정적 레벨이 같이 쓴다. 옛 `Saved/Calibration/Alignment.json`은 자동으로 옮기지 않고 경고 로그만 ([S13](Specs/S13-split-dynamic-static.md)) |
| D-17 | **정적 보기 variant** (사용자 2026-12-17) | 정적 보기에서도 주행처럼 차마다 variant를 바꾼다. 차 세트 `Cars` 항목에 `Variants`(이름 + 부품 Actor 목록). 고르지 않은 variant 부품과 그 밑 Actor를 숨긴다(보이기만, 위치 그대로). 번호 유지·쿨다운·키 `[`/`]`·진행자 창 `Variant`·관전 화면 variant 이름은 주행과 같다. 차 고르기 인터페이스에 variant를 더한다 ([S14](Specs/S14-static-variants.md)) |

## 3. 질문 → 결정 (사용자 2026-11-24)

| ID | 결정 |
|---|---|
| Q-01 | simracing 소프트웨어 + RawInput, 포스 피드백 없음 → D-03. 주 콘텐츠는 hood 보기 → D-12 |
| Q-02 | 리포는 기능만, 회사 PC로 옮겨 맵·CAD를 붙인다 → D-09 |
| Q-03 | 진행자 창에 속도 없음. Reset = 가까운 reset point + 페이드 → D-13, §5 |
| Q-04 | 가상 휠 위치는 고정(벅 휠), **mesh는 차마다 다르다** → 휠 mesh는 차 세트에 들어간다(§4) |
| Q-05 | 관전 화면은 차·hood 이름만 → D-07 |
| Q-06 | 차 `PageUp`/`PageDown`(이전·다음), hood `[`/`]`, 번호 직접 선택은 진행자 창 |

## 4. 구성

| 요소 | 내용 |
|---|---|
| VR Pawn (C++) | 카메라(HMD 고정, S1) + 추적 손 두 개(Meta XR 손 컴포넌트, 손목 keypoint로 자리 잡기 — S8). 이동 없음(키트 attach를 방해하지 않게) |
| PlayerController (C++) | 휠·페달(RawInput)·개발용 키보드 → 차량 입력. 차·variant 교체 키, Reset 키 → 같은 명령. 정차 `Park`·`Drive` 명령(창 전용, D-14) |
| 차량 Actor (C++ 부모 + BP) | Chaos 바퀴 차량 하나. 공통 물리, 정렬점 4개(키트 `VRCal Align Point`), 가상 휠 자리(고정, 벅 휠 입력으로 돎), 차 목록 `Cars`, 정차 `bParked`(D-14). 차 = 차량에 attach한 차체 Actor(`ADvtCarBody`) — 차체 mesh + 휠 mesh(Q-04) + variant component들(`UDvtVariantComponent`, S11 전 이름 `UDvtHoodVariantComponent`, [S3](Specs/S3-car-hood-switch.md)) |
| Reset point (C++ Actor) | D-13. 레벨에 몇 개든 놓는다. 화살표 방향 = 차 방향 |
| 차·variant 교체 | 명령 `SelectCar(i)`·`NextCar`·`PreviousCar`, `SelectVariant(i)`·`NextVariant`·`PreviousVariant`(S11 전 이름 `…Hood…`). 상대 명령은 전환 뒤 쿨다운(차·variant 따로). 차를 바꿔도 variant 번호는 유지(새 차에 그 번호가 없으면 마지막 번호, 고른 번호는 기억 — 사용자 2026-11-24). 보이기만 바꾸고, 차체·variant의 충돌은 늘 끈다(차량 자신과 부딪히지 않게). ReachStudy `AReachDoorVariants` 규칙 ([S3](Specs/S3-car-hood-switch.md)) |
| 정렬 | VRCalibrationKit(복사해 넣고 출처 커밋을 적음). GameMode가 Stage 원점·WorldToMeters 100. 정렬 레벨은 따로(카메라는 거기서만), 주행·정적마다 하나씩, 저장값도 따로(D-16) |
| 관전 화면 | D-07 |
| 진행자 창 | D-08, §5 |
| 정적 보기 | D-15. 차 세트 Actor(정렬점·`DriverOrigin`·차 목록, BP `BP_DvtStaticCarSet`), 같은 GameMode·controller·Pawn. 레벨에 차량이 있으면 주행, 차 세트가 있으면 정적 보기. 정렬은 `L_StaticCalibrate`(D-16). 차마다 variant = 부품 Actor 묶음(D-17) |

## 5. 진행자 창 내용 (Q-03)

- **차**: 지금 차 이름 `(k/N)`, 이전·다음, 목록에서 고르기
- **Variant**: 지금 variant 이름 `(k/N)`, 이전·다음, 목록에서 고르기(Q-06 번호 직접 선택)
- **정렬**: 상태(`Applied` / `NeedsCheck` / `NoSavedValue`)와 이유, 앵커 찾는 중 표시, `Reapply alignment` 버튼(키트 `RequestReapply`)
- **차량**: `Parked`/`Driving` 상태와 `Drive`·`Park` 버튼(D-14), `Reset vehicle` 버튼(D-13, 가까운 reset point로 페이드 이동)
- **손**: 왼손·오른손 추적 여부
- **태양**: DirectionalLight 높이(0–90°)·방위(월드 기준) 슬라이더, `Level default`. Play 동안만, Movable 빛만(사용자 2026-12-06, [S9](Specs/S9-sun-direction.md))
- 정적 보기 레벨(D-15)에서는 차·Variant·정렬·손·태양(차량 칸 없음, D-17)
- 넣지 않음: 속도, Recenter(정렬이 깨짐), 헤드셋으로 보내는 글

## 6. 단계

| ID | 명세 | 핵심 | 완료 조건 |
|---|---|---|---|
| **S0** | 프로젝트 부트스트랩 | C++ 프로젝트, 규칙 문서, Meta XR·MCP 플러그인 복사(git 밖), git·GitHub | **완료 2026-11-24** (Claude). 빌드 결과는 개정 이력 |
| **S1** | 주행 rig — [명세](Specs/S1-drive-rig.md) | VR Pawn, PlayerController 입력 전달(RawInput 휠·페달 + 개발용 키보드), 공통 차량 C++ 부모 + 샘플 차 BP, 시험용 평지 맵, Reset point + 페이드 Reset(D-13), VR 렌더 설정(Instanced Stereo와 가상 텍스처 충돌 — AI_Driving README) | 자동화 시험: 입력 전달, 가장 가까운 reset point 고르기·없을 때 시작 자리. Quest: 벅에서 주행, Reset (T-01) |
| **S2** | 휠 손 붙기 — [명세](Specs/S2-steering-grip.md) | 옛 D-05. **S8에서 지움**(2026-12-03) | — |
| **S3** | 차·hood 교체 — [명세](Specs/S3-car-hood-switch.md) | §4 차 세트·명령·키, 쿨다운 | 자동화 시험: 교체 뒤 보이는 세트가 하나, 주행 중 교체에 물리 영향 없음, 동시 입력 (T-03) |
| **S4** | 정렬 가져오기 — [명세](Specs/S4-calibration.md) | VRCalibrationKit(`main@e915647`, 플러그인은 `864946c`와 같음)을 넣고 차량에 정렬점, 정렬 레벨 | 키트 시험 통과. Quest: 정렬 → 재시작 복원, 차 교체 뒤 같은 자리 (T-04) |
| **S5** | 관전 화면 — [명세](Specs/S5-spectator-screen.md) | D-07 | 헤드셋에는 안 보이고 모니터에만 (T-05) |
| **S6** | 진행자 창 — [명세](Specs/S6-operator-window.md) | D-08, §5, 툴바 버튼 | 버튼 = 키 같은 명령 시험, 창을 눌러도 운전 입력이 끊기지 않음 (T-06) |
| **S8** | 휠 손 붙기 제거 — [명세](Specs/S8-tracked-hands-only.md) | D-05(바뀜): S2 붙기 기능·붙은 손·휠 반지름·손 자리 제거, 추적 손 자리 잡기는 VR Pawn으로, 진행자 창 손 줄은 추적 여부만 | 자동화 시험: 추적 손 보임·숨김, 진행자 창 손 줄. Quest (T-02) |
| **S9** | 진행자 창 태양 방향 — [명세](Specs/S9-sun-direction.md) | §5 태양: 높이·방위 슬라이더, 창은 초점을 가져가지 않음(S6 D2) | 자동화 시험: 변환·범위·빛 고르기·Mobility·되돌리기·창 초점. Quest (T-08) |
| **S10** | 정차 모드 — [명세](Specs/S10-parked-mode.md) | D-14: `bParked`, `Park`·`Drive` 명령, 창 버튼 | 자동화 시험: 페달 무시·조향 유지·풀기·속도 조건·시작값·Reset 유지·창. Quest (T-09) |
| **S11** | hood → variant 이름 — [명세](Specs/S11-variant-naming.md) | D-02(바뀜): 코드·UI·입력 액션 이름, CoreRedirects(git 밖 에셋용, 영구) | 기존 시험 그대로 통과, redirect 시험. Quest (T-03·T-05·T-06 그대로) |
| **S12** | 정적 보기 레벨 — [명세](Specs/S12-static-view.md) | D-15: `ADvtStaticCarSet`, 차 고르기 인터페이스(차량·차 세트 공용), 진행자 창·관전 화면 정적 모드, `BP_DvtVRPawn`(손 mesh), `L_StaticView` | 자동화 시험: 보이기 바꾸기·원래 숨김·목록 정리·위치 그대로·모드 고르기·창·관전·해. Quest (T-10) |
| **S13** | 주행·정적 나누기 — [명세](Specs/S13-split-dynamic-static.md) | D-16: 정렬 component 하위 클래스(모드별 저장 폴더), 맵 폴더·이름, `L_StaticCalibrate`, `BP_DvtStaticCarSet`, 옛 파일 경고 | 자동화 시험: 모드·경로·저장 나뉨·옛 파일 경고·정적 BP 점. Quest (T-04·T-10) |
| **S14** | 정적 보기 variant — [명세](Specs/S14-static-variants.md) | D-17: 차 세트 `Variants`(부품 Actor), 인터페이스에 variant, controller·진행자 창·관전 화면 정적 variant | 자동화 시험: 보이기·바꾸기·번호 유지·원래 숨김·목록 정리·위치 그대로·창·관전. Quest (T-10) |
| **S15** | 리뷰 후속 — [명세](Specs/S15-review-followups.md) | S14 R1-1 부품 정리 경고를 항목마다(이유 포함), S13 R1-1 README 한 줄. 동작은 그대로 | 자동화 시험: 이유별 경고 개수. Quest 없음 |
| **S7** | 회사 환경 통합 | CAD 차체·variant(`Content/CAD/`), 회사 맵(`Content/Local/`), 실제 차 세트 | Quest 전체 흐름 (T-07) |

순서: S1 → S2 → S3 → S4 → S5 → S6 → S8 → S9 → S10 → S11 → S12 → S13 → S14 → S15 → S7. S3은 S2 뒤(차마다 휠 반지름·손 자리를 S2 컴포넌트에 넣는다). S4는 VRCalibrationKit `main@e915647`(PR #2 머지, 기기 시험 끝, 2026-11-24)를 가져온다.

## 7. 시험 (Quest 3, 상태는 전부 `not-tested`)

| T-ID | 내용 |
|---|---|
| T-01 | 벅 휠·페달로 출발·가속·제동·조향. 가상 휠이 실물 휠과 같이 돈다. Reset하면 페이드 뒤 가장 가까운 reset point에, 정렬은 그대로 |
| T-02 | 손이 추적대로 보인다. 실물 휠을 잡았을 때 손이 사라지는 정도를 적는다(D-05: 끊기면 숨김). 가상 휠은 실물 휠과 같이 돈다(T-01) |
| T-03 | 주행 중 차·variant 교체(키보드·진행자 창). 차가 튀거나 멈추지 않음 |
| T-04 | 정렬 저장 → 에디터·Link 재시작 → 같은 자리. 차 교체 뒤에도 같은 자리. 앵커 켬/끔. 주행·정적 정렬 레벨 각각, 한쪽을 저장해도 다른 쪽 파일은 그대로(D-16) |
| T-05 | 모니터에 시야 + 차·variant 이름, 헤드셋에는 글 없음 |
| T-06 | 진행자 창 모든 버튼, 정렬 상태 표시. 페달·휠로 운전하는 중에 버튼을 눌러도 운전이 끊기지 않음 |
| T-07 | 회사 맵·CAD로 전체 흐름 |
| T-08 | 운전 중 진행자 창에서 태양 높이·방위를 바꾸면 그림자·하늘·hood 반사가 바뀐다. 끄는 동안·뒤에 운전이 끊기지 않음. `Level default`로 돌아옴 |
| T-09 | 진행자 창 `Park` 뒤 벅 페달을 밟아도 차가 움직이지 않고, 벅 휠로 가상 휠·앞바퀴가 돈다. 달리는 중에는 `Park`가 흐림. `Drive` 뒤 바로 주행. `bParked`로 시작하면 처음부터 서 있음 |
| T-10 | 정적 보기 레벨: `L_StaticCalibrate` 정렬값으로 벅 자리가 맞음, 차 바꾸기(키·진행자 창)에 한 대만 보임, variant 바꾸기(`[`/`]`·진행자 창)에 고른 부품만 보임, 손이 추적대로 보임(바꾼 손 mesh 포함), 관전 화면 차·variant 이름, 해 조절, 헤드셋에 글 없음 |

## 8. 위험

- **VR hood 시야는 실차와 다르다.** 정렬 오차(점별 ~1.5 cm, vBoR M2), 헤드셋 FOV·해상도, 가상 주행. 결과 해석에 같이 적는다.
- **주행 중 화면 흔들림·멀미.** 차체 pitch·roll이 Pawn에 그대로 전해진다(키트 §11). 필요하면 S1에서 서스펜션 값을 다룬다.
- 휠을 잡은 손은 광학 추적이 자주 끊긴다(주먹이 손을 가림) — D-05(2026-12-03)로 그때는 손이 숨는다. 사용자가 받아들임.

## 개정 이력

- 2026-11-24 — 초안. 사용자 답 반영: SgRP·주행 같음(D-02, 차 교체는 같은 레벨 mesh 교체), 벅에 휠·페달(D-03), 고정 포즈(D-05), 헤드셋 글 없음(D-06), 평지 맵(D-09), 작업 방식(D-11). Q-01~Q-06 열림.
- 2026-11-24 — S0 완료(Claude). `DynamicVRTemplateEditor` Win64 Development 빌드 성공, 경고·오류 0(115 s, MetaXR 포함). 플러그인: ChaosVehiclesPlugin, XRBase, OpenXR, OpenXRHandTracking. Meta XR 1.205.0과 MCP 플러그인(McpAutomationBridge·UnrealAgent)은 vBoR `Plugins/`에서 로컬 복사, git 밖.
- 2026-11-24 — Q-01~Q-06 사용자 답: D-03 RawInput·포스 피드백 없음, D-12 주 콘텐츠 = hood 보기, D-13 Reset(가까운 reset point + 페이드, recenter 없음), D-09 리포는 기능만, Q-04 휠 mesh는 차 세트에, 진행자 창에서 속도 뺌.
- 2026-11-24 — S1 명세 작성. 차량은 possess하지 않고 `bRequiresControllerForInputs` false, 가상 휠은 실물 휠 축 값 그대로, Epic 샘플 차 에셋은 `Content/Vehicles/`(git 밖).
- 2026-11-24 — S1 D11 바꿈(사용자): 샘플 차 에셋 `Content/Vehicles/`를 리포에 올린다.
- 2026-11-24 — S2·S3 명세 작성(사용자 요청, 미리). S2: 런타임 디버그 선 없음(헤드셋에 보임), 에디터 전용 scene proxy. S3: 차 = `ADvtCarBody` Actor, hood = `UDvtHoodVariantComponent`, 차 바꾸면 hood 0(→ 아래에서 바꿈), 쿨다운 차·hood 따로, S3은 S2 뒤.
- 2026-11-24 — S3 D6 바꿈(사용자): 차를 바꿔도 hood 번호 유지. 새 차에 그 번호가 없으면 마지막 번호, 고른 번호(`RequestedHoodIndex`)는 기억.
- 2026-11-24 — S1 리뷰 1회차 통과(`Docs/Reviews/S1-drive-rig.md`). S4 명세 작성: 키트 `864946c` 복사(고치지 않음), 정렬점은 차량에(SgRP 같음), attach는 키트 우선·없으면 `DriverOrigin`, 다시 적용 `F9`, 정렬 레벨은 주행 없는 GameMode. S2 D7 손 연결을 attach와 분리.
- 2026-11-24 — 키트 기기 시험 결과 반영(S4 §0·§8): 키트 기준 `e915647`(플러그인은 `864946c`와 같음), 다시 보정 규칙(가디언 다시 그림·벅 옮김 → M → S), 복원 판정(Link 재연결 뒤 `L_Calibrate`에서 M만 → |dX|·|dY| 2 cm 안), 차량 루트 scale = 1 확인(E10 — 키트는 틀려도 조용함).
- 2026-11-24 — S5·S6 명세 작성(사용자 요청, 미리). S5: vBoR P5h/P5k 경로·배치(시야 4:3 + 오른쪽 칸, `bDrawEyeFirst` 거짓), 칸은 차·hood 이름만, 차가 있는 주행 레벨에서만. S6: vBoR P5i/P5j 창·툴바, **창이 초점을 가져가지 않음**(벅 RawInput이 Slate 초점을 따라가 운전이 끊길 수 있음), 판정 함수를 명령과 공용, hood도 목록 선택. S1 R1-2 FBX 원본 삭제(사용자). S4 Q4-1 답: `L_Calibrate`에 차량은 두고 `Cars`는 비움.
- 2026-11-24 — S4 Q4-2(사용자): 정렬 레벨에서 키트가 G~H 사이에 보이는 정렬점 번호 1–4는 D-06 예외(설치 담당자용, 키트 수정 없음). AGENTS.md에도 적음.
- 2026-11-24 — S4 Q4-3(Codex): 저장값 없는 PIE에서는 키트가 로그·Pawn 검사를 하지 않음(조기 반환) → §5를 MCP 상태 읽기로, Pawn 조건은 새 시험 E11.
- 2026-12-02 — UE 5.8.4로 올림(사용자 요청, Claude). Meta XR 1.209.0(5.8용, 로컬). Target `BuildSettingsVersion.V7`·`IncludeOrderVersion Unreal5_8`. 에디터 MCP를 Epic 공식 `ModelContextProtocol` + `EditorToolset`·`AutomationTestToolset`(에디터 전용)으로 바꿈, vBoR 플러그인은 5.8에서 컴파일 안 돼 로컬에서 뺌. 에디터 빌드 성공(경고는 MetaXR 안의 deprecation뿐), MCP로 `DynamicVRTemplate.*` 49개 통과. Quest 3 시험은 그대로 `not-tested`.
- 2026-12-03 — D-05 바꿈(사용자): 휠 손 붙기 안 함. 가상 휠은 벅 휠 입력으로 돌고(S1에 이미 있음), 손은 추적 손만(끊기면 숨김). S8 명세 작성(S2 기능 제거), 진행자 창 손 줄은 추적 여부만, T-02 바꿈.
- 2026-12-06 — 진행자 창에 태양 방향 추가(사용자): DirectionalLight 높이·방위 슬라이더, 방위는 월드 기준. §5, S9 명세, T-08.
- 2026-12-09 — 정차 모드 추가(사용자): D-14, §4·§5, S10 명세, T-09. hood 교체를 일반 이름 variant로(사용자: 다른 부품도 바꿀 수 있음): D-02·D-07·§1·§4·§5·T-03·T-05 낱말, S11 명세. 지난 명세·리뷰와 Q-05·Q-06(사용자 답 기록)은 그대로 둠. D-12(주 콘텐츠는 hood 보기)는 그대로.
- 2026-12-10 — 정적 보기 레벨 추가(사용자): Datasmith 차를 월드에 둔 채 보이기만 바꿈, 주행·variant·상호작용 없음, 손은 보이고 mesh는 BP Pawn에서 바꿈, 진행자 창·관전 화면은 차 이름만, 해 조절 있음. D-15, §4·§5, S12 명세, T-10.
- 2026-12-17 — 주행·정적 나누기(사용자): 정렬 레벨·`Alignment.json`을 모드마다 따로, 맵 폴더 `Dynamic/`·`Static/`(`L_DriveTest` → `L_DynamicDrive`, `L_Calibrate` → `L_DynamicCalibrate`, 새 `L_StaticCalibrate`), 차 세트 BP. D-16, D-01·D-06·D-15·§4·T-04·T-10, S13 명세. 지난 명세·리뷰의 옛 맵 이름은 그대로 둠.
- 2026-12-17 — 정적 보기 variant(사용자): 정적에서도 주행처럼 부품을 바꿈. D-17, D-15·§4·§5·T-10, S14 명세. D-15의 "variant 없음"을 지움.
- 2026-12-17 — S15 명세(사용자: S13·S14 리뷰 제안 2건을 넘김). 동작 바뀌지 않음.
