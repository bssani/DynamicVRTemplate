# S15 리뷰 — 리뷰 후속

명세: [Docs/Specs/S15-review-followups.md](../Specs/S15-review-followups.md) · 브랜치 `codex/S15-review-followups`

## 1회차 (2026-12-17, `10d3742`) — 통과

### 확인한 것

- **AGENTS.md 제약:** 로그는 `UE_LOG`만 쓰고 문구는 영어다. 에셋·키트·Meta 변경 없음. 바뀐 파일은 3개(`DvtStaticCarSet.cpp`, 시험, README)다.
- **D1**
  - 빼는 조건과 순서는 S14와 같다(null → 루트 → 루트 밑 아님 → 중복, 그 뒤 중첩). 바뀐 것은 로그뿐이다.
  - 한 줄에 차, variant 번호(1부터)와 이름, 부품 Actor(null이면 `None`), 이유가 다 있다.
  - 이유 낱말 5개가 명세와 같다.
  - 개수 한 줄은 지워졌다.
- **D2:** README "Operator window"에 "Neither calibration level opens this window."가 들어갔다.
- **시험**
  - S14 E5가 이유별 6줄을 정확한 문구로 기대한다(`AddExpectedMessagePlain`, 각 1회).
  - 정리 결과 기대(남는 부품, variant 개수, 보이기)는 그대로다.
- **로컬 빌드·시험(Claude)**
  - non-unity: exit 0, 경고 0.
  - unity: exit 0, 경고 6개는 MetaXR 폐기 경고(예외).
  - `DynamicVRTemplate.*` 67개 모두 Success, Fail 0.
  - 시험 로그에 6줄이 나왔다. 예: `Skipping variant part Actor_1 in car Actor_0 variant 3 (): duplicate.`
  - 로그: `Saved/Logs/ClaudeS15-nonunity.log`, `ClaudeS15-unity.log`, `ClaudeS15-tests.log`.

### 문제

없음.

### 제안

없음. 이름이 빈 variant는 `()`로 나온다. 번호가 있어서 찾는 데 문제없다.

### 확인할 시험

없음(Quest 시험 바뀌지 않음). S13 R1-1·S14 R1-1은 이 브랜치로 반영됐다.
