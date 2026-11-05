# Turns raw ImageGen artwork into the exact texture sheets the prologue needs.
#
# ImageGen은 비율을 제멋대로 내놓는다(대개 정사각형에 가깝고 실제 라벨은 배경 위에 떠 있다). 게임에는 지오메트리에 감기는 2의 거듭제곱 시트가
# 필요하고, 병 라벨은 둘레×높이 비율이어야 슬리브에 감을 때 비틀리지 않는다.
#
# 그래서 항목마다 원본에서 잘라낼 영역(원본 대비 비율)과 최종 픽셀 크기를 적는다. 비율로 적으면 ImageGen 출력 해상도가 바뀌어도 그대로 쓸 수 있다.
# 결과는 System.Drawing으로 만든 텍스처와 같은 Content/SourceArt에 놓이고, generate_surface_textures.py는 어느
# 도구가 만든 파일인지 가리지 않고 폴더를 통째로 가져간다.

[CmdletBinding()]
param(
    [string[]]$OnlySource = @()
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$projectRoot = Split-Path -Parent $PSScriptRoot
$aiDir = Join-Path $projectRoot 'Content\SourceArt\AI'
$outDir = Join-Path $projectRoot 'Content\SourceArt'

# 원본 이름 -> 잘라낼 사각형(left, top, width, height, 0..1 비율)과 목표 텍스처 크기. CropTight는 ImageGen이 '평면
# 배치' 디자인 둘레에 두르는 단색 테두리를 잘라 내서 라벨이 시트 끝까지 차게 한다. 패치는 자른 뒤에 최종 시트 픽셀 좌표로 적용한다.
# ImageGen은 큰 한글 제목은 깨끗이 그리지만 작은 글씨는 지어내고, 지어낸 브랜드명은 화면에서 아무리 작아도 상표 위험이 있다. 그래서 제품명이 나오는
# 본문 블록은 전부 지우고 우리가 만든 가상 문구로 다시 쓴다. 그림은 AI가 그렸고 글은 우리 것이다.
$patchesWater = @(
    @{ Rect = @(4, 0, 176, 84); Fill = '#FFFFFF'
       Lines = @('새벽샘물은 이 동네 지하 200 m,', '아무도 손대지 않은 물길에서', '밤사이 길어 올린 물입니다.')
       FontSize = 12; Color = '#1F3A66'; LineHeight = 17 }
    @{ Rect = @(921, 163, 96, 36); Fill = '#FFFFFF'
       Lines = @('(주)새벽샘물'); FontSize = 12; Color = '#1F3A66'; LineHeight = 16 }
    @{ Rect = @(921, 213, 96, 36); Fill = '#FFFFFF'
       Lines = @('(주)새벽샘물'); FontSize = 12; Color = '#1F3A66'; LineHeight = 16 }
    @{ Rect = @(852, 0, 172, 14); Fill = '#FFFFFF'
       Lines = @(); FontSize = 12; Color = '#1F3A66'; LineHeight = 16 }
)

$plan = @(
    # 격자 시트: 한 번 생성에 디자인 넷이나 여섯을 담는다. 한 장에 5분 걸리는 도구로 텍스처 스무 장을 뽑으려면 이 방법뿐이다. 셀마다 같은 자르기 로직으로
    # 따로 오린다.
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignLaundry_D.png'
        Crop = @(0.019, 0.011, 0.965, 0.148); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignHair_D.png'
        Crop = @(0.019, 0.174, 0.965, 0.152); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignHof_D.png'
        Crop = @(0.019, 0.343, 0.965, 0.153); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignSuper_D.png'
        Crop = @(0.019, 0.512, 0.965, 0.153); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignPC_D.png'
        Crop = @(0.019, 0.683, 0.965, 0.152); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetSigns'; Target = 'T_SignKaraoke_D.png'
        Crop = @(0.019, 0.851, 0.965, 0.148); Size = @(512, 128)
    }
    [pscustomobject]@{
        Source = 'SheetPosters'; Target = 'T_PosterSale_D.png'
        Crop = @(0.082, 0.022, 0.386, 0.478); Size = @(512, 704)
    }
    # 빈 낡은 종이: 읽을 수 있는 쪽지가 전부 이 위에 인쇄된다. 한글 문구는 HUD가 실행 중에 위에 그리고, 미리 굽지 않는다.
    [pscustomobject]@{
        Source = 'SheetPaperNotes_v2'; Target = 'T_PaperClean_V2_D.png'
        Crop = @(0.091, 0.023, 0.318, 0.453); Size = @(512, 724)
    }
    [pscustomobject]@{
        Source = 'SheetPaperNotes_v2'; Target = 'T_PaperOld_V2_D.png'
        Crop = @(0.588, 0.522, 0.323, 0.453); Size = @(512, 724)
    }
    # 환경 오버레이는 단색 크로마 배경 위에 온다. ChromaAlpha는 키 색이 확실한 픽셀만 지워서, 녹과 습기 갈색이 뭉뚱그려진 회색 때로 날아가지 않게
    # 한다.
    [pscustomobject]@{
        Source = 'SheetHorrorSurfaceBlends'; Target = 'T_DecalDampWallpaper_D.png'
        Crop = @(0.000, 0.000, 0.500, 0.500); Size = @(512, 512)
        Mode = 'ChromaAlpha'
    }
    # ImageGen이 뽑은 머티리얼 스캔을 단독으로 쓴다. 일부러 일반 컬러 텍스처로 두었다. 거칠기와 투과는 UE 머티리얼 그래프에서 따로 만들기 때문에,
    # 하이라이트가 구워져 있으면 손전등과 충돌한다.
    [pscustomobject]@{
        Source = 'TextureCarrierBagFilm'; Target = 'T_CarrierBagFilm_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'TextureAlleyCatTabby'; Target = 'T_AlleyCatTabby_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'TextureP3CabinetPaintedSteel'; Target = 'T_P3CabinetPaintedSteel_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    # 최초 실행 보정판은 글자 없는 벽면 계조만 ImageGen에서 가져온다.
    # 문구와 눈금은 HUD가 그려 해상도·언어·접근성 배율에 종속되지 않는다.
    [pscustomobject]@{
        Source = 'TextureAudioCalibrationWall_v1'; Target = 'T_AudioCalibrationWall_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    # 타이틀 키아트에는 환경과 조명만 담는다. 원본에서 글자를 빼 두어야 HUD가 모든 문구를 현지화하고 글자 크기를 실행 중에 맞추며, 호환되는 세이브가 없으면
    # 이어 하기를 깔끔하게 숨길 수 있다.
    [pscustomobject]@{
        Source = 'TitleBackgroundMissingFloor_v1'; Target = 'T_TitleBackground_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1920, 1080)
    }
    # §9 에필로그의 세 정지 화면. 타이틀 키아트와 같은 규칙이다 — 그림은
    # 장소와 빛만 갖고, 한글은 전부 런타임 HUD가 그린다. 원본 비례를 그대로
    # 두는 것도 계약이다: HUD가 판을 원본 비례로 맞추므로 여기서 정사각형에
    # 욱여넣으면 화면에서 다시 늘어난다.
    [pscustomobject]@{
        Source = 'EpilogueWorkshop_v1'; Target = 'T_EpilogueWorkshop_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1536, 1024)
    }
    [pscustomobject]@{
        Source = 'EpilogueAutumn_v1'; Target = 'T_EpilogueAutumn_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1536)
    }
    [pscustomobject]@{
        Source = 'EpilogueServiceBay_v1'; Target = 'T_EpilogueServiceBay_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1536, 1024)
    }
    # 아파트 버티컬 슬라이스 아트 방향. 벽지는 중립적인 BaseColor 스캔으로 두고 N/R/A는 오프라인에서 뽑아서, 생성된 하이라이트가 방에 구워지지 않게
    # 한다. 패티나 시트는 사진 찍은 평면이 아니라 데이터다. 흰색이 손상 범위이고 검은색은 벽지를 건드리지 않는다.
    [pscustomobject]@{
        Source = 'TextureApartmentWallpaperVintage'; Target = 'T_ApartmentWallpaperV2_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    # 한국 저층 빌라 외벽. 생성본은 조명과 문자를 배제한 BaseColor만
    # 제공하고, 미세 요철·거칠기·차폐는 아래 PBR 파생 단계가 담당한다.
    [pscustomobject]@{
        Source = 'TextureKoreanVillaStucco_v1'; Target = 'T_KoreanVillaStucco_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    # 입주 상자는 인쇄가 없는 중립적인 스캔만 사용한다. 한글 단서는 HUD에서
    # 출력해 생성 이미지의 잘못된 글자가 증거로 보이지 않게 한다.
    [pscustomobject]@{
        Source = 'TextureMovingBoxCardboard_v1'; Target = 'T_MovingBoxCardboard_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'MaskApartmentWallPatina'; Target = 'T_ApartmentWallPatina_M.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
        Mode = 'Mask'
    }
    # 사라진 층 아트 패스. 참고 시트는 출처 기록용으로 AI/에 남기고, 실제 게임 조명을 받을 수 있는 데이터만 정식으로 올린다.
    [pscustomobject]@{
        Source = 'TextureMissingFloorDryPlaster'; Target = 'T_MissingFloorDryPlaster_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    # README 규칙 2가 플레이어에게 눈으로 구분하라고 하는 발소리 바닥 셋. 소리는 이미 구분되는데 화면은 그렇지 않았다. 셋 다 복도 콘크리트로 렌더링되고
    # 있었기 때문이다. 이 스캔들은 정사각형 머티리얼 스캔으로 들어오고, 타일링이 안 되는 원본이라 PBR 채널을 뽑기 전에
    # condition_ai_tiles.py로 먼저 다듬는다.
    [pscustomobject]@{
        Source = 'TextureVillaStairCheckerPlatePaintedSteel_v2'
        Target = 'T_MissingFloorSteelStair_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'TextureRooftopUrethaneWaterproofing'
        Target = 'T_RooftopWaterproofing_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'TextureApartmentEntranceDoorCharcoalSteel'
        Target = 'T_UnitDoorPaintedSteel_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1024)
    }
    [pscustomobject]@{
        Source = 'SheetMissingFloorResidueMasks'; Target = 'T_MissingFloorHandprints_M.png'
        Crop = @(0.000, 0.000, 0.500, 0.500); Size = @(512, 512)
        Mode = 'Mask'
    }
    [pscustomobject]@{
        Source = 'SheetMissingFloorResidueMasks'; Target = 'T_MissingFloorDragTrails_M.png'
        Crop = @(0.500, 0.000, 0.500, 0.500); Size = @(512, 512)
        Mode = 'Mask'
    }
    [pscustomobject]@{
        Source = 'SheetMissingFloorResidueMasks'; Target = 'T_MissingFloorDustJoint_M.png'
        Crop = @(0.000, 0.500, 0.500, 0.500); Size = @(512, 512)
        Mode = 'Mask'
    }
    [pscustomobject]@{
        Source = 'SheetMissingFloorResidueMasks'; Target = 'T_MissingFloorCavityScratches_M.png'
        Crop = @(0.500, 0.500, 0.500, 0.500); Size = @(512, 512)
        Mode = 'Mask'
    }
    # 거리가 고정된 인물만 스프라이트로 만들 수 있다. 키잉 전에 생성기가 남긴 흰 시트 여백을 잘라 낸다.
    [pscustomobject]@{
        Source = 'SheetMissingFloorDistantCharacters'; Target = 'T_SpriteSeo_D.png'
        Crop = @(0.010, 0.010, 0.484, 0.484); Size = @(512, 512)
        Mode = 'ChromaAlpha'; Desaturate = 0.24
    }
    [pscustomobject]@{
        Source = 'SheetMissingFloorDistantCharacters'; Target = 'T_SpriteMok_D.png'
        Crop = @(0.506, 0.010, 0.484, 0.484); Size = @(512, 512)
        Mode = 'ChromaAlpha'; Desaturate = 0.32
    }
    # 위층 사람은 긴 복도 끝에서 정면으로 보인다. 조명을 받는 2.5D 카드는 그 한 각도에서 생성된 인체를 그대로 살리고, 이어지는 3D 셸은 접촉 그림자와
    # 옆모습을 맡는다. 초록색은 오프라인 추출에만 쓰고 UE에는 들어가지 않는다.
    [pscustomobject]@{
        Source = 'ListenerEntityFrontCutout'; Target = 'T_SpriteListenerFront_D.png'
        Crop = @(0.080, 0.130, 0.880, 0.740); Size = @(1024, 1024)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.10
    }
    # 승인된 해부 구조와 정면 컷아웃 참고 그림에서 생성한 연속 기어가기 동작 네 단계. 바깥 2픽셀 테두리와 5픽셀 격자 여백은 이 균등 크롭 밖에 있어서, 흰
    # 시트 선이 마스크 머티리얼로 새어 들어가지 않는다.
    [pscustomobject]@{
        Source = 'SheetListenerEntityCrawlPhases'; Target = 'T_SpriteListenerCrawl0_D.png'
        Crop = @(0.002, 0.002, 0.496, 0.496); Size = @(1024, 1024)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.10
    }
    [pscustomobject]@{
        Source = 'SheetListenerEntityCrawlPhases'; Target = 'T_SpriteListenerCrawl1_D.png'
        Crop = @(0.502, 0.002, 0.496, 0.496); Size = @(1024, 1024)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.10
    }
    [pscustomobject]@{
        Source = 'SheetListenerEntityCrawlPhases'; Target = 'T_SpriteListenerCrawl2_D.png'
        Crop = @(0.002, 0.502, 0.496, 0.496); Size = @(1024, 1024)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.10
    }
    [pscustomobject]@{
        Source = 'SheetListenerEntityCrawlPhases'; Target = 'T_SpriteListenerCrawl3_D.png'
        Crop = @(0.502, 0.502, 0.496, 0.496); Size = @(1024, 1024)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.10
    }
    # M5는 연속된 3D 실루엣과 접촉 그림자를 유지한다. 앞쪽 레이어 둘은 절차적으로 만든 릴리스 메시가 이 단계에서 담지 못하는 손전등 근접 디테일만 맡는다.
    [pscustomobject]@{
        Source = 'FinalCavityFrontBlend_v1'; Target = 'T_SpriteFinalCavity_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1536)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.08
    }
    [pscustomobject]@{
        Source = 'MokHansooFinalFrontBlend_v1'; Target = 'T_SpriteMokFinalUpper_D.png'
        Crop = @(0.000, 0.000, 1.000, 1.000); Size = @(1024, 1536)
        Mode = 'ChromaAlphaGreen'; Desaturate = 0.06
        # 95 cm 판자와 아래 몸은 실제 3D로 남는다. 이 얼굴·재킷 레이어는 판자 윗면 뒤에서 페이드해서, 납작한 하반신 실루엣이 남지 않게 한다.
        AlphaFadeBottom = @(0.31, 0.39)
    }
    # M0 1인칭 노크. V2는 승인된 손을 유지하면서 소매를 오른쪽 아래 셀 모서리 끝까지 늘렸다. 그래서 크롭이 뷰포트 밖까지 이어지고 눈에 보이는 사각형으로
    # 끝나지 않는다.
    [pscustomobject]@{
        Source = 'SheetFirstPersonKnockPhases_v2_RGBA'; Target = 'T_FPHandKnock0_D.png'
        Crop = @(0.002, 0.002, 0.496, 0.496); Size = @(768, 768)
        ContentScale = 0.63; Mode = 'PreserveAlphaGreenDespill'
    }
    [pscustomobject]@{
        Source = 'SheetFirstPersonKnockPhases_v2_RGBA'; Target = 'T_FPHandKnock1_D.png'
        Crop = @(0.502, 0.002, 0.496, 0.496); Size = @(768, 768)
        ContentScale = 0.63; Mode = 'PreserveAlphaGreenDespill'
    }
    [pscustomobject]@{
        Source = 'SheetFirstPersonKnockPhases_v2_RGBA'; Target = 'T_FPHandKnock2_D.png'
        Crop = @(0.002, 0.502, 0.496, 0.496); Size = @(768, 768)
        ContentScale = 0.63; Mode = 'PreserveAlphaGreenDespill'
    }
    [pscustomobject]@{
        Source = 'SheetFirstPersonKnockPhases_v2_RGBA'; Target = 'T_FPHandKnock3_D.png'
        Crop = @(0.502, 0.502, 0.496, 0.496); Size = @(768, 768)
        ContentScale = 0.63; Mode = 'PreserveAlphaGreenDespill'
    }
)

if ($OnlySource.Count -gt 0) {
    $sourceFilter = @{}
    foreach ($sourceName in $OnlySource) {
        $sourceFilter[$sourceName] = $true
    }
    $plan = @($plan | Where-Object { $sourceFilter.ContainsKey($_.Source) })
}

$written = 0
foreach ($entry in $plan) {
    $sourcePath = Join-Path $aiDir ($entry.Source + '.png')
    if (-not (Test-Path $sourcePath)) {
        Write-Host "skip $($entry.Source): not generated yet"
        continue
    }

    $source = [System.Drawing.Image]::FromFile($sourcePath)
    try {
        $cropRect = New-Object System.Drawing.Rectangle(
            [int]($source.Width * $entry.Crop[0]),
            [int]($source.Height * $entry.Crop[1]),
            [int]($source.Width * $entry.Crop[2]),
            [int]($source.Height * $entry.Crop[3]))

        $target = New-Object System.Drawing.Bitmap($entry.Size[0], $entry.Size[1])
        $graphics = [System.Drawing.Graphics]::FromImage($target)
        # 라벨은 가까이서, 비스듬한 각도로 읽히기 때문에 다른 어떤 텍스처보다 리샘플링 품질이 중요하다.
        $graphics.InterpolationMode = 'HighQualityBicubic'
        $graphics.PixelOffsetMode = 'HighQuality'
        $graphics.SmoothingMode = 'HighQuality'
        $graphics.Clear([System.Drawing.Color]::Transparent)
        $contentScale = if ($null -ne $entry.PSObject.Properties['ContentScale']) {
            [double]$entry.ContentScale
        }
        else {
            1.0
        }
        $destRect = New-Object System.Drawing.Rectangle(
            0,
            0,
            [int][Math]::Round($entry.Size[0] * $contentScale),
            [int][Math]::Round($entry.Size[1] * $contentScale))
        $graphics.DrawImage($source, $destRect, $cropRect, [System.Drawing.GraphicsUnit]::Pixel)

        # ImageGen이 지어낸 작은 글씨를 지우고 다시 쓴다.
        $graphics.TextRenderingHint = 'AntiAliasGridFit'
        $patches = if ($null -ne $entry.PSObject.Properties['Patches']) {
            @($entry.Patches)
        }
        else {
            @()
        }
        foreach ($patch in $patches) {
            $fill = [System.Drawing.ColorTranslator]::FromHtml($patch.Fill)
            $brush = New-Object System.Drawing.SolidBrush($fill)
            $graphics.FillRectangle(
                $brush, $patch.Rect[0], $patch.Rect[1], $patch.Rect[2], $patch.Rect[3])
            $brush.Dispose()

            if ($patch.Lines.Count -eq 0) { continue }
            $ink = New-Object System.Drawing.SolidBrush(
                [System.Drawing.ColorTranslator]::FromHtml($patch.Color))
            $font = New-Object System.Drawing.Font(
                'Malgun Gothic', [single]$patch.FontSize,
                [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
            for ($i = 0; $i -lt $patch.Lines.Count; $i++) {
                $graphics.DrawString(
                    $patch.Lines[$i], $font, $ink,
                    [single]$patch.Rect[0], [single]($patch.Rect[1] + $i * $patch.LineHeight))
            }
            $font.Dispose(); $ink.Dispose()
        }

        $graphics.Dispose()

        $entryMode = if ($null -ne $entry.PSObject.Properties['Mode']) {
            [string]$entry.Mode
        }
        else {
            ''
        }
        if ($entryMode -eq 'Mask') {
            for ($y = 0; $y -lt $target.Height; $y++) {
                for ($x = 0; $x -lt $target.Width; $x++) {
                    $pixel = $target.GetPixel($x, $y)
                    $value = [Math]::Max($pixel.R, [Math]::Max($pixel.G, $pixel.B))
                    $target.SetPixel(
                        $x,
                        $y,
                        [System.Drawing.Color]::FromArgb(255, $value, $value, $value))
                }
            }
        }
        elseif ($entryMode -eq 'ChromaAlpha') {
            $desaturate = if (
                $null -ne $entry.PSObject.Properties['Desaturate']
            ) {
                [double]$entry.Desaturate
            }
            else {
                0.0
            }
            for ($y = 0; $y -lt $target.Height; $y++) {
                for ($x = 0; $x -lt $target.Width; $x++) {
                    $pixel = $target.GetPixel($x, $y)
                    # 마젠타 배경에서 안티앨리어싱된 가장자리는 빨강과 파랑이 같이 오른다. 녹은 빨강만 오르고, 곰팡이와 무기질 침전물은 RGB가 훨씬 가깝게 붙어 있다. 그래서
                    # 이 초과분 검사는 실제 침전물에 구멍을 내지 않고 키 색 테두리만 없앤다.
                    $keyExcess =
                        [Math]::Min($pixel.R, $pixel.B) - $pixel.G
                    $isKey =
                        $keyExcess -gt 18 -and
                        $pixel.R -gt 110 -and
                        $pixel.B -gt 110
                    if ($isKey) {
                        $target.SetPixel(
                            $x,
                            $y,
                            [System.Drawing.Color]::FromArgb(0, 0, 0, 0))
                        continue
                    }

                    $spill = [Math]::Max(0.0, [double]$keyExcess)
                    $red = [Math]::Max(0.0, [double]$pixel.R - $spill)
                    $green = [double]$pixel.G
                    $blue = [Math]::Max(0.0, [double]$pixel.B - $spill)
                    if ($desaturate -gt 0.0) {
                        $luma = $red * 0.2126 + $green * 0.7152 + $blue * 0.0722
                        $red = $red + ($luma - $red) * $desaturate
                        $green = $green + ($luma - $green) * $desaturate
                        $blue = $blue + ($luma - $blue) * $desaturate
                    }
                    $target.SetPixel(
                        $x,
                        $y,
                        [System.Drawing.Color]::FromArgb(
                            255,
                            [int][Math]::Round($red),
                            [int][Math]::Round($green),
                            [int][Math]::Round($blue)))
                }
            }
        }
        elseif ($entryMode -eq 'ChromaAlphaGreen') {
            $desaturate = if (
                $null -ne $entry.PSObject.Properties['Desaturate']
            ) {
                [double]$entry.Desaturate
            }
            else {
                0.0
            }
            for ($y = 0; $y -lt $target.Height; $y++) {
                for ($x = 0; $x -lt $target.Width; $x++) {
                    $pixel = $target.GetPixel($x, $y)
                    $otherMax = [Math]::Max($pixel.R, $pixel.B)
                    $keyExcess = [double]$pixel.G - $otherMax

                    # 소프트 키로 머리카락과 석고 가루의 안티앨리어싱을 살리고, 남은 RGB에서 반사된 초록을 걷어 낸다.
                    $dominance = [Math]::Max(
                        0.0,
                        [Math]::Min(1.0, ($keyExcess - 10.0) / 86.0))
                    $brightness = [Math]::Max(
                        0.0,
                        [Math]::Min(1.0, ($pixel.G - 70.0) / 150.0))
                    $keyStrength = $dominance * $brightness
                    $alpha = [int][Math]::Round(255.0 * (1.0 - $keyStrength))
                    if ($alpha -le 3) {
                        $target.SetPixel(
                            $x,
                            $y,
                            [System.Drawing.Color]::FromArgb(0, 0, 0, 0))
                        continue
                    }

                    $red = [double]$pixel.R
                    $blue = [double]$pixel.B
                    $neutralGreen = ($red + $blue) * 0.5 + 4.0
                    $green = [Math]::Min([double]$pixel.G, $neutralGreen)
                    if ($desaturate -gt 0.0) {
                        $luma = $red * 0.2126 + $green * 0.7152 + $blue * 0.0722
                        $red = $red + ($luma - $red) * $desaturate
                        $green = $green + ($luma - $green) * $desaturate
                        $blue = $blue + ($luma - $blue) * $desaturate
                    }
                    $target.SetPixel(
                        $x,
                        $y,
                        [System.Drawing.Color]::FromArgb(
                            $alpha,
                            [int][Math]::Round($red),
                            [int][Math]::Round($green),
                            [int][Math]::Round($blue)))
                }
            }
        }
        elseif ($entryMode -eq 'PreserveAlphaGreenDespill') {
            # 부드러운 매트는 imagegen 헬퍼가 맡는다. 이 두 번째 패스는 원본 렌더에서 남은 RGB에 반사된 서브픽셀 초록만 걷어 내고, 승인된 알파는 넓히지도
            # 깎지도 않는다.
            for ($y = 0; $y -lt $target.Height; $y++) {
                for ($x = 0; $x -lt $target.Width; $x++) {
                    $pixel = $target.GetPixel($x, $y)
                    if ($pixel.A -le 3) {
                        $target.SetPixel(
                            $x,
                            $y,
                            [System.Drawing.Color]::FromArgb(0, 0, 0, 0))
                        continue
                    }
                    $neutralGreen =
                        ([double]$pixel.R + [double]$pixel.B) * 0.5 + 4.0
                    $green = [Math]::Min([double]$pixel.G, $neutralGreen)
                    $target.SetPixel(
                        $x,
                        $y,
                        [System.Drawing.Color]::FromArgb(
                            $pixel.A,
                            $pixel.R,
                            [int][Math]::Round($green),
                            $pixel.B))
                }
            }
        }

        if ($null -ne $entry.PSObject.Properties['AlphaFadeBottom']) {
            $fadeStart = [double]$entry.AlphaFadeBottom[0]
            $fadeEnd = [double]$entry.AlphaFadeBottom[1]
            if ($fadeEnd -le $fadeStart) {
                throw "AlphaFadeBottom end must be greater than start: $($entry.Source)"
            }
            for ($y = 0; $y -lt $target.Height; $y++) {
                $ratio = [double]$y / [Math]::Max(1, $target.Height - 1)
                if ($ratio -lt $fadeStart) { continue }
                $keep = [Math]::Max(
                    0.0,
                    [Math]::Min(1.0, ($fadeEnd - $ratio) / ($fadeEnd - $fadeStart)))
                for ($x = 0; $x -lt $target.Width; $x++) {
                    $pixel = $target.GetPixel($x, $y)
                    if ($pixel.A -eq 0) { continue }
                    $target.SetPixel(
                        $x,
                        $y,
                        [System.Drawing.Color]::FromArgb(
                            [int][Math]::Round($pixel.A * $keep),
                            $pixel.R,
                            $pixel.G,
                            $pixel.B))
                }
            }
        }

        $targetPath = Join-Path $outDir $entry.Target
        $target.Save($targetPath, [System.Drawing.Imaging.ImageFormat]::Png)
        $target.Dispose()
        Write-Host "wrote $($entry.Target)  ($($entry.Size[0])x$($entry.Size[1]))  from $($source.Width)x$($source.Height)"
        $written++
    }
    finally {
        $source.Dispose()
    }
}

Write-Host "AI art prepared: $written/$($plan.Count)"
