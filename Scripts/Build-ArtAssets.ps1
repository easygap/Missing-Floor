[CmdletBinding()]
param(
	[switch]$SourceOnly,
	[switch]$CodeOnly,
	[switch]$HudUiOnly,
	[switch]$ApartmentVisualOnly,
	[switch]$SurfaceResponseOnly,
	[switch]$PropResponseOnly,
	[switch]$RetailRealismOnly,
	[switch]$CorridorSignageOnly,
	[switch]$LabelSleeveOnly,
	[switch]$MissingFloorOnly
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'GeneratedArtifactCleanup.ps1')
. (Join-Path $PSScriptRoot 'Resolve-AsciiWorkspace.ps1')
$igArtifactScope = Enter-IGArtifactScope -ProjectRoot (Split-Path -Parent $PSScriptRoot) -Name 'Build-ArtAssets.ps1' -Parameters $PSBoundParameters
$igArtifactSucceeded = $false
try {

$projectRoot = Split-Path -Parent $PSScriptRoot
$projectFile = Join-Path $projectRoot 'IndieGame.uproject'
$resolver = Join-Path $PSScriptRoot 'Resolve-UnrealEditor.ps1'
# 엔진 경로를 뽑는 리졸버는 PowerShell 7로 돌리는 쪽이 낫다. 5.1은 기본
# 출력 인코딩이 시스템 ANSI 코드페이지라 한글 경로가 섞이면 깨질 수 있다.
# 다만 PS7이 없다고 아트 빌드 전체를 막을 이유는 없다. 리졸버가 돌려주는
# 것은 엔진 설치 경로뿐이고 거기에는 한글이 안 들어간다. PS7이 있으면 쓰고,
# 없으면 5.1로 내리되 출력 인코딩을 UTF-8로 고정해서 넘긴다.
$powerShellCore = Get-Command 'pwsh.exe' -ErrorAction SilentlyContinue
$usingPowerShellCore = $null -ne $powerShellCore
if ($usingPowerShellCore) {
	$resolverShell = $powerShellCore.Source
} else {
	$windowsPowerShell = Get-Command 'powershell.exe' -ErrorAction SilentlyContinue
	if ($null -eq $windowsPowerShell) {
		throw 'PowerShell을 찾을 수 없어 아트 빌드를 시작할 수 없습니다.'
	}
	$resolverShell = $windowsPowerShell.Source
	Write-Host 'ART_BUILD pwsh 없음 — Windows PowerShell로 리졸버 실행(UTF-8 고정)'
}

$modeCount = @(
	$SourceOnly.IsPresent,
	$CodeOnly.IsPresent,
	$HudUiOnly.IsPresent,
	$ApartmentVisualOnly.IsPresent,
	$SurfaceResponseOnly.IsPresent,
	$PropResponseOnly.IsPresent,
	$RetailRealismOnly.IsPresent,
	$CorridorSignageOnly.IsPresent,
	$LabelSleeveOnly.IsPresent,
	$MissingFloorOnly.IsPresent
) | Where-Object { $_ } | Measure-Object | Select-Object -ExpandProperty Count
if ($modeCount -gt 1) {
	throw 'SourceOnly, CodeOnly, HudUiOnly, ApartmentVisualOnly, SurfaceResponseOnly, PropResponseOnly, RetailRealismOnly, CorridorSignageOnly, LabelSleeveOnly, MissingFloorOnly는 동시에 사용할 수 없습니다.'
}

if (-not $CodeOnly -and -not $HudUiOnly -and
	-not $ApartmentVisualOnly -and -not $SurfaceResponseOnly -and
	-not $PropResponseOnly -and -not $RetailRealismOnly -and
	-not $CorridorSignageOnly -and -not $LabelSleeveOnly -and
	-not $MissingFloorOnly) {
	& (Join-Path $PSScriptRoot 'Prepare-AIArt.ps1')
	& (Join-Path $PSScriptRoot 'Create-RetailGraphics.ps1')

	$python = Get-Command python -ErrorAction Stop
	# 컨디셔닝은 PBR 파생보다 먼저 해야 한다. generate_ai_pbr_maps.py가 알베도에서
	# 탄젠트 노멀을 읽어 내는데, 알베도에 밝기 필드가 남아 있으면 가짜 지오메트리가
	# 느리게 부풀어서 어느 각도에서도 조명이 틀어진다. 나중에 빼는 건 이미 늦다.
	$tileConditioner = Join-Path $PSScriptRoot 'condition_ai_tiles.py'
	Write-Host 'ART_BUILD running condition_ai_tiles.py'
	& $python.Source $tileConditioner
	if ($LASTEXITCODE -ne 0) {
		throw "AI tile conditioning failed ($LASTEXITCODE)"
	}

	$pbrGenerator = Join-Path $PSScriptRoot 'generate_ai_pbr_maps.py'
	Write-Host 'ART_BUILD running generate_ai_pbr_maps.py'
	& $python.Source $pbrGenerator
	if ($LASTEXITCODE -ne 0) {
		throw "PBR source-map generation failed ($LASTEXITCODE)"
	}

	# 인쇄 아틀라스는 완성된 원본 아트로 패킹하므로, 컨디셔닝과 PBR 파생 뒤,
	# 에디터가 무엇이든 임포트하기 전에 돈다. create_textured_materials.py가 그 매니페스트를 읽어
	# 인쇄 머티리얼이 공유 페이지를 샘플할지 자기 텍스처를 쓸지 정한다.
	$atlasPacker = Join-Path $PSScriptRoot 'build_texture_atlas.py'
	Write-Host 'ART_BUILD running build_texture_atlas.py'
	& $python.Source $atlasPacker
	if ($LASTEXITCODE -ne 0) {
		throw "Print atlas packing failed ($LASTEXITCODE)"
	}
}

if ($MissingFloorOnly) {
	& (Join-Path $PSScriptRoot 'Prepare-AIArt.ps1') `
		-OnlySource @(
			'TextureMissingFloorDryPlaster',
			'SheetMissingFloorResidueMasks',
			'SheetMissingFloorDistantCharacters',
			'ListenerEntityFrontCutout',
			'SheetListenerEntityCrawlPhases',
			'FinalCavityFrontBlend_v1',
			'MokHansooFinalFrontBlend_v1',
			'TextureVillaStairCheckerPlatePaintedSteel_v2',
			'TextureRooftopUrethaneWaterproofing',
			'TextureApartmentEntranceDoorCharcoalSteel'
		)
	$python = Get-Command python -ErrorAction Stop
	# 여기에는 --force를 붙이지 않는다. Prepare-AIArt가 방금 원본 이미지에서 이 알베도들을 다시 썼으므로
	# 해시가 사이드카와 맞지 않고, 컨디셔너는 알아서 돈다. --force가 의미 있는 건
	# 이미 컨디셔닝된 파일뿐인데, 그건 바로 거부해야 하는 경우다.
	$tileConditioner = Join-Path $PSScriptRoot 'condition_ai_tiles.py'
	Write-Host 'ART_BUILD running missing-floor tile conditioning'
	& $python.Source $tileConditioner `
		--only T_MissingFloorSteelStair `
		--only T_RooftopWaterproofing `
		--only T_UnitDoorPaintedSteel
	if ($LASTEXITCODE -ne 0) {
		throw "AI tile conditioning failed ($LASTEXITCODE)"
	}

	$pbrGenerator = Join-Path $PSScriptRoot 'generate_ai_pbr_maps.py'
	Write-Host 'ART_BUILD running missing-floor PBR source-map generation'
	& $python.Source $pbrGenerator `
		--only T_MissingFloorDryPlaster `
		--only T_SpriteListenerFront `
		--only T_SpriteListenerCrawl0 `
		--only T_SpriteListenerCrawl1 `
		--only T_SpriteListenerCrawl2 `
		--only T_SpriteListenerCrawl3 `
		--only T_SpriteFinalCavity `
		--only T_SpriteMokFinalUpper `
		--only T_MissingFloorSteelStair `
		--only T_RooftopWaterproofing `
		--only T_UnitDoorPaintedSteel `
		--force
	if ($LASTEXITCODE -ne 0) {
		throw "Missing-floor PBR source-map generation failed ($LASTEXITCODE)"
	}
}

if ($HudUiOnly) {
	& (Join-Path $PSScriptRoot 'Prepare-AIArt.ps1') `
		-OnlySource @(
			'TextureAudioCalibrationWall_v1',
			'SheetFirstPersonKnockPhases_v2_RGBA'
		)
}

if ($ApartmentVisualOnly) {
	& (Join-Path $PSScriptRoot 'Prepare-AIArt.ps1') `
		-OnlySource @(
			'TextureApartmentWallpaperVintage',
			'MaskApartmentWallPatina'
		)
	$python = Get-Command python -ErrorAction Stop
	$pbrGenerator = Join-Path $PSScriptRoot 'generate_ai_pbr_maps.py'
	Write-Host 'ART_BUILD running apartment PBR source-map generation'
	# --only는 action="append"라서 stem마다 플래그가 따로 필요하다.
	& $python.Source $pbrGenerator `
		--only T_ApartmentWallpaperV2 `
		--force
	if ($LASTEXITCODE -ne 0) {
		throw "Apartment PBR source-map generation failed ($LASTEXITCODE)"
	}
}

if ($RetailRealismOnly) {
	& (Join-Path $PSScriptRoot 'Prepare-AIArt.ps1') `
		-OnlySource @('TextureKoreanVillaStucco_v1')
	$python = Get-Command python -ErrorAction Stop
	$pbrGenerator = Join-Path $PSScriptRoot 'generate_ai_pbr_maps.py'
	Write-Host 'ART_BUILD running Korean-villa PBR source-map generation'
	& $python.Source $pbrGenerator --only T_KoreanVillaStucco --force
	if ($LASTEXITCODE -ne 0) {
		throw "Retail-realism PBR source-map generation failed ($LASTEXITCODE)"
	}
}

if ($PropResponseOnly) {
	$python = Get-Command python -ErrorAction Stop
	$pbrGenerator = Join-Path $PSScriptRoot 'generate_ai_pbr_maps.py'
	Write-Host 'ART_BUILD running paper-fibre PBR source-map generation'
	& $python.Source $pbrGenerator `
		--only T_PaperClean_V2 `
		--force
	if ($LASTEXITCODE -ne 0) {
		throw "Paper-fibre PBR source-map generation failed ($LASTEXITCODE)"
	}
}

if ($SourceOnly) {
	& (Join-Path $PSScriptRoot 'Test-ArtAssetContract.ps1')
	if ($LASTEXITCODE -ne 0) {
		throw "Art source contract failed ($LASTEXITCODE)"
	}
	Write-Host 'ART_SOURCE_BUILD PASS no_unreal_process=true'
	$igArtifactSucceeded = $true
	return
}

if ($CorridorSignageOnly) {
	& (Join-Path $PSScriptRoot 'Create-SignTextures.ps1') -CorridorEntranceOnly
	# 갱신한 인쇄 원본을 공유 텍스처에 반영한 다음 엔진에서 읽는다.
	$python = Get-Command python -ErrorAction Stop
	& $python.Source (Join-Path $PSScriptRoot 'build_texture_atlas.py')
	if ($LASTEXITCODE -ne 0) {
		throw "복도 인쇄 텍스처 묶음을 만들지 못했습니다 ($LASTEXITCODE)."
	}
}

$editorOutput = @(
	if ($usingPowerShellCore) {
		& $resolverShell `
			-NoProfile `
			-File $resolver `
			-ProjectPath $projectFile `
			-Commandlet 2>&1
	} else {
		& $resolverShell `
			-NoProfile `
			-ExecutionPolicy Bypass `
			-Command "[Console]::OutputEncoding = [System.Text.Encoding]::UTF8; & '$resolver' -ProjectPath '$projectFile' -Commandlet" 2>&1
	}
)
if ($LASTEXITCODE -ne 0 -or $editorOutput.Count -eq 0) {
	throw 'Unreal Engine resolution failed. Source PNGs are ready, but UAsset generation did not run.'
}
$editorCommand = ([string]$editorOutput[-1]).Trim()
if (-not $editorCommand.EndsWith(
		'UnrealEditor-Cmd.exe',
		[StringComparison]::OrdinalIgnoreCase)) {
	throw "Headless art build requires UnrealEditor-Cmd.exe: $editorCommand"
}

$unrealProjectRoot = Resolve-IGAsciiWorkspace -ProjectRoot $projectRoot
Write-Host "ART_BUILD using workspace: $unrealProjectRoot"
$unrealProjectFile = Join-Path $unrealProjectRoot 'IndieGame.uproject'
$unrealScriptsRoot = Join-Path $unrealProjectRoot 'Scripts'

$win64Directory = Split-Path -Parent $editorCommand
$binariesDirectory = Split-Path -Parent $win64Directory
$engineDirectory = Split-Path -Parent $binariesDirectory
$buildScript = Join-Path $engineDirectory 'Build\BatchFiles\Build.bat'
if (-not (Test-Path -LiteralPath $buildScript -PathType Leaf)) {
	throw "Unreal Build.bat was not found: $buildScript"
}
Write-Host 'ART_BUILD compiling IndieGameEditor Win64 Development'
& $buildScript `
	IndieGameEditor `
	Win64 `
	Development `
	"-Project=$unrealProjectFile" `
	-WaitMutex `
	-NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) {
	throw "IndieGameEditor build failed ($LASTEXITCODE)"
}
$moduleBinary = Join-Path $unrealProjectRoot 'Binaries\Win64\UnrealEditor-IndieGame.dll'
if (-not (Test-Path -LiteralPath $moduleBinary -PathType Leaf)) {
	throw "IndieGameEditor build did not produce the runtime module: $moduleBinary"
}

# ASCII 경로도 원본과 같은 Binaries와 Content를 가리키므로 결과 회수가 필요 없다.

if ($CodeOnly) {
	Write-Host 'ART_CODE_BUILD PASS target=IndieGameEditor platform=Win64 configuration=Development'
	$igArtifactSucceeded = $true
	return
}

if ($HudUiOnly -or $ApartmentVisualOnly -or $SurfaceResponseOnly -or
	$PropResponseOnly -or $RetailRealismOnly -or
	$CorridorSignageOnly -or $LabelSleeveOnly -or
	$MissingFloorOnly) {
	$targetName = if ($HudUiOnly) {
		'HudUi'
	}
	elseif ($ApartmentVisualOnly) {
		'ApartmentVisual'
	}
	elseif ($SurfaceResponseOnly) {
		'SurfaceResponse'
	}
	elseif ($PropResponseOnly) {
		'PropResponse'
	}
	elseif ($RetailRealismOnly) {
		'RetailRealism'
	}
	elseif ($CorridorSignageOnly) {
		'CorridorSignage'
	}
	elseif ($LabelSleeveOnly) {
		'LabelSleeve'
	}
	else {
		'MissingFloor'
	}
	$targetEnvironment = if ($HudUiOnly) {
		'IG_HUD_UI_ONLY'
	}
	elseif ($ApartmentVisualOnly) {
		'IG_APARTMENT_VISUAL_ONLY'
	}
	elseif ($SurfaceResponseOnly) {
		'IG_SURFACE_RESPONSE_ONLY'
	}
	elseif ($PropResponseOnly) {
		'IG_PROP_RESPONSE_ONLY'
	}
	elseif ($RetailRealismOnly) {
		'IG_RETAIL_REALISM_ONLY'
	}
	elseif ($CorridorSignageOnly) {
		'IG_CORRIDOR_SIGNAGE_ONLY'
	}
	elseif ($LabelSleeveOnly) {
		'IG_LABEL_SLEEVE_ONLY'
	}
	else {
		'IG_MISSING_FLOOR_ONLY'
	}
	$targetSuccessPattern = if ($HudUiOnly) {
		'\[IndieGame\] Imported 11 textures'
	}
	elseif ($ApartmentVisualOnly) {
		'\[IndieGame\] Apartment visual material update complete'
	}
	elseif ($SurfaceResponseOnly) {
		'\[IndieGame\] Surface response material update complete: \d+ materials'
	}
	elseif ($PropResponseOnly) {
		'\[IndieGame\] Prop response material update complete: \d+ materials'
	}
	elseif ($RetailRealismOnly) {
		'\[IndieGame\] Retail realism material update complete: 5 materials'
	}
	elseif ($CorridorSignageOnly) {
		'\[IndieGame\] Corridor entrance signage material update complete'
	}
	elseif ($LabelSleeveOnly) {
		'\[MESHGEN\] complete: 1/1 meshes'
	}
	else {
		'\[IndieGame\] Missing-floor visual material update complete'
	}
	$targetRelativeAssets = if ($HudUiOnly) {
		@(
			'Content\Prototype\Textures\T_AudioCalibrationWall_D.uasset',
			'Content\Prototype\Textures\T_MissingFloorJournalPaper_D.uasset',
			'Content\Prototype\Textures\T_FPHandKnock0_D.uasset',
			'Content\Prototype\Textures\T_FPHandKnock1_D.uasset',
			'Content\Prototype\Textures\T_FPHandKnock2_D.uasset',
			'Content\Prototype\Textures\T_FPHandKnock3_D.uasset'
		)
	}
	elseif ($ApartmentVisualOnly) {
		@(
			'Content\Prototype\Textures\T_ApartmentWallpaperV2_D.uasset',
			'Content\Prototype\Textures\T_ApartmentWallpaperV2_N.uasset',
			'Content\Prototype\Textures\T_ApartmentWallpaperV2_R.uasset',
			'Content\Prototype\Textures\T_ApartmentWallpaperV2_A.uasset',
			'Content\Prototype\Textures\T_ApartmentWallPatina_M.uasset',
			'Content\Prototype\Materials\M_Wallpaper_X.uasset',
			'Content\Prototype\Materials\M_Wallpaper_Y.uasset',
			'Content\Prototype\Materials\M_WallpaperCeil.uasset',
			'Content\Prototype\Materials\M_ApartmentWallPatina.uasset',
			'Content\Prototype\Materials\M_CorridorCasterScuff.uasset'
		)
	}
	elseif ($SurfaceResponseOnly) {
		@(
			'M_Jangpan',
			'M_Wallpaper_X',
			'M_Wallpaper_Y',
			'M_WallpaperCeil',
			'M_WoodFurnitureUV',
			'M_BeddingUV',
			'M_VillaStucco_X',
			'M_VillaStucco_Y',
			'M_Concrete_XY',
			'M_Concrete_X',
			'M_Shutter_X',
			'M_ConcreteDark_X',
			'M_ConcreteDark_XY',
			'M_StoreTileWorld',
			'M_StoreCeilWorld',
			'M_StoreWall_X',
			'M_StoreWall_Y',
			'M_MetalUV',
			'M_ShelfSteelUV',
			'M_Stucco_X',
			'M_Stucco_Y',
			'M_StuccoCeil',
			'M_StuccoDado_X',
			'M_GraniteTile_XY',
			'M_CounterStoneUV',
			'M_StainlessUV',
			'M_SteelDoorUV',
			'M_KitchenGlossUV',
			'M_MissingFloorPlaster_X',
			'M_MissingFloorPlaster_Y',
			'M_MissingFloorPlaster_XY'
		) | ForEach-Object {
			"Content\Prototype\Materials\$_.uasset"
		}
	}
	elseif ($PropResponseOnly) {
		@(
			'Content\Prototype\Textures\T_PaperClean_V2_N.uasset',
			'Content\Prototype\Textures\T_PaperClean_V2_R.uasset',
			'Content\Prototype\Textures\T_PaperClean_V2_A.uasset',
			'Content\Prototype\Materials\M_PaperClean.uasset',
			'Content\Prototype\Materials\M_PaperOld.uasset',
			'Content\Prototype\Materials\M_LabelWater.uasset',
			'Content\Prototype\Materials\M_LabelGreenTea.uasset',
			'Content\Prototype\Materials\M_LabelBarley.uasset',
			'Content\Prototype\Materials\M_LabelSoda.uasset',
			'Content\Prototype\Materials\M_Glass.uasset',
			'Content\Prototype\Materials\M_BottleGreen.uasset',
			'Content\Prototype\Materials\M_BottleBrown.uasset',
			'Content\Prototype\Materials\M_FridgeBody.uasset',
			'Content\Prototype\Materials\M_FridgeInterior.uasset',
			'Content\Prototype\Materials\M_PlasticDark.uasset',
			'Content\Prototype\Materials\M_TrashBag.uasset',
			'Content\Prototype\Materials\M_MetalFrame.uasset',
			'Content\Prototype\Materials\M_CarrierBagFilm.uasset',
			'Content\Prototype\Materials\M_AsphaltWorld.uasset'
		)
	}
	elseif ($RetailRealismOnly) {
		@(
			'Content\Prototype\Textures\T_KoreanVillaStucco_D.uasset',
			'Content\Prototype\Textures\T_KoreanVillaStucco_N.uasset',
			'Content\Prototype\Textures\T_KoreanVillaStucco_R.uasset',
			'Content\Prototype\Textures\T_KoreanVillaStucco_A.uasset',
			'Content\Prototype\Materials\M_VillaStucco_X.uasset',
			'Content\Prototype\Materials\M_VillaStucco_Y.uasset',
			'Content\Prototype\Materials\M_StainlessUV.uasset',
			'Content\Prototype\Materials\M_SteelDoorUV.uasset'
		)
	}
	elseif ($CorridorSignageOnly) {
		@(
			'Content\Meshes\SM_CaptureMercyNote.uasset',
			'Content\Prototype\Textures\T_PrintAtlas1_D.uasset',
			'Content\Prototype\Textures\T_PrintAtlas0_D.uasset',
			'Content\Prototype\Materials\M_CaptureMercyNote.uasset',
			'Content\Prototype\Materials\M_MercyNoteUnderDoor.uasset',
			'Content\Prototype\Materials\M_SignAux5MonitorOnly.uasset',
			'Content\Prototype\Materials\M_CctvChannelFive.uasset',
			'Content\Prototype\Materials\M_Plate402.uasset'
		)
	}
	elseif ($LabelSleeveOnly) {
		@(
			'Content\Meshes\SM_LabelSleeve.uasset'
		)
	}
	else {
		@(
			'Content\Meshes\SM_ListenerEntityCrawl.uasset',
			'Content\Meshes\SM_FinalCavityClothingShell.uasset',
			'Content\Meshes\SM_FinalCavityBoneInsert.uasset',
			'Content\Meshes\SM_FinalCavityTarp.uasset',
			'Content\Meshes\SM_FinalCavityBrokenCaster.uasset',
			'Content\Meshes\SM_MokHansooWorkwear.uasset',
			'Content\Meshes\SM_MokHansooHeadHands.uasset',
			'Content\Meshes\SM_MokHansooGypsumBoard.uasset',
			'Content\Meshes\SM_TuningHammer.uasset',
			'Content\Meshes\SM_TunerToolCart.uasset',
			'Content\Meshes\SM_ComplaintLedger.uasset',
			'Content\Meshes\SM_CalendarJournal.uasset',
			# 발소리 표면 셋, 현관문 강판, 판독면 둘. e901de5가 레시피와
			# 호출부만 넣고 이 목록을 놓쳐 한 번도 회수되지 않았다.
			'Content\Prototype\Textures\T_MissingFloorSteelStair_D.uasset',
			'Content\Prototype\Textures\T_MissingFloorSteelStair_N.uasset',
			'Content\Prototype\Textures\T_MissingFloorSteelStair_R.uasset',
			'Content\Prototype\Textures\T_MissingFloorSteelStair_A.uasset',
			'Content\Prototype\Textures\T_RooftopWaterproofing_D.uasset',
			'Content\Prototype\Textures\T_RooftopWaterproofing_N.uasset',
			'Content\Prototype\Textures\T_RooftopWaterproofing_R.uasset',
			'Content\Prototype\Textures\T_RooftopWaterproofing_A.uasset',
			'Content\Prototype\Textures\T_UnitDoorPaintedSteel_D.uasset',
			'Content\Prototype\Textures\T_UnitDoorPaintedSteel_N.uasset',
			'Content\Prototype\Textures\T_UnitDoorPaintedSteel_R.uasset',
			'Content\Prototype\Textures\T_UnitDoorPaintedSteel_A.uasset',
			'Content\Prototype\Materials\M_MissingFloorSteelStair.uasset',
			'Content\Prototype\Materials\M_RooftopWaterproofing_XY.uasset',
			'Content\Prototype\Materials\M_UnitDoorPaintedSteel.uasset',
			'Content\Prototype\Textures\T_MissingFloorDryPlaster_D.uasset',
			'Content\Prototype\Textures\T_MissingFloorDryPlaster_N.uasset',
			'Content\Prototype\Textures\T_MissingFloorDryPlaster_R.uasset',
			'Content\Prototype\Textures\T_MissingFloorDryPlaster_A.uasset',
			'Content\Prototype\Textures\T_MissingFloorHandprints_M.uasset',
			'Content\Prototype\Textures\T_MissingFloorDragTrails_M.uasset',
			'Content\Prototype\Textures\T_MissingFloorDustJoint_M.uasset',
			'Content\Prototype\Textures\T_MissingFloorCavityScratches_M.uasset',
			'Content\Prototype\Textures\T_SpriteSeo_D.uasset',
			'Content\Prototype\Textures\T_SpriteMok_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerFront_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerFront_N.uasset',
			'Content\Prototype\Textures\T_SpriteListenerFront_R.uasset',
			'Content\Prototype\Textures\T_SpriteListenerFront_A.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl0_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl0_N.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl0_R.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl0_A.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl1_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl1_N.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl1_R.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl1_A.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl2_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl2_N.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl2_R.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl2_A.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl3_D.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl3_N.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl3_R.uasset',
			'Content\Prototype\Textures\T_SpriteListenerCrawl3_A.uasset',
			'Content\Prototype\Textures\T_SpriteFinalCavity_D.uasset',
			'Content\Prototype\Textures\T_SpriteFinalCavity_N.uasset',
			'Content\Prototype\Textures\T_SpriteFinalCavity_R.uasset',
			'Content\Prototype\Textures\T_SpriteFinalCavity_A.uasset',
			'Content\Prototype\Textures\T_SpriteMokFinalUpper_D.uasset',
			'Content\Prototype\Textures\T_SpriteMokFinalUpper_N.uasset',
			'Content\Prototype\Textures\T_SpriteMokFinalUpper_R.uasset',
			'Content\Prototype\Textures\T_SpriteMokFinalUpper_A.uasset',
			'Content\Prototype\Materials\M_MissingFloorListenerPlasterUV.uasset',
			'Content\Prototype\Materials\M_MissingFloorPlaster_X.uasset',
			'Content\Prototype\Materials\M_MissingFloorPlaster_Y.uasset',
			'Content\Prototype\Materials\M_MissingFloorPlaster_XY.uasset',
			'Content\Prototype\Materials\M_MissingFloorHandprints.uasset',
			'Content\Prototype\Materials\M_MissingFloorDragTrails.uasset',
			'Content\Prototype\Materials\M_MissingFloorDustJoint.uasset',
			'Content\Prototype\Materials\M_MissingFloorCavityScratches.uasset',
			'Content\Prototype\Materials\M_SpriteSeo.uasset',
			'Content\Prototype\Materials\M_SpriteMok.uasset',
			'Content\Prototype\Materials\M_SpriteListenerFront.uasset',
			'Content\Prototype\Materials\M_SpriteListenerCrawl0.uasset',
			'Content\Prototype\Materials\M_SpriteListenerCrawl1.uasset',
			'Content\Prototype\Materials\M_SpriteListenerCrawl2.uasset',
			'Content\Prototype\Materials\M_SpriteListenerCrawl3.uasset',
			'Content\Prototype\Materials\M_SpriteFinalCavity.uasset',
			'Content\Prototype\Materials\M_SpriteMokFinalUpper.uasset'
		)
	}
	$targetedStages = if ($HudUiOnly) {
		@(
			@{
				Script = 'generate_surface_textures.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			}
		)
	}
	elseif ($ApartmentVisualOnly) {
		@(
			@{
				Script = 'generate_surface_textures.py'
				SuccessPattern = '\[IndieGame\] Imported 5 textures'
				TargetEnvironment = $true
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $true
			}
		)
	}
	elseif ($SurfaceResponseOnly) {
		@(
			# 사진 텍스처(T_Photo_*)가 먼저 있어야 재질이 그것을 고른다. 지금까지는
			# 손으로 한 번 넣고 잊는 단계였다.
			@{
				Script = 'import_photo_textures.py'
				SuccessPattern = '\[IndieGame\] Imported \d+ photo textures'
				TargetEnvironment = $false
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	elseif ($PropResponseOnly) {
		@(
			@{
				Script = 'generate_surface_textures.py'
				SuccessPattern = '\[IndieGame\] Imported 3 textures'
				TargetEnvironment = $true
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	elseif ($RetailRealismOnly) {
		@(
			@{
				Script = 'generate_surface_textures.py'
				SuccessPattern = '\[IndieGame\] Imported 4 textures'
				TargetEnvironment = $true
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	elseif ($CorridorSignageOnly) {
		@(
			@{
				Script = 'generate_meshes.py'
				SuccessPattern = '\[MESHGEN\] complete: 1/1 meshes'
				TargetEnvironment = $true
			},
			@{
				Script = 'import_texture_atlas.py'
				SuccessPattern = 'PRINT_ATLAS_IMPORT PASS'
				TargetEnvironment = $false
			},
			@{
				Script = 'generate_surface_textures.py'
				SuccessPattern = '\[IndieGame\] Imported \d+ textures'
				TargetEnvironment = $true
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	elseif ($LabelSleeveOnly) {
		@(
			@{
				# 인쇄면만 바뀐다. 재질과 텍스처는 그대로이므로 메시만 다시 굽고
				# uasset 감사로 LOD 계약이 유지되는지 확인한다.
				Script = 'generate_meshes.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	else {
		@(
			@{
				Script = 'generate_meshes.py'
				SuccessPattern = '\[MESHGEN\] complete: 12/12 meshes'
				TargetEnvironment = $true
			},
			@{
				# 38 + 12: 인물·흔적 38장에 발소리 표면 둘과 문짝의 D/N/R/A.
				Script = 'generate_surface_textures.py'
				SuccessPattern = '\[IndieGame\] Imported 50 textures'
				TargetEnvironment = $true
			},
			@{
				Script = 'create_textured_materials.py'
				SuccessPattern = $targetSuccessPattern
				TargetEnvironment = $true
			},
			@{
				Script = 'validate_baked_art_assets.py'
				SuccessPattern = 'ART_UASSET_AUDIT PASS'
				TargetEnvironment = $false
			}
		)
	}
	$logRoot = Join-Path $unrealProjectRoot 'Saved\Logs'
	New-Item -ItemType Directory -Force -Path $logRoot | Out-Null
	$previousTargetMode = [Environment]::GetEnvironmentVariable(
		$targetEnvironment,
		'Process')
	try {
		foreach ($stage in $targetedStages) {
			if ([bool]$stage.TargetEnvironment) {
				[Environment]::SetEnvironmentVariable(
					$targetEnvironment,
					'1',
					'Process')
			}
			else {
				[Environment]::SetEnvironmentVariable(
					$targetEnvironment,
					$null,
					'Process')
			}
			$stageName = [string]$stage.Script
			$scriptPath = Join-Path $unrealScriptsRoot $stageName
			$logName = 'ArtBuild_{0}_{1}_{2}.log' -f $targetName, (
				[IO.Path]::GetFileNameWithoutExtension($stageName)),
				(Get-Date -Format 'yyyyMMdd_HHmmss_fff')
			$logPath = Join-Path $logRoot $logName
			Write-Host "ART_BUILD running targeted $stageName"
			& $editorCommand `
				$unrealProjectFile `
				-unattended `
				-nop4 `
				-nosplash `
				-nullrhi `
				-nosound `
				-RenderOffscreen `
				-stdout `
				-FullStdOutLogOutput `
				"-abslog=$logPath" `
				"-ExecutePythonScript=$scriptPath"
			$editorExit = $LASTEXITCODE
			$success = Select-String `
				-LiteralPath $logPath `
				-Pattern ([string]$stage.SuccessPattern) `
				-ErrorAction SilentlyContinue |
				Select-Object -Last 1
			if ($editorExit -ne 0 -or -not $success) {
				throw "Targeted $targetName stage failed ($editorExit): $stageName"
			}
		}
	}
	finally {
		[Environment]::SetEnvironmentVariable(
			$targetEnvironment,
			$previousTargetMode,
			'Process')
	}
	# 생성하기로 한 에셋이 같은 작업 폴더에 실제로 생겼는지 확인한다.
	$undeliveredAssets = @($targetRelativeAssets | Where-Object {
		-not (Test-Path -LiteralPath (Join-Path $projectRoot $_) -PathType Leaf)
	})
	if ($undeliveredAssets.Count -gt 0) {
		throw ("Targeted $targetName pass delivered no file for " +
			"$($undeliveredAssets.Count) contracted asset(s): " +
			($undeliveredAssets -join ', '))
	}
	$targetAudit = if ($HudUiOnly) { 0 } else { 1 }
	Write-Host "ART_TARGETED_BUILD PASS target=$targetName assets=$(@($targetRelativeAssets).Count) uasset_audit=$targetAudit no_visible_window=true"
	$igArtifactSucceeded = $true
	return
}

$pythonStages = @(
	@{
		Script = 'generate_meshes.py'
		SuccessPattern = '\[MESHGEN\] complete: \d+/\d+ meshes'
	},
	@{
		Script = 'import_texture_atlas.py'
		SuccessPattern = 'PRINT_ATLAS_IMPORT PASS'
	},
	@{
		Script = 'generate_surface_textures.py'
		SuccessPattern = '\[IndieGame\] Imported \d+ textures'
	},
	@{
		Script = 'create_textured_materials.py'
		SuccessPattern = '\[IndieGame\] Textured material pass complete: \d+ materials'
	},
	@{
		Script = 'apply_photo_prop_lods.py'
		SuccessPattern = 'PHOTO_PROP_LOD_BUILD PASS'
	},
	@{
		Script = 'build_overcast_sky.py'
		SuccessPattern = 'OVERCAST_SKY PASS'
	},
	@{
		Script = 'validate_baked_art_assets.py'
		SuccessPattern = 'ART_UASSET_AUDIT PASS'
	},
	# 메시가 다시 구워졌으면 바운드도 다시 뽑는다. audit_director_props가
	# 소품이 책상을 뚫는지 볼 때 쓰는 값이고, 손으로 갱신하게 두면 메시만
	# 바뀌고 바운드는 옛날 것이 남아 감사가 조용히 틀린 답을 낸다.
	@{
		Script = 'export_mesh_bounds.py'
		SuccessPattern = '\[MESHBOUNDS\] exported \d+ mesh\(es\)'
	}
)
$logRoot = Join-Path $unrealProjectRoot 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $logRoot | Out-Null
foreach ($stage in $pythonStages) {
	$stageName = [string]$stage.Script
	$scriptPath = Join-Path $unrealScriptsRoot $stageName
	$logName = 'ArtBuild_{0}_{1}.log' -f (
		[IO.Path]::GetFileNameWithoutExtension($stageName)),
		(Get-Date -Format 'yyyyMMdd_HHmmss_fff')
	$logPath = Join-Path $logRoot $logName
	Write-Host "ART_BUILD running $stageName"
	& $editorCommand `
		$unrealProjectFile `
		-unattended `
		-nop4 `
		-nosplash `
		-nullrhi `
		-nosound `
		-RenderOffscreen `
		-stdout `
		-FullStdOutLogOutput `
		"-abslog=$logPath" `
		"-ExecutePythonScript=$scriptPath"
	$editorExit = $LASTEXITCODE
	$success = Select-String `
		-LiteralPath $logPath `
		-Pattern ([string]$stage.SuccessPattern) `
		-ErrorAction SilentlyContinue |
		Select-Object -Last 1
	if ($editorExit -ne 0 -or -not $success) {
		$errorLines = @(
			Select-String `
				-LiteralPath $logPath `
				-Pattern 'LogPython: Error|RuntimeError|Traceback' `
				-ErrorAction SilentlyContinue |
			Select-Object -Last 20 |
			ForEach-Object { $_.Line }
		)
		if ($errorLines.Count -gt 0) {
			Write-Warning ($errorLines -join [Environment]::NewLine)
		}
		throw "Art build stage failed ($editorExit): $stageName"
	}
}


$requiredAssets = @(
	'Content\Prototype\Materials\M_OvercastSky.uasset',
	'Content\Meshes\SM_CrackedPhone.uasset',
	'Content\Meshes\SM_LabelSleeve.uasset',
	'Content\Meshes\SM_StickyNote76mm.uasset',
	'Content\Meshes\SM_AlleyCatRun.uasset',
	'Content\Meshes\SM_ListenerEntityCrawl.uasset',
	'Content\Meshes\SM_FinalCavityClothingShell.uasset',
	'Content\Meshes\SM_FinalCavityBoneInsert.uasset',
	'Content\Meshes\SM_FinalCavityTarp.uasset',
	'Content\Meshes\SM_FinalCavityBrokenCaster.uasset',
	'Content\Meshes\SM_MokHansooWorkwear.uasset',
	'Content\Meshes\SM_MokHansooHeadHands.uasset',
	'Content\Meshes\SM_MokHansooGypsumBoard.uasset',
	'Content\Meshes\SM_TuningHammer.uasset',
	'Content\Meshes\SM_TunerToolCart.uasset',
	'Content\Meshes\SM_ComplaintLedger.uasset',
	'Content\Meshes\SM_CalendarJournal.uasset',
	'Content\Meshes\SM_P3ValveWheelLarge.uasset',
	'Content\Meshes\SM_P3ValveWheelSmall.uasset',
	'Content\Prototype\Textures\T_CarrierBagFilm_D.uasset',
	'Content\Prototype\Textures\T_AlleyCatTabby_D.uasset',
	'Content\Prototype\Textures\T_P3CabinetPaintedSteel_D.uasset',
	'Content\Prototype\Textures\T_MissingFloorJournalPaper_D.uasset',
	'Content\Prototype\Textures\T_MovingBoxCardboard_D.uasset',
	'Content\Prototype\Textures\T_MovingBoxCardboard_N.uasset',
	'Content\Prototype\Textures\T_MovingBoxCardboard_R.uasset',
	'Content\Prototype\Textures\T_MovingBoxCardboard_A.uasset',
	'Content\Prototype\Materials\M_MovingBoxCardboardUV.uasset',
	'Content\Prototype\Textures\T_MissingFloorDryPlaster_D.uasset',
	'Content\Prototype\Textures\T_KoreanVillaStucco_D.uasset',
	'Content\Prototype\Textures\T_KoreanVillaStucco_N.uasset',
	'Content\Prototype\Textures\T_KoreanVillaStucco_R.uasset',
	'Content\Prototype\Textures\T_KoreanVillaStucco_A.uasset',
	'Content\Prototype\Textures\T_MissingFloorDryPlaster_N.uasset',
	'Content\Prototype\Textures\T_MissingFloorDryPlaster_R.uasset',
	'Content\Prototype\Textures\T_MissingFloorDryPlaster_A.uasset',
	'Content\Prototype\Textures\T_MissingFloorHandprints_M.uasset',
	'Content\Prototype\Textures\T_MissingFloorDragTrails_M.uasset',
	'Content\Prototype\Textures\T_MissingFloorDustJoint_M.uasset',
	'Content\Prototype\Textures\T_MissingFloorCavityScratches_M.uasset',
	'Content\Prototype\Textures\T_SpriteSeo_D.uasset',
	'Content\Prototype\Textures\T_SpriteMok_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerFront_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerFront_N.uasset',
	'Content\Prototype\Textures\T_SpriteListenerFront_R.uasset',
	'Content\Prototype\Textures\T_SpriteListenerFront_A.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl0_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl0_N.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl0_R.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl0_A.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl1_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl1_N.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl1_R.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl1_A.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl2_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl2_N.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl2_R.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl2_A.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl3_D.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl3_N.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl3_R.uasset',
	'Content\Prototype\Textures\T_SpriteListenerCrawl3_A.uasset',
	'Content\Prototype\Textures\T_SpriteFinalCavity_D.uasset',
	'Content\Prototype\Textures\T_SpriteFinalCavity_N.uasset',
	'Content\Prototype\Textures\T_SpriteFinalCavity_R.uasset',
	'Content\Prototype\Textures\T_SpriteFinalCavity_A.uasset',
	'Content\Prototype\Textures\T_SpriteMokFinalUpper_D.uasset',
	'Content\Prototype\Textures\T_SpriteMokFinalUpper_N.uasset',
	'Content\Prototype\Textures\T_SpriteMokFinalUpper_R.uasset',
	'Content\Prototype\Textures\T_SpriteMokFinalUpper_A.uasset',
	'Content\Prototype\Textures\T_AlleyCatTabby_N.uasset',
	'Content\Prototype\Textures\T_AlleyCatTabby_R.uasset',
	'Content\Prototype\Textures\T_AlleyCatTabby_A.uasset',
	'Content\Prototype\Textures\T_P3CabinetPaintedSteel_N.uasset',
	'Content\Prototype\Textures\T_P3CabinetPaintedSteel_R.uasset',
	'Content\Prototype\Textures\T_P3CabinetPaintedSteel_A.uasset',
	'Content\Prototype\Textures\T_P3CabinetPaintedSteel_W.uasset',
	'Content\Prototype\Textures\T_CarrierBagFilm_N.uasset',
	'Content\Prototype\Textures\T_CarrierBagFilm_R.uasset',
	'Content\Prototype\Textures\T_CarrierBagFilm_A.uasset',
	'Content\Prototype\Materials\M_CarrierBagFilm.uasset',
	'Content\Prototype\Materials\M_AlleyCatTabbyUV.uasset',
	'Content\Prototype\Materials\M_P3CabinetMetalUV.uasset',
	'Content\Prototype\Materials\M_MissingFloorListenerPlasterUV.uasset',
	'Content\Prototype\Materials\M_MissingFloorPlaster_X.uasset',
	'Content\Prototype\Materials\M_MissingFloorPlaster_Y.uasset',
	'Content\Prototype\Materials\M_MissingFloorPlaster_XY.uasset',
	'Content\Prototype\Materials\M_VillaStucco_X.uasset',
	'Content\Prototype\Materials\M_VillaStucco_Y.uasset',
	'Content\Prototype\Materials\M_MissingFloorHandprints.uasset',
	'Content\Prototype\Materials\M_MissingFloorDragTrails.uasset',
	'Content\Prototype\Materials\M_MissingFloorDustJoint.uasset',
	'Content\Prototype\Materials\M_MissingFloorCavityScratches.uasset',
	'Content\Prototype\Materials\M_SpriteSeo.uasset',
	'Content\Prototype\Materials\M_SpriteMok.uasset',
	'Content\Prototype\Materials\M_SpriteListenerFront.uasset',
	'Content\Prototype\Materials\M_SpriteListenerCrawl0.uasset',
	'Content\Prototype\Materials\M_SpriteListenerCrawl1.uasset',
	'Content\Prototype\Materials\M_SpriteListenerCrawl2.uasset',
	'Content\Prototype\Materials\M_SpriteListenerCrawl3.uasset',
	'Content\Prototype\Materials\M_SpriteFinalCavity.uasset',
	'Content\Prototype\Materials\M_SpriteMokFinalUpper.uasset',
	'Content\Prototype\Textures\T_PrintAtlas0_D.uasset',
	'Content\Prototype\Textures\T_PrintAtlas2_D.uasset',
	'Content\Prototype\Materials\M_NoteFridge.uasset',
	'Content\Prototype\Materials\M_LabelWater.uasset'
)
$missing = @(
	$requiredAssets |
		Where-Object {
			-not (Test-Path -LiteralPath (Join-Path $projectRoot $_) -PathType Leaf)
		}
)
if ($missing.Count -gt 0) {
	throw ('Art build finished but required assets are missing: ' + ($missing -join ', '))
}

# 설비 원본과 게임에서 구운 CCTV 화면도 전체 아트 빌드에 포함한다.
& (Join-Path $PSScriptRoot 'Build-UtilityMaterials.ps1')

# 에셋이 있다고 해서 출시되는 건 아니다. 다시 만든 인쇄 머티리얼은 이제 아틀라스 페이지를 읽으므로,
# 그것이 대체한 텍스처는 쿠크의 참조 그래프에서 빠졌어야 한다. 아직 닿는 게 있다면
# 머티리얼 단계가 반영되지 않은 것이고, 아틀라스는 쓸데없이 페이지만 차지한 셈이다.
#
# 재사용하지 않고 여기서 따로 찾는다. $python은 실행한 모드 분기 안에서 정해지는데,
# 그 분기를 전부 건너뛰는 모드에서는 이 감사가 아니라 strict-mode 크래시가 되기 때문이다.
$auditPython = Get-Command 'python' -ErrorAction SilentlyContinue
if (-not $auditPython) {
	$auditPython = Get-Command 'python3' -ErrorAction SilentlyContinue
}
if (-not $auditPython) {
	throw 'python was not found; cannot audit what the cook will contain.'
}
& $auditPython.Source (Join-Path $PSScriptRoot 'check_cook_references.py') `
	--check --require-atlas-dropped
if ($LASTEXITCODE -ne 0) {
	throw "Cook reference audit failed after the art build ($LASTEXITCODE)"
}

Write-Host 'ART_BUILD PASS uasset_audit=1 cook_audit=1'

$igArtifactSucceeded = $true
}
finally {
    Complete-IGArtifactScope -Scope $igArtifactScope -Succeeded $igArtifactSucceeded
}
