# 에이전트 작업 방식

Codex·Claude·사용자가 이 리포에서 어떻게 일하는지 적는다. 규칙은 [AGENTS.md](../AGENTS.md), 이 문서는 절차다. vBoR 리포의 같은 문서에서 필요한 것만 옮겼다.

작성 2026-11-24 (Claude). ReachStudy의 같은 문서를 옮겼다.

## 1. 역할과 흐름

| 누가 | 하는 일 | 못 하는 일 |
|---|---|---|
| **Claude** (Claude Code, 로컬) | 명세, 코드 리뷰, 조사, 문서·리포 설정, 빌드·시험 재현, 아주 작은 일 직접 처리 | 요청이 없으면 제품 C++를 쓰지 않는다 |
| **Codex** (데스크톱 앱, 로컬 Windows) | 명세대로 구현, 로컬 빌드, 자동화 시험, 커밋 | 명세 밖 기능, push·`main` 머지 |
| **사용자** | 결정, Quest 3 시험, GUI만 되는 일, push·머지 승인 | — |

1. Claude가 `Docs/Specs/<명세>.md`를 쓰고 `main`에 넣는다. `HANDOFF.md`의 "지금 할 일"을 갱신한다.
2. 사용자가 Codex 앱에 보낸다: `HANDOFF.md 읽고 '지금 할 일' 진행해.`
3. Codex가 `codex/<명세>` 브랜치에서 구현·커밋한다(보고 ①~⑤는 커밋 본문). `HANDOFF.md` "Codex 결과"를 채운다.
4. 사용자가 Claude에 보낸다: `Codex 끝났어. 리뷰해.` Claude는 `git diff main...codex/<명세>`를 읽고 빌드·시험을 직접 다시 돌린다. 결과는 `Docs/Reviews/<명세>.md`에 회차로.
5. 리뷰 통과 + 로컬 빌드 확인 뒤 사용자 승인으로 PR·머지.

- **작업 폴더 하나를 둘이 같이 쓴다.** 한 번에 한쪽만. 작업 전에 `git branch --show-current`, `git status`.
- 명세가 모호하면 구현자는 멈추고 묻는다.
- Claude가 코드를 쓰면 리뷰는 Codex가 한다. 쓴 쪽이 자기 코드를 리뷰하지 않는다.

## 2. Unreal 작업 절차

### 2.1 시작 전

- AGENTS.md·CLAUDE.md, [Plan.md](Plan.md), 해당 명세를 읽는다.
- 에디터가 켜져 있는지: `tasklist /FI "IMAGENAME eq UnrealEditor.exe"`. **켜져 있으면 빌드·브랜치 전환·머지를 하지 않는다.**
- 엔진: `C:\Program Files\Epic Games\UE_5.8` (5.8.4).
- `Plugins/MetaXR`가 있는지(git에 없다, README "Setup").

### 2.2 API는 기억이 아니라 소스로

- 플러그인 API는 `Plugins/` 아래 헤더, 애매하면 `.cpp`까지. 엔진 API는 `UE_5.8/Engine/Source/`.
- 근거는 `경로:줄`로 남긴다. 명세·커밋 보고·리뷰 모두.
- 이름·주석을 믿지 않는다(예: MetaXR 새끼손가락 키 문자열은 `Pink`, vBoR 조사 기록).

### 2.3 빌드

에디터를 닫고 백그라운드로 실행한다.

```
"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" DynamicVRTemplateEditor Win64 Development -Project="C:\Git\DynamicVRTemplate\DynamicVRTemplate.uproject" -WaitMutex
```

- 통과 기준: `Result: Succeeded`, 로그에 `warning`·`error` 0(UHT 인자 `-WarningsAsErrors`는 제외). 예외: git 밖 `Plugins/MetaXR` 안의 폐기 예정 경고(1.209.0 기준 6개, 2026-12-04 S8 리뷰). 프로젝트 `Source/`의 경고는 0이어야 한다.
- non-unity(빠진 include 찾기): `-DisableUnity -Module=DynamicVRTemplate`를 붙인다.
- 처음 빌드는 MetaXR까지 컴파일한다.

### 2.4 자동화 시험

- 판정 로직은 엔진 없이 돌릴 수 있는 구조체로 분리하고 `WITH_DEV_AUTOMATION_TESTS` 시험을 붙인다. 손 추적 입력도 합성 입력으로 시험한다.

```
UnrealEditor-Cmd.exe "C:\Git\DynamicVRTemplate\DynamicVRTemplate.uproject" -ExecCmds="Automation RunTests DynamicVRTemplate.<접두어>;Quit" -unattended -nullrhi -nosplash -nosound -log=<이름>.log
```

- 결과: `Saved/Logs/<이름>.log`의 `Result={Success}`, `TEST COMPLETE. EXIT CODE: 0`. `-log=`에는 파일 이름만(경로를 넣으면 안 생김).
- 합성 시험 통과 ≠ 기기 시험 통과. Quest 3 확인 전까지 `not-tested`.

### 2.5 맵 로드 확인

- GUI 에디터로 맵을 연다(headless `-game -nullrhi`는 맵 로드 전 크래시로 판단 불가, vBoR 경험).
- 무시해도 되는 로그: 프로파일러·태블릿 DLL 로드 실패, MetaXR Content `empty engine version`, 헤드셋 미연결 `xrGetSystem() failed`, OpenXR API 1.1 → 1.0 폴백. 빌드: 로컬 MCP 플러그인의 `StructUtils` 폐기 예정 메시지(`McpAutomationBridge.uplugin`, git 밖).
- Meta XR 설문 창이 모달로 떠 종료를 막는다. 에이전트는 대신 답하지 않고 강제 종료한 뒤 `git status`를 본다.

### 2.6 커밋·push

- 브랜치에서 작업. 커밋 본문에 보고 ①~⑤.
- **public 리포:** push 전에 diff에 CAD·회사·프로그램 정보, `Content/CAD/`, Meta 플러그인 파일이 없는지 본다.
- push·PR·`main` 머지는 사용자 승인 후.

### 2.7 에이전트가 못 하는 것 — 사용자 몫

- Quest 3 착용 시험, VR Preview
- Meta XR Project Setup Tool, 대화상자 응답 등 GUI만 되는 일
- 레벨·에셋 편집은 이제 에이전트가 MCP로 한다(§2.8, 사용자 2026-11-23)

### 2.8 에디터 MCP — Epic 공식 (2026-12-02, UE 5.8로 올리며 바꿈, 사용자 요청)

**플러그인(엔진 내장, `.uproject`에서 에디터 전용으로 켬):** `ModelContextProtocol`(서버), `EditorToolset`(Actor·Blueprint·asset·scene·object·static mesh 등), `AutomationTestToolset`(시험 찾기·실행). 모두 Experimental이고 `ModelContextProtocol`은 `NoRedist`라 `TargetAllowList: Editor`로만 켠다(패키지에 들어가지 않음).

**서버 켜기(로컬, git 밖):** 둘 중 하나.

- 에디터 명령줄 `-ModelContextProtocolStartServer`
- `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini`:

```
[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]
bAutoStartServer=True
```

- 주소 `http://127.0.0.1:8000/mcp`(포트는 같은 설정의 `ServerPortNumber` 또는 `-ModelContextProtocolPort=N`). 토큰 없음, localhost만 받는다.
- Claude Code 등록: 리포 루트 `.mcp.json`(git 무시). 에디터 콘솔 `ModelContextProtocol.GenerateClientConfig ClaudeCode`가 만든다(서버 이름 `unreal-mcp`). 등록하지 않아도 HTTP로 부를 수 있다(`initialize` → 응답 헤더 `Mcp-Session-Id` → `tools/call`).
- 도구는 셋: `list_toolsets` → `describe_toolset` → `call_tool`(`toolset_name` + **접두어 없는** `tool_name` + `arguments`). 스키마의 `required` 칸은 기본값이 있어도 빈 값으로 넣어야 한다(예: `find_actors`에 `name`·`tag`·`collision_channels`).
- 시험: `AutomationTestToolset`의 `DiscoverTests` → `RunTestsByFilter`(`DynamicVRTemplate`). 2026-12-02 확인: 49개 통과.

**옛 vBoR 플러그인(`McpAutomationBridge`·`UnrealAgent`):** UE 5.7용이라 5.8에서 `UnrealAgent`가 컴파일되지 않는다(`IWebBrowserWindow::SetParentDockTab` 없음). 로컬에서 `_DisabledPlugins/`(git 무시)로 옮겨 두었다. 쓰지 않는다.

**순서:** 코드 단계(에디터 닫힘: 빌드·시험) → 에디터 단계(에디터 열림: MCP로 만들고 `SceneTools.save_actor`·저장) → 확인(속성 읽기, 필요하면 PIE) → **에디터 닫기**(`taskkill /PID`, 저장했으므로 잃을 것 없음) → `git status`.

**하지 않는 것:** 사용자가 연 에디터에 쓰기(열려 있으면 멈추고 보고), 에셋 삭제·이름 바꾸기, 사용자 레벨 수정(명세가 허락한 경우 빼고), `Config/*.ini` 변경, MCP Python·콘솔로 이 금지를 우회하기.

**확인한 것(ReachStudy 2026-11-23):** PIE에서 헤드셋이 없으면 `LogHMD: GetCurrentInteractionProfile ... session is null` 경고가 프레임마다 난다 — 잡음. 헤드셋 없는 PIE 카메라는 바닥 높이(Stage 원점)라 화면이 거의 비어 보인다. 배치 확인은 MCP로 속성·transform을 읽는다(공식 toolset의 화면 캡처는 아직 확인 안 함).

## 3. 기록 체계

| 무엇 | 어디 |
|---|---|
| 범위·결정·단계·시험 | [Plan.md](Plan.md) |
| 작업 단위 | `Docs/Specs/<ID>-<이름>.md` |
| 리뷰 회차 | `Docs/Reviews/<명세 이름>.md` |
| 지금 할 일(휘발) | `HANDOFF.md` (git 무시) |
