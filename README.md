# DynamicVRTemplate

Seated VR driving on a physical seating buck (Unreal Engine 5.8.4, Meta Quest 3 over Link, hand tracking, Chaos Vehicles).
The driver sits in a physical buck with a steering wheel and pedals and drives a virtual car. Car body designs and variants can be switched at runtime. A spectator view goes to the PC monitor and an operator window controls the session; nothing is shown as text inside the headset.

Status: S14 static-view car and part variants. Quest 3 validation for T-04 and T-10 remains `not-tested`. See [Docs/Plan.md](Docs/Plan.md) (Korean).

## Setup

1. Unreal Engine 5.8.4, Visual Studio 2022 with the Game development with C++ workload, Meta Quest Link.
2. **Meta XR Plugin 1.209.0 (UE 5.8 build) is not in this repo** (parts are under the Oculus SDK License). Copy it to `Plugins/MetaXR` (the folder contains `OculusXR.uplugin`).
3. Build:
   ```
   "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" DynamicVRTemplateEditor Win64 Development -Project="<abs path>\DynamicVRTemplate.uproject" -WaitMutex
   ```

Vehicle CAD is never committed: imported CAD lives under `Content/CAD/`, site-only assets under `Content/Local/` (both git-ignored).

## Wheel and pedals

Open `Content/Samples/Maps/Dynamic/L_DynamicDrive`. The player possesses the camera-only VR Pawn; the separate sample vehicle receives driving input through the PlayerController. Keyboard controls for development: A/D steer, W throttle, S brake (reverse at rest), Backspace reset. Reset fades out, moves to the nearest reset point, clears velocity, then fades in without recentering.

On the buck PC, enable the simracing device and configure **Project Settings → Raw Input**: add its hexadecimal VID/PID, then assign each physical axis a `Key`, `bInverted`, and `Offset`. Device IDs are site-specific and are not included in this repository.

`Content/Input/IMC_Drive` uses placeholder `GenericUSBController_Axis1` for steering, `Axis2` for throttle and `Axis3` for brake. Match these to your device in Raw Input settings and adjust mapping modifiers so steering covers -1 to +1 (center 0), and each pedal covers 0 to 1 (released 0). Verify both endpoints and release before driving. Set the vehicle's `SteeringLockToLockDegrees` to the same total rotation range as the simracing software (default 900 deg). The visible wheel follows this raw axis directly.

The sample SportsCar and PhysicsMaterials assets under `Content/Vehicles/` come from Epic's Vehicle template, copied with their original package paths. They are development samples; replace them with local assets for site use. Without saved alignment, the VR Pawn uses the approximate `DriverOrigin`. Quest 3 + buck validation is T-01 in the plan and remains `not-tested`.

Enable `bParked` in the vehicle's **Drive** settings to start Play parked. `ParkMaxSpeedKmh` sets the Park button's forward and reverse speed limit, which defaults to 5 km/h. Above that limit, Park is disabled. While parked, Chaos holds the wheels and both pedals are ignored. The buck wheel still steers the front wheels and turns the virtual steering wheel. **Drive** releases parking, and **Reset vehicle** preserves the current mode.

## Cars and variants

Create a Blueprint with `ADvtCarBody` as its parent. Add body meshes under its root and set `DisplayName`. Place each car in the driving level and attach it to the sample vehicle with zero relative location and rotation, and unit scale: car origin equals vehicle origin. Assign these level instances to the vehicle's `Cars` array in the desired selection order. All cars share the existing chassis physics and driver origin; car primitives have collision disabled at BeginPlay. When cars exist, the vehicle's own primitives outside `SteeringWheelPivot` are hidden unless `bHideChassisWhenCarsExist` is disabled. This includes its original static body meshes, which stay available when no cars are configured. Original game-hidden flags are restored at EndPlay.

For each variant, add a `DvtVariantComponent` and attach its meshes beneath it. Set its `DisplayName` and `SortOrder`. Variant indices follow ascending `SortOrder`, then case-sensitive component name for ties. A car may have no variants. The sample cars have three and two variants. A hood is one example of a part that a variant can swap. Parts that were authored with visibility disabled stay hidden when their car or variant is selected.

Set each car's `SteeringWheelMesh` and `SteeringWheelMeshTransform`. The wheel transform is relative to the vehicle's fixed `SteeringWheelPivot`; keep that pivot at the buck wheel position. If a CAD wheel mesh uses the car origin as its pivot, use `SteeringWheelMeshTransform` to offset it into the wheel pivot frame before it rotates. An empty wheel mesh hides the wheel. Set the vehicle's `SteeringLockToLockDegrees` to the physical buck wheel's actual lock-to-lock angle in degrees.

Hands follow tracked wrist positions independently of car selection and disappear when tracking is lost. The VR Pawn's `TrackedHandRotationOffset` adjusts hand mesh rotation in degrees. Gripping the physical wheel can obscure optical tracking and hide the hands (T-02, `not-tested`).

During Play, PageUp / PageDown select the previous / next car; [ / ] select the previous / next variant. Relative commands wrap around and have separate car and variant cooldowns (default 0.5 s). Direct `SelectCar(index)` and `SelectVariant(index)` commands bypass cooldowns. Repeating the current index does nothing. A car switch retains the requested variant index, displaying the last available variant if the new car has fewer; returning to the original car restores the requested index. Selection only changes visuals and wheel mesh, including while driving. Quest 3 + buck validation is T-03 and remains `not-tested`.

## Static view

Open `Content/Samples/Maps/Static/L_StaticView` for a sample with two overlapping car hierarchies. To set up a viewing level, use `BP_DvtGameMode` and place one `BP_DvtStaticCarSet` from `Content/Samples/Blueprints`. Choose its position and orientation to suit the cars already placed in the level, and keep its scale at **(1,1,1)**. In the Blueprint, set `AlignPoint1`–`AlignPoint4` to the measured buck marker centers and `Alignment.FloorLocalZCm` to the floor height in the set's local coordinates. Set `DriverOrigin` as the fallback Pawn origin. Place the same Blueprint at the same transform in `L_StaticCalibrate` with an empty `Cars` list, then calibrate there. For a site setup, keep your calibration level copy in `Content/Local/`.

In the set's `Cars` list, pick each imported Datasmith car's root Actor and set its `DisplayName`. Give each entry its own root, with its parts attached below it. Keep all car roots separate in the attachment tree.

Under each car's `Variants`, add a `DisplayName` and pick the level Actors in `Parts`. Pick part roots beneath that car's root. Their attached children follow them automatically. List each part once per car and leave nested parts out of the list. Variants appear in array order. An empty `Parts` list is valid for a choice such as `Base`, and a car can have zero variants. The sample's `Sample A` switches between `Standard Glass` and `Painted Cover`. `Sample B` has zero variants.

During Play, use PageUp / PageDown or the operator window to select a car. Use `[` / `]` or the operator window's **Variant** section to select its parts. The selected variant index carries across cars, with shorter lists showing their last variant when needed. The spectator panel shows the car and the selected variant when available. The operator window also offers alignment reapplication, hand status, and sun control. Use a Movable directional light with **Atmosphere Sun Light** enabled for the sun controls. Quest 3 validation is T-10, `not-tested`.

## Hand mesh

1. Open `Content/Samples/Blueprints/BP_DvtVRPawn`, the default Pawn in `BP_DvtGameMode` for driving and static viewing.
2. Select the inherited `LeftTrackedHand` or `RightTrackedHand` component and assign its **Skeletal Mesh**.
3. In `BoneNameMappings`, map each tracked bone to the matching bone in the skeletal mesh. Set `MaterialOverride` if the hand needs a different material. Adjust `TrackedHandRotationOffset` if needed to align the mesh with the tracked wrist.
4. Compile and save the Blueprint, then start Play to preview. An empty Skeletal Mesh uses the Meta runtime hand.

## Buck alignment

`Plugins/VRCalibrationKit` is copied unchanged from [VRCalibrationKit commit e915647](https://github.com/bssani/VRCalibrationKit/tree/e915647/Plugins/VRCalibrationKit). Print marker PDFs from that repository's `Docs/Markers/` at **100% scale, 60 mm**. Attach markers to fixed parts of the seating buck. Default marker IDs are 1–4, matching `AlignPoint1`–`AlignPoint4` on the vehicle or static car set, in `Order` 1–4.

In `BP_SampleVehicle`, replace the four placeholder point positions with the measured buck marker centers relative to the shared vehicle/SgRP coordinate frame (+X forward, +Y right, +Z up, cm). The placeholders span a 40 × 40 cm square; real points must span at least 20 cm. Set `Alignment.FloorLocalZCm` to the real floor height in that same local frame. Keep the vehicle root scale **(1,1,1)** in the Blueprint and every level instance. A scaled root silently prevents alignment and sets `NeedsCheck`; check the component's `Reason`. All car designs share these points and alignment.

Choose the calibration level for the mode you plan to use.

| Mode | Calibration level | Alignment file |
|---|---|---|
| Driving | `Content/Samples/Maps/Dynamic/L_DynamicCalibrate` | `Saved/Calibration/Dynamic/Alignment.json` |
| Static view | `Content/Samples/Maps/Static/L_StaticCalibrate` | `Saved/Calibration/Static/Alignment.json` |

Both calibration levels use the engine PlayerController. Press **M → G → S** to measure all four markers, preview their fit, and save. H undoes the preview. Read progress and `Max XY` in the PC Output Log (`LogVRCalMarker`). The four alignment point numbers 1–4 may appear between G and H in these calibration levels.

`L_DynamicDrive` and `L_StaticView` load the file for their own mode. **F9** requests reapplication. A request during anchor discovery is deferred with one log line. Without saved alignment, the Pawn stays attached to `DriverOrigin`. Reapply and vehicle Reset preserve the tracking origin.

If you have a legacy `Saved/Calibration/Alignment.json` measured for driving, move it to `Saved/Calibration/Dynamic/Alignment.json` or recalibrate in `L_DynamicCalibrate`. Calibrate static viewing in `L_StaticCalibrate`. The project logs the legacy path when it finds that file and the mode has no saved alignment or buck profiles.

Anchors are off by default. On each buck PC, enable them in the ignored `Config/UserEngine.ini`:

```ini
[ConsoleVariables]
VRCal.AnchorAlignment=1
```

Enable Spatial Data in Link and look toward the calibrated area on Play. To check restoration after a Link reconnect or editor restart, open the calibration level for that mode, wait for `Alignment Applied`, then press **M only**. The log `Marker fit vs pawn (Applied) | dX … | dY …` must say `Applied` and both absolute dX and dY must be within **2 cm**. If either condition fails, recalibrate and record the result. Check driving and static viewing separately. Reboot and next-day restoration still need device testing.

| Event | Action in that mode's calibration level |
|---|---|
| Play restart, Link reconnect, headset sleep | Let the anchor restore; use the M-only check if uncertain. |
| Boundary (guardian) redrawn | Recalibrate with M → S. |
| Buck or markers moved | Recalibrate with M → S. |
| `anchor not found` | Check Link Spatial Data, look toward the calibrated area, restart Play. Recalibrate if it persists. |

With anchors disabled, saved values are valid only while the Stage origin stays unchanged; a Link reconnect can invalidate them. Remove `Config/UserEngine.ini` before automated tests because it overrides test defaults. Quest 3 + buck validation is T-04 and remains `not-tested`.

## Spectator screen

With Quest 3 + Link active in `L_DynamicDrive`, the PC game window shows the participant's eye view at 4:3 on the left and the current car and variant names in an opaque panel on the right. The panel goes only to the PC spectator screen; it never appears inside the headset. It starts only when exactly one vehicle has a selected car. Both calibration levels use the engine's default spectator view. Without an active headset, the subsystem stays silent and stops trying after 30 s.

Set names in `ADvtCarBody::DisplayName` and `UDvtVariantComponent::DisplayName`. Empty names use `Car k` or `Variant k` (one-based). Cars without variants hide the entire variant group. Keep names short: **24 characters or fewer recommended**. Names wrap within the panel and use an ellipsis beyond three lines. Keyboard car and variant switches refresh the panel within 0.1 s at the default redraw rate.

To override defaults, add this section to `Config/DefaultGame.ini` and reopen the editor:

```ini
[/Script/DynamicVRTemplate.DvtSpectatorSubsystem]
EyeAspect=1.5
MinPanelWidth=0.4
RedrawsPerSecond=10
HeadingFontSize=16
CarFontSize=40
VariantFontSize=36
```

`EyeAspect` defaults to 4/3. `MinPanelWidth` defaults to 0.37 of window height; the eye shrinks proportionally if the window is too narrow. The panel follows the game window's client size, including moving between monitors. `BackgroundColor`, `TextColor`, `SecondaryTextColor`, and `LineColor` also accept config overrides as linear `(R=...,G=...,B=...,A=1)` values; defaults are converted from sRGB #131a26, #eef2f7, #9aa6b8, and #2e3a4e.

In Windows Display settings, extend the desktop to the spectator monitor, then move the PC game window onto that monitor. Quest 3 + Link validation is T-05 and remains `not-tested`: confirm the eye view is visible, the headset has no panel, switching updates names, and resizing preserves the layout.

## Operator window

Play a driving level such as `L_DynamicDrive` to open the separate **DynamicVRTemplate Operator** PC window. It shows the current car and variant, alignment state and reason, anchor discovery, and each hand's tracking state (`Tracked`, `Not tracked`, or `Hand tracking off`). The window opens for driving and static viewing and stays on the PC. Neither calibration level opens this window.

The editor Play toolbar's **Operator** button brings the window forward, restores it after minimizing, or reopens it after Alt+F4. Stop Play to close it. Its position and client size are remembered for the next Play in the same editor session. Resize the window and scroll to reach all panels.

| Button | Game window key |
|---|---|
| Previous / next car | PageUp / PageDown |
| Select a car from the list | No key; direct selection |
| Previous / next variant | [ / ] |
| Select a variant from the list | No key; direct selection |
| Reapply alignment | F9 |
| Drive / Park | Operator window only |
| Reset vehicle | Backspace |

Buttons call the same controller commands as these keys. Unavailable commands are disabled with a reason in the tooltip. Relative car and variant switches use separate 0.5 s cooldowns; list selections bypass the cooldown and start a new one. The current list selection is disabled and marked **Current**. **Reapply alignment** is the only primary button, and only when alignment needs checking and anchor discovery is idle. Long names and alignment reasons use an ellipsis; hover for the full text.

The window does not retain focus: after showing it or clicking a button, focus and activation return to the game window so wheel, pedal, and keyboard input can continue there. In Windows Display settings, **extend** the desktop across both monitors. Put the game/spectator window on the spectator monitor and this operator window on the operator monitor.

The **Sun** panel changes the directional light during Play only. **Elevation** is 0–90° above the horizon; **Azimuth** is the world direction toward the sun (0° = +X, 90° = +Y), independent of vehicle heading. Drag either slider or use the 1° minus/plus buttons; **Level default** restores the original light rotation. The first atmosphere sun at index 0 is used, falling back to the first directional light. Only a **Movable** light can be controlled: otherwise the panel shows **Sun light is not movable**, or **No sun in this level** when absent. Set your local map's light to Movable in the editor before Play. No angles are saved. Dragging updates the light immediately and releasing returns focus to the game; Quest 3 + Link + buck validation is **T-08, not-tested**.

Quest 3 + Link + buck validation is **T-06, not-tested**. First check that wheel and pedal input continues while clicking operator buttons. Then check shortcuts, alignment, hand states, minimize/restore, and the headset's lack of text.
