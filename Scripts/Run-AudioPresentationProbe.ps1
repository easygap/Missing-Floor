[CmdletBinding()]
param(
	[ValidateSet(30)][int]$FrameRate = 30,
	[ValidateRange(30, 300)][int]$TimeoutSeconds = 120
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'GeneratedArtifactCleanup.ps1')
$igArtifactScope = Enter-IGArtifactScope -ProjectRoot (Split-Path -Parent $PSScriptRoot) -Name 'Run-AudioPresentationProbe.ps1' -Parameters $PSBoundParameters
$igArtifactSucceeded = $false
try {
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$editor = & (Join-Path $PSScriptRoot 'Resolve-UnrealEditor.ps1') -Commandlet
$runLog = Join-Path $projectRoot "Saved/Logs/AudioPresentation-$FrameRate.log"
$probeRoot = Join-Path $projectRoot ('Saved/Validation/AudioPresentation-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$probeUser = Join-Path $probeRoot 'User'
Add-IGArtifactDirectory -Scope $igArtifactScope -Directory $probeRoot -Variant "AudioPresentation-$FrameRate"
$recording = Join-Path $probeUser 'Saved/AudioPresentation/presentation-mix.wav'
$arguments = @(
	('"{0}"' -f (Join-Path $projectRoot 'IndieGame.uproject')),
	'-game', '-unattended', '-nosplash', '-NoLoadingScreen',
	'-RenderOffscreen', '-d3d12', '-AudioMixer', '-AllowCommandletAudio', '-DeterministicAudio',
	'-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0',
	'-Windowed', '-ResX=640', '-ResY=360', '-ForceRes',
	'-IGAudioPresentationProbe', '-IGSkipFrontend',
	'-UseFixedTimeStep', "-FPS=$FrameRate",
	('"-ExecCmds=t.MaxFPS {0}"' -f $FrameRate), ('"-abslog={0}"' -f $runLog), ('"-UserDir={0}"' -f $probeUser)
)
# 믹서는 계속 계산하되 NonRealtimeAudioRenderer로 스피커 출력을 막고 파일만 녹음한다.
# UE 5.8의 이 렌더러는 초기화 때 읽은 1/30초를 계속 쓴다. 게임도 30Hz로 맞춰
# 녹음만 두 배 빨리 끝나는 일을 막는다.
$process = Start-Process -FilePath $editor -ArgumentList $arguments -WindowStyle Hidden -PassThru
# Windows PowerShell 5.1은 핸들을 먼저 잡아 두지 않으면 ExitCode를 비워 둔다.
$null = $process.Handle
if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
	& taskkill.exe /PID $process.Id /T /F | Out-Null
	throw "소리 연출 검사 시간 초과: $runLog"
}
$receipts = Select-String -LiteralPath $runLog -Pattern 'AUDIO_PRESENTATION_'
$receipts | ForEach-Object { Write-Host $_.Line }
if ($process.ExitCode -ne 0 -or -not ($receipts | Where-Object { $_.Line -match 'AUDIO_PRESENTATION_PROBE PASS failures=0' })) {
	throw "소리 연출 검사 실패: $runLog"
}
if (-not (Test-Path -LiteralPath $recording)) { throw "믹서 녹음이 없습니다: $recording" }
if (Select-String -LiteralPath $runLog -Pattern "Sound class 'BUS_.*does not exist|Unable to find sound class properties for sound class BUS_") {
	throw "게임 믹서에 등록되지 않은 소리 버스가 있습니다: $runLog"
}
& python (Join-Path $PSScriptRoot 'check_audio_presentation.py') $recording
if ($LASTEXITCODE -ne 0) { throw "믹서 녹음 파형 검사 실패: $recording" }
Write-Host "실제 믹서 녹음: $recording"

$igArtifactSucceeded = $true
}
finally {
    Complete-IGArtifactScope -Scope $igArtifactScope -Succeeded $igArtifactSucceeded
}
