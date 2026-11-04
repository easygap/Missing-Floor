[CmdletBinding()]
param()
# 위층 사람이 4층에서 계단을 내려오는 길을 렌더해 몇 장면을 찍는다. 반 층 참과 3층 참 위 고정 카메라로 몸이
# 디딤판과 계단실 벽에 어떻게 얹히는지 본다. 창은 띄우지 않고 결과는 -UserDir 아래 Saved/PursuitReview에 남는다.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'GeneratedArtifactCleanup.ps1')
$igArtifactScope = Enter-IGArtifactScope -ProjectRoot (Split-Path -Parent $PSScriptRoot) -Name 'Run-ListenerPursuitShots.ps1' -Parameters $PSBoundParameters
$igArtifactSucceeded = $false
try {
$projectRoot = Split-Path -Parent $PSScriptRoot
$projectPath = Join-Path $projectRoot 'IndieGame.uproject'
$editor = & (Join-Path $PSScriptRoot 'Resolve-UnrealEditor.ps1') -Commandlet
$logPath = Join-Path $projectRoot 'Saved/Logs/ListenerPursuitShots.log'
$probeUser = Join-Path $projectRoot ('Saved/Validation/ListenerPursuitShots-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '/User')
Add-IGArtifactDirectory -Scope $igArtifactScope -Directory (Split-Path -Parent $probeUser) -Variant ((Split-Path -Leaf (Split-Path -Parent $probeUser)) -replace '-20\d{6}.*$', '')
$arguments = @(
	('"{0}"' -f $projectPath), '-game', '-unattended', '-nosplash', '-NoLoadingScreen', '-RenderOffscreen', '-d3d12', '-nosound',
	'-Windowed', '-ResX=1600', '-ResY=900', '-ForceRes', '-IGListenerGreybox', '-IGListenerPursuitProbe', '-IGListenerPursuitShots',
	'-IGSkipFrontend', '-UseFixedTimeStep', '-FPS=30',
	'"-ExecCmds=Scalability 2,sg.ResolutionQuality 100,r.ScreenPercentage 100"',
	('"-UserDir={0}"' -f $probeUser), ('"-abslog={0}"' -f $logPath)
)
$process = Start-Process -FilePath $editor -ArgumentList $arguments -WindowStyle Hidden -PassThru
$null = $process.Handle
if (-not $process.WaitForExit(600000)) {
	& taskkill.exe /PID $process.Id /T /F | Out-Null
	throw "위층 사람 추격 화면 검사 시간 초과: $logPath"
}
Select-String -LiteralPath $logPath -Pattern 'PURSUIT_(SHOT|PROBE|CHECK)|Failed to compile Material' | ForEach-Object { Write-Host $_.Line }
if ($process.ExitCode -ne 0 -or -not (Select-String -LiteralPath $logPath -Pattern 'PURSUIT_PROBE PASS failures=0')) {
	throw "위층 사람 추격 화면 검사에 실패했습니다: $logPath"
}

$igArtifactSucceeded = $true
}
finally {
    Complete-IGArtifactScope -Scope $igArtifactScope -Succeeded $igArtifactSucceeded
}
