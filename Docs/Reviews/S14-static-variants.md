# S14 리뷰 — 정적 보기 variant

명세: [Docs/Specs/S14-static-variants.md](../Specs/S14-static-variants.md) · 브랜치 `codex/S14-static-variants`

## 1회차 (2026-12-17, `721c34c`) — 통과

### 확인한 것

- **AGENTS.md 제약**
  - 위치·attach·충돌을 건드리지 않는다. `SetActorHiddenInGame`만 쓰고, E6 시험이 transform·부모·충돌을 확인한다.
  - 헤드셋 글 없음. 경고는 `UE_LOG`만.
  - 키트·Meta 파일 변경 없음.
  - 코드 문구는 영어. 회사·차 이름 없음.
  - 에셋 변경은 `L_StaticView` 하나.
- **명세 범위**
  - D1: `FDvtStaticVariant`(`DisplayName` + `Parts`).
  - D2: Actor마다 가장 가까운 등록 부품의 variant 번호를 BeginPlay에 한 번 기록하고, 고르지 않은 variant를 숨긴다. 원래 숨김은 그대로 둔다(`Cars/DvtStaticCarSet.cpp` `ApplyVisibility`).
  - D3: null·루트·다른 차·중복·중첩 부품을 빼고, 빈 variant는 남긴다. 중첩 처리는 variant 순서와 상관없이 바깥 부품을 남기고, 지운 자식은 부모 variant를 따른다(E5).
  - D4: `FSelection` 그대로. 쿨다운은 차와 variant가 따로다.
  - D5: 인터페이스에 9개 함수를 더했다. `ADvtVehicle`은 `override` 표시만 바뀌었고 `UFUNCTION`은 그대로다.
  - D6–D8:
    - controller·창 모델·패널·관전 모델이 variant를 인터페이스로 읽는다.
    - `DrivingOnly`는 이제 `Vehicle` 섹션에만 쓰인다.
    - 관전 모델의 `ADvtVehicle` 의존이 빠졌다.
  - 명세 밖으로 커진 범위는 없다.
- **S12 시험 바꿈:** 정적 진행자 창 시험이 "Variant 섹션 숨김"에서 "보임 + `No variants`"로 바뀌었다. D7 그대로다.
- **로컬 빌드·시험(Claude)**
  - non-unity `-DisableUnity -Module=DynamicVRTemplate`: exit 0, 경고 0.
  - unity: exit 0, 경고 6개는 MetaXR 폐기 경고(예외).
  - `DynamicVRTemplate.*` 67개 모두 Success, Fail 0. S14 4개를 포함한다(E1E2E4E6, E3, E5, E7).
  - 로그: `Saved/Logs/ClaudeS14-nonunity.log`, `ClaudeS14-unity.log`, `ClaudeS14-tests.log`.

### 문제

없음.

### 제안

| # | 내용 | 상태 |
|---|---|---|
| R1-1 | 목록 정리 경고가 차마다 개수 한 줄뿐이다(`Removed %d invalid variant part entries from car %s.`). 명세 D3은 빠진 항목마다 한 줄씩을 뜻했다. 회사 맵에서 Datasmith 차 5대에 부품을 넣다 보면 어느 Actor가 왜 빠졌는지가 필요하다. 항목마다 variant 이름·Actor 이름·이유(null / not under root / duplicate / nested)를 적어 주면 좋다. 머지를 막지 않는다 | 반영함 (`10d3742`, S15) |
| R1-2 | (S13 R1-1에서 이어짐) README "Operator window"에 "Neither calibration level opens this window."가 아직 없다 | 반영함 (`10d3742`, S15) |

### 확인할 시험 (Quest 3, `not-tested`)

- **T-10**
  - `L_StaticView`에서 `[`/`]`와 진행자 창 `Variant`로 부품이 바뀌고 고른 것만 보이는지.
  - variant 없는 차에서 `No variants`인지.
  - 차를 바꿀 때 번호가 유지되는지.
  - 관전 화면에 variant 이름이 나오는지.
  - 헤드셋에 글이 없는지.
- **회사 PC:** Datasmith 차마다 `Variants`에 부품 Actor를 넣고 바뀌는지. 빠진 항목 경고가 있으면 R1-1 참고.
