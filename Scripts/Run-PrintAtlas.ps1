#requires -Version 5.1
<#
.SYNOPSIS
	Packs the print atlas, imports its pages and rebuilds the print materials.

.DESCRIPTION
	Build-ArtAssets.ps1 already runs these three stages, but it runs everything
	else with them: meshes, surface textures, photo-prop LODs, the full uasset
	audit. When the only thing that changed is a notice, a product label or the
	packer itself, that is twenty minutes to check a two-minute change.

	This does the atlas and nothing else:

	  1. build_texture_atlas.py            pack the pages outside the editor
	  2. build_texture_atlas.py --preflight prove the editor run can work
	  3. import_texture_atlas.py           import the pages as clamped BC7
	  4. create_textured_materials.py      rebuild only the print materials
	                                       that read the atlas (IG_PRINT_ATLAS_ONLY)
	  5. validate_baked_art_assets.py      confirm what actually landed

	-WhatIf stops after the preflight, which is the part worth running before
	you commit to an editor session.

.PARAMETER WhatIf
	Pack and preflight only. Never opens the editor.

.PARAMETER SkipPack
	Use the pages already on disk. Fails the preflight if they are stale, so
	this only skips work, it cannot ship a stale atlas.
#>
[CmdletBinding(SupportsShouldProcess = $true)]
param(
	[switch]$SkipPack
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'GeneratedArtifactCleanup.ps1')
$igArtifactScope = Enter-IGArtifactScope -ProjectRoot (Split-Path -Parent $PSScriptRoot) -Name 'Run-PrintAtlas.ps1' -Parameters $PSBoundParameters
$igArtifactSucceeded = $false
try {

$projectRoot = Split-Path -Parent $PSScriptRoot
$projectFile = Join-Path $projectRoot 'IndieGame.uproject'

# --- python ---------------------------------------------------------------
$python = Get-Command 'python' -ErrorAction SilentlyContinue
if (-not $python) {
	$python = Get-Command 'python3' -ErrorAction SilentlyContinue
}
if (-not $python) {
	throw 'python was not found; the atlas is packed outside the editor.'
}

function Invoke-AtlasPython {
	param(
		[Parameter(Mandatory = $true)][string]$Script,
		[string[]]$Arguments = @(),
		[Parameter(Mandatory = $true)][string]$FailureMessage
	)

	$scriptPath = Join-Path $PSScriptRoot $Script
	& $python.Source $scriptPath @Arguments
	if ($LASTEXITCODE -ne 0) {
		throw "$FailureMessage ($LASTEXITCODE)"
	}
}

if (-not $SkipPack) {
	Write-Host 'PRINT_ATLAS packing'
	Invoke-AtlasPython `
		-Script 'build_texture_atlas.py' `
		-FailureMessage 'Print atlas packing failed'
}

Write-Host 'PRINT_ATLAS preflight'
Invoke-AtlasPython `
	-Script 'build_texture_atlas.py' `
	-Arguments @('--preflight') `
	-FailureMessage 'Print atlas preflight failed'

if (-not $PSCmdlet.ShouldProcess('Unreal editor', 'import the atlas and rebuild the print materials')) {
	Write-Host 'PRINT_ATLAS stopping after preflight (-WhatIf)'
	return
}

# --- editor ---------------------------------------------------------------
# 아트 빌드와 같은 방식으로 찾는다. PowerShell 7이 있으면 그걸 쓴다. 5.1은 엔진 경로를 시스템 코드 페이지로 다시 써 버리기 때문이다.
# 이름은 .exe 없이 조회해서 두 플랫폼에서 모두 풀리게 한다. Windows에서는 PATHEXT 덕에 'pwsh'로 pwsh.exe가 잡히지만,
# Linux에서 'pwsh.exe'를 찾으면 아무것도 없다. 그러면 PowerShell에서 도는 스크립트가 PowerShell을 못 찾았다고 알리는 일이
# 생겼다.
$powerShellCore = Get-Command 'pwsh' -CommandType Application -ErrorAction SilentlyContinue |
	Select-Object -First 1
if ($powerShellCore) {
	$resolverShell = $powerShellCore.Source
} else {
	$windowsPowerShell = Get-Command 'powershell' -CommandType Application -ErrorAction SilentlyContinue |
		Select-Object -First 1
	if (-not $windowsPowerShell) {
		throw ('No PowerShell host found on PATH to run Resolve-UnrealEditor.ps1. ' +
			'This stage needs the Unreal editor, which this project builds on Windows.')
	}
	$resolverShell = $windowsPowerShell.Source
	Write-Host 'PRINT_ATLAS pwsh not found - resolving with Windows PowerShell'
}

$resolver = Join-Path $PSScriptRoot 'Resolve-UnrealEditor.ps1'
$editorOutput = & $resolverShell -NoProfile -ExecutionPolicy Bypass -File $resolver `
	-ProjectPath $projectFile -Commandlet
if ($LASTEXITCODE -ne 0 -or -not $editorOutput) {
	throw 'Could not resolve the Unreal editor for this project.'
}
# 인덱싱 전에 배열로 감싼다. 리졸버가 한 줄만 출력하면 문자열을 바로 인덱싱했을 때 경로가 아니라 글자 하나가 나온다.
$editorCommand = ([string](@($editorOutput)[-1])).Trim()

$logRoot = Join-Path $projectRoot 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $logRoot | Out-Null

$stages = @(
	@{ Script = 'import_texture_atlas.py'; Success = 'PRINT_ATLAS_IMPORT PASS' },
	@{
		Script = 'create_textured_materials.py'
		Success = '\[IndieGame\] Print atlas material update complete: \d+ materials'
		Environment = 'IG_PRINT_ATLAS_ONLY'
	},
	@{ Script = 'validate_baked_art_assets.py'; Success = 'ART_UASSET_AUDIT PASS' }
)

foreach ($stage in $stages) {
	$stageName = [string]$stage.Script
	$scriptPath = Join-Path $PSScriptRoot $stageName
	$logName = 'PrintAtlas_{0}_{1}.log' -f (
		[IO.Path]::GetFileNameWithoutExtension($stageName)),
		(Get-Date -Format 'yyyyMMdd_HHmmss_fff')
	$logPath = Join-Path $logRoot $logName

	Write-Host "PRINT_ATLAS running $stageName"
	$stageEnvironment = if ($stage.ContainsKey('Environment')) { [string]$stage.Environment } else { $null }
	if ($stageEnvironment) {
		[Environment]::SetEnvironmentVariable($stageEnvironment, '1', 'Process')
	}
	& $editorCommand `
		$projectFile `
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
	if ($stageEnvironment) {
		[Environment]::SetEnvironmentVariable($stageEnvironment, $null, 'Process')
	}

	$success = Select-String -LiteralPath $logPath -Pattern ([string]$stage.Success) `
		-ErrorAction SilentlyContinue | Select-Object -Last 1
	if ($editorExit -ne 0 -or -not $success) {
		$errorLines = @(
			Select-String -LiteralPath $logPath `
				-Pattern 'LogPython: Error|RuntimeError|AtlasContractError|Traceback' `
				-ErrorAction SilentlyContinue |
			Select-Object -Last 20 |
			ForEach-Object { $_.Line }
		)
		if ($errorLines.Count -gt 0) {
			Write-Warning ($errorLines -join [Environment]::NewLine)
		}
		throw "Print atlas stage failed ($editorExit): $stageName"
	}
}

# 매니페스트를 못 찾으면 임포트 단계는 페이지 수 0을 보고한다. 아트 빌드에서는 통과지만 이 스크립트를 돌린 목적에는 맞지 않는다.
$importLog = Get-ChildItem -LiteralPath $logRoot -Filter 'PrintAtlas_import_texture_atlas_*.log' |
	Sort-Object LastWriteTime | Select-Object -Last 1
if ($importLog) {
	$importedNothing = Select-String -LiteralPath $importLog.FullName `
		-Pattern 'PRINT_ATLAS_IMPORT PASS pages=0' -ErrorAction SilentlyContinue
	if ($importedNothing) {
		throw 'The editor found no atlas manifest; nothing was imported.'
	}
}

# 아틀라스의 목적은 페이지가 있다는 게 아니라, 대체된 텍스처가 더 이상 쿠크되지 않는 것이다. 다시 만든 머티리얼이 디스크에 반영되기 전에는 그 텍스처가 전부
# 그대로 배포되니 아틀라스는 비용만 든다. 머티리얼 단계의 로그 한 줄을 믿지 말고 여기서 직접 확인한다.
Write-Host 'PRINT_ATLAS verifying the atlassed textures left the cook'
Invoke-AtlasPython `
	-Script 'check_cook_references.py' `
	-Arguments @('--check', '--require-atlas-dropped') `
	-FailureMessage 'Atlassed textures are still reachable from the cook'

Write-Host 'PRINT_ATLAS PASS atlas packed, imported and wired into the print materials'

$igArtifactSucceeded = $true
}
finally {
    Complete-IGArtifactScope -Scope $igArtifactScope -Succeeded $igArtifactSucceeded
}
