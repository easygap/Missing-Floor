[CmdletBinding()]
param(
	[string]$ProjectPath,
	[string]$ExplicitEditorPath = $env:IG_UNREAL_EDITOR,
	[switch]$Commandlet
)

$ErrorActionPreference = 'Stop'

if ([string]::IsNullOrWhiteSpace($ProjectPath)) {
	$ProjectPath = Join-Path $PSScriptRoot '..\IndieGame.uproject'
}

if (-not (Test-Path -LiteralPath $ProjectPath -PathType Leaf)) {
	throw "Unreal project was not found: $ProjectPath"
}

$project = Get-Content -Raw -Encoding UTF8 -LiteralPath $ProjectPath |
	ConvertFrom-Json
$association = [string]$project.EngineAssociation
if ([string]::IsNullOrWhiteSpace($association)) {
	throw "EngineAssociation is missing from: $ProjectPath"
}

function Test-EngineAssociation {
	param(
		[Parameter(Mandatory)][string]$EditorPath,
		[Parameter(Mandatory)][string]$ExpectedAssociation
	)

	if ($ExpectedAssociation -notmatch '^(\d+)\.(\d+)$') {
		# 소스 빌드는 흔히 GUID 연결을 쓴다. 그 경우 HKCU 매핑이 기준이고, 의미 있는 버전으로 비교할 수 없다.
		return $true
	}

	$engineDirectory = Split-Path -Parent (
		Split-Path -Parent (
			Split-Path -Parent $EditorPath))
	$buildVersionPath = Join-Path $engineDirectory 'Build\Build.version'
	if (-not (Test-Path -LiteralPath $buildVersionPath -PathType Leaf)) {
		return $false
	}

	try {
		$buildVersion = Get-Content -Raw -Encoding UTF8 `
			-LiteralPath $buildVersionPath | ConvertFrom-Json
		return [int]$buildVersion.MajorVersion -eq [int]$Matches[1] -and
			[int]$buildVersion.MinorVersion -eq [int]$Matches[2]
	}
	catch {
		return $false
	}
}

$candidateRoots = [System.Collections.Generic.List[string]]::new()
if (-not [string]::IsNullOrWhiteSpace($ExplicitEditorPath)) {
	$candidateRoots.Add($ExplicitEditorPath)
}

# Windows가 아니면 두 변수 모두 null이고, Join-Path는 null -Path를 아예 받지 않는다. 배열 리터럴 안에서 호출하면 루프 본문의 빈
# 값 검사가 돌기도 전에, 후보를 하나도 시도하기 전에 예외가 났다. 그래서 이 스크립트의 오류 메시지가 안내하는 IG_UNREAL_EDITOR 오버라이드를
# 그런 머신에서는 쓸 수 없었다. 검사는 join 뒤가 아니라 앞에 있어야 한다.
foreach ($programFiles in @($env:ProgramFiles, ${env:ProgramFiles(x86)})) {
	if ([string]::IsNullOrWhiteSpace($programFiles)) {
		continue
	}
	$candidateRoots.Add((Join-Path $programFiles "Epic Games\UE_$association"))
}

foreach ($registryPath in @(
	"HKLM:\SOFTWARE\EpicGames\Unreal Engine\$association",
	"HKLM:\SOFTWARE\WOW6432Node\EpicGames\Unreal Engine\$association"
)) {
	if (Test-Path -LiteralPath $registryPath) {
		$installedDirectory =
			(Get-ItemProperty -LiteralPath $registryPath).InstalledDirectory
		if (-not [string]::IsNullOrWhiteSpace($installedDirectory)) {
			$candidateRoots.Add([string]$installedDirectory)
		}
	}
}

$userBuildsPath = 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds'
if (Test-Path -LiteralPath $userBuildsPath) {
	$buildProperties =
		(Get-ItemProperty -LiteralPath $userBuildsPath).PSObject.Properties |
		Where-Object { $_.Name -notlike 'PS*' }
	foreach ($property in $buildProperties) {
		if (-not [string]::IsNullOrWhiteSpace([string]$property.Value)) {
			$candidateRoots.Add([string]$property.Value)
		}
	}
}

$launcherManifest =
	'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
if (Test-Path -LiteralPath $launcherManifest -PathType Leaf) {
	$launcher = Get-Content -Raw -Encoding UTF8 -LiteralPath $launcherManifest |
		ConvertFrom-Json
	foreach ($installation in @($launcher.InstallationList)) {
		if ([string]$installation.AppName -match
				[regex]::Escape($association) -or
			[string]$installation.AppVersion -like "$association*") {
			$candidateRoots.Add([string]$installation.InstallLocation)
		}
	}
}

foreach ($candidate in $candidateRoots |
		Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
		Select-Object -Unique) {
	$requestedBinary = if ($Commandlet) {
		'UnrealEditor-Cmd.exe'
	}
	else {
		'UnrealEditor.exe'
	}
	$editorPath = if (
		$candidate.EndsWith('UnrealEditor.exe', [StringComparison]::OrdinalIgnoreCase) -or
		$candidate.EndsWith('UnrealEditor-Cmd.exe', [StringComparison]::OrdinalIgnoreCase)
	) {
		Join-Path (Split-Path -Parent $candidate) $requestedBinary
	}
	else {
		Join-Path $candidate "Engine\Binaries\Win64\$requestedBinary"
	}

	if ((Test-Path -LiteralPath $editorPath -PathType Leaf) -and
		(Test-EngineAssociation `
			-EditorPath $editorPath `
			-ExpectedAssociation $association)) {
		(Get-Item -LiteralPath $editorPath).FullName
		exit 0
	}
}

Write-Error (
	"Unreal Engine $association was not found. " +
	"Install it or set IG_UNREAL_EDITOR to the engine editor binary.")
exit 1
