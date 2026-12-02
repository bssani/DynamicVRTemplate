# Launch UE 5.8 editor with the Meta XR Operator OpenXR API layer enabled.
# Env vars apply to this process tree only (no system-wide change).
# Layer installed by: npx -y metavr tools install xroperator
param(
    [string]$EngineDir = "C:\Program Files\Epic Games\UE_5.8",
    [string]$LayerDir
)

if (-not $LayerDir) {
    $root = Join-Path $env:APPDATA "metavr\tools\meta-xr-operator"
    $bundle = Get-ChildItem $root -Directory -Filter "meta-xr-operator-standalone-*" -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | Select-Object -First 1
    if (-not $bundle) { Write-Error "XR Operator not found under $root. Run: npx -y metavr tools install xroperator"; exit 1 }
    $LayerDir = Join-Path $bundle.FullName "windows"
}

$env:XR_API_LAYER_PATH = $LayerDir
$env:XR_ENABLE_API_LAYERS = "XR_APILAYER_METAX_operator"

$project = Join-Path (Split-Path $PSScriptRoot -Parent) "DynamicVRTemplate.uproject"
$editor = Join-Path $EngineDir "Engine\Binaries\Win64\UnrealEditor.exe"
Write-Host "XR_API_LAYER_PATH=$LayerDir"
Start-Process -FilePath $editor -ArgumentList "`"$project`""
