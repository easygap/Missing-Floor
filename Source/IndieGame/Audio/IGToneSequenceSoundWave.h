#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "IGToneSequenceSoundWave.generated.h"

/** 예약된 음 하나의 오실레이터 모양. */
enum class EIGToneWaveform : uint8
{
	Sine,
	/** 홀수 배음을 섞어서 부드러운 전자음 사각파처럼 들리게 한다. */
	SoftSquare,
	Triangle,
	/** 대역 제한 밸류 노이즈다. Frequency가 노이즈 대역폭(Hz) 역할을 한다. */
	ValueNoise,
	/** 매 샘플 독립 잡음, 전대역. 긁힘·바람·거친 표면의 재료. Frequency는 안 쓴다. */
	WhiteNoise,
	/**
	 * 공진 대역통과를 지난 백색 잡음. Frequency가 중심(≤7kHz), Resonance 0~1이
	 * Q 2~40. 발소리 몸통·천 스침·숨·바람 휘파람은 전부 이것으로 만든다.
	 */
	BandNoise,
	/** 부드럽게 포화된 사인. 저역 타격·심박·드론의 몸통. 사인보다 배음이 조금 있다. */
	Sub,
	/**
	 * 성긴 알갱이. Frequency가 초당 밀도, 알갱이 하나는 짧게 꺼지는 잡음이다.
	 * 석고 부스러기·모래·불티·전기 잡음.
	 */
	Crackle,
	/**
	 * 카플러스-스트롱 공명체. Frequency가 음높이(≥40Hz), Resonance 0~1이 울림
	 * 길이. 노크의 나무·석고 몸통, 금속 난간 울림, 튕긴 줄.
	 */
	Pluck,
	/**
	 * FM 목소리. Frequency가 기본음, Resonance가 변조 깊이(0~1 → 지수 0~7).
	 * 으르렁·신음·숨 섞인 목소리. 사람 소리라기보다 몸에서 나는 소리.
	 */
	Growl
};

/** §21.2 스텔스/소음 매트릭스가 쓰는 바닥 재질 계열. */
UENUM(BlueprintType)
enum class EIGFootstepSurface : uint8
{
	Vinyl,
	Concrete,
	MetalStair,
	Rooftop,
	GypsumDebris,
	Water
};

/**
 * 톤 시퀀스의 음 하나다. 재생이 시작되면 필드는 모두 바뀌지 않는다.
 * 진폭 엔벨로프는 음 길이의 AttackFraction만큼 부드럽게 올라가고, 이어서 (1 - t)^ReleasePower로 0까지 감쇠한다.
 */
struct FIGToneNote
{
	float StartSeconds = 0.0f;
	float DurationSeconds = 0.1f;
	float FrequencyHz = 440.0f;
	float Amplitude = 0.1f;
	float AttackFraction = 0.02f;
	float ReleasePower = 1.0f;
	EIGToneWaveform Waveform = EIGToneWaveform::Sine;
	/**
	 * 파형별 두 번째 손잡이 0~1. BandNoise는 Q, Pluck은 울림 길이, Growl은 변조
	 * 깊이. 나머지는 안 읽는다. 여덟째 자리라 일곱 자리 초기화도 그대로 된다.
	 */
	float Resonance = 0.0f;
};

/**
 * 정해진 음 스케줄을 섞어 내는 절차적 PCM 소스다. 재생 중 할당이 늘지 않는다.
 * 프롤로그의 선율이나 타악 큐를 전부 이것이 맡는다. 가게 징글, 입구 차임, 스캐너와 계산대 소리, 문 삐걱임, 발소리.
 *
 * 웨이브를 오디오 컴포넌트에 넘기기 전에 게임 스레드에서 정적 팩토리(또는 ConfigureNotes)로 음 목록을 만든다.
 * 그 뒤로 샘플 커서는 오디오 렌더 스레드가 독점한다.
 */
UCLASS()
class INDIEGAME_API UIGToneSequenceSoundWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	explicit UIGToneSequenceSoundWave(const FObjectInitializer& ObjectInitializer);

	/**
	 * 음 스케줄을 설정한다. bInLooping이 true이면 LoopSeconds마다 패턴이 반복되고, 아니면 마지막 음 뒤로는
	 * 무음을 렌더하다가 정해진 Duration에서 멈춘다.
	 */
	void ConfigureNotes(TArray<FIGToneNote>&& InNotes, bool bInLooping, float LoopSeconds = 0.0f);
	/** 시퀀스 타이밍은 그대로 두고 작은 피치 드리프트를 적분해서 얹는다. */
	void ConfigurePitchWow(float DepthRatio, float RateHz);
	/**
	 * 방 울림. 음의 합에 피드백 지연 하나를 건다 — 짧은 지연(8~40ms)에 되먹임
	 * 0.3~0.6이면 노크와 타격이 벽 사이에서 되울리는 것처럼 들린다. 되먹임 고리
	 * 안의 저역 필터(Damping 0~1, 클수록 밝음)가 고역부터 죽인다. 최종 합은
	 * 음의 합 × (1 + Mix ÷ (1 − Feedback))을 넘지 않는다. audit_tone_headroom.py가
	 * 이 곱을 같이 센다. 유한 파형은 꼬리가 60dB 죽을 때까지 길어진다.
	 */
	void ConfigureRoomTail(float DelaySeconds, float Feedback, float Damping, float Mix);
	/** 설계된 유한 길이다. 보호된 릴리스 꼬리를 포함한다. */
	float GetConfiguredDurationSeconds() const { return Duration; }
	/** ConfigureNotes가 끝없이 반복되는 패턴을 넣었으면 true. */
	bool IsConfiguredLooping() const { return bLooping; }

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

	/** 편의점 입구의 두 음 딩동 차임. */
	static UIGToneSequenceSoundWave* CreateDoorChime(UObject* Outer);

	/** Short descending squeak for a swinging hinge. 닫힐 때는 오르는 삐걱. */
	static UIGToneSequenceSoundWave* CreateDoorCreak(UObject* Outer, bool bClosing = false);

	/** 물건을 손에 드는 소리: 천·비닐 스침 두 번과 가벼운 툭. */
	static UIGToneSequenceSoundWave* CreatePickupRustle(UObject* Outer);

	/** 이삿짐 상자의 박스 테이프를 한 번에 뜯는다. 끝에서 날개가 툭 선다. */
	static UIGToneSequenceSoundWave* CreatePackingTapeRip(UObject* Outer);

	/** 조율 공구 두루마리 안에서 작은 쇠붙이 둘이 맞닿는다. */
	static UIGToneSequenceSoundWave* CreateToolRollClink(UObject* Outer);

	/** 손전등 슬라이드 스위치. 켤 때는 위로 딸깍, 끌 때는 아래로 둔탁하게. */
	static UIGToneSequenceSoundWave* CreateSwitchClick(UObject* Outer, bool bOn);

	/**
	 * 발에 걸린 가벼운 소품이 바닥이나 벽에 부딪는다. bHollow는 속이 빈 페트병의
	 * 통 울림, 아니면 실내화·골판지의 둔한 톡이다. 발소리 합성(62Hz 뒤꿈치)을
	 * 빌리면 150g짜리 병이 사람 걸음처럼 무겁게 난다.
	 */
	static UIGToneSequenceSoundWave* CreateKickedPropKnock(UObject* Outer, bool bHollow);

	/** 문이 닫혀 자리잡을 때 나는 낮은 쿵 소리. */
	static UIGToneSequenceSoundWave* CreateDoorThud(UObject* Outer);

	/** 잠긴 문의 손잡이가 짧게 덜컹거리는 소리. */
	static UIGToneSequenceSoundWave* CreateLockedRattle(UObject* Outer);

	/**
	 * 그 시간의 공동현관을 민다. 푸시바는 끝까지 들어가는데 문짝이 보이지 않는
	 * 무언가에 둔하게 막히고, 한 번 더 밀어도 같다. 걸쇠 소리가 없는 것이 요점이다 —
	 * 잠긴 게 아니다.
	 */
	static UIGToneSequenceSoundWave* CreateHeldDoorPush(UObject* Outer);

	/** 바코드 스캐너의 삑 소리 하나. */
	static UIGToneSequenceSoundWave* CreateScannerBeep(UObject* Outer);

	/**
	 * 밖에서 누르는 디지털 도어락. 사람 손 박자로 넷, 확인 하나, 그리고 풀리는
	 * 「띠리리릭」과 모터·걸림쇠. 우리나라 현관에서 가장 익숙한 소리다.
	 */
	static UIGToneSequenceSoundWave* CreateDoorlockCode(UObject* Outer, bool bAccepted = true);

	/**
	 * 철문 너머로 들리는 말소리. 단어는 들리지 않고 높낮이와 박자만 온다.
	 * 남녀와 나이는 부르는 쪽이 피치로 정한다. 자막이 말을 맡는다.
	 */
	static UIGToneSequenceSoundWave* CreateDoorMurmur(UObject* Outer);

	/**
	 * 허리춤 열쇠 꾸러미가 걸음마다 부딪는 소리. 짧고 높은 쇳소리 몇 개가 0.3초 안에
	 * 흩어진다. 두 벌을 번갈아 써서 같은 소리가 되풀이되지 않게 한다.
	 */
	static UIGToneSequenceSoundWave* CreateKeyRingJingle(UObject* Outer, bool bSecondVariant);

	/** 관리실 슬리퍼를 끄는 걸음. 발뒤꿈치가 닿고 밑창이 바닥을 쓸며 끌린다. */
	static UIGToneSequenceSoundWave* CreateSlipperScuff(UObject* Outer);

	/** 계산대 확인 삑 소리에 돈통 쿵 소리가 붙는다. */
	static UIGToneSequenceSoundWave* CreateRegisterSound(UObject* Outer);

	/**
	 * 건조한 릴레이 딱 소리 뒤에 고장 난 형광등 안정기의 짧은 120 Hz 울림이 이어진다. 발소리와 따로 둬서
	 * 조명이 꺼질 때 플레이어 뒤에서 나더라도 전기 이벤트로 들린다.
	 */
	static UIGToneSequenceSoundWave* CreateFluorescentBallastSnap(UObject* Outer);

	/**
	 * 401호 닫힌 문 너머로 들리는, 알아들을 수 없는 저음역 라디오 리듬을 루프로 낸다. 단어나 알아볼 만한 사람 목소리를
	 * 합성하지 않고도 이른 아침 기도 방송처럼 들리게 한다.
	 */
	static UIGToneSequenceSoundWave* CreateMuffledPrayerRadio(UObject* Outer);

	/** 거친 골판지 긁는 소리 한 번에 작은 상자가 내려앉는 쿵 소리. */
	static UIGToneSequenceSoundWave* CreateCardboardDrag(UObject* Outer);

	/**
	 * 공구 카트 바퀴 하나가 짧게 굴러 멎는다(§8 0-1). 금 간 캐스터가 한 바퀴 돌
	 * 때마다 딸깍이 나고, 카트가 느려지는 만큼 간격이 벌어진다. 입주 저녁 천장
	 * 너머에서 한 번, 밤3 5층에서 그 카트를 밀 때 한 번 더 난다. 슬래브 차폐
	 * (900Hz)를 지나도 딸깍이 남게 몸통을 저역에 둔다.
	 */
	static UIGToneSequenceSoundWave* CreateToolCartRoll(UObject* Outer);

	/**
	 * 조율 렌치가 콘크리트에 내려앉는다(§8 0-4). 25cm 강철 자루의 굽힘 모드
	 * 780·2150·4210Hz와 나무 손잡이의 둔한 톡. 입주 날 옥상 철문 너머에서는
	 * 차폐가 780Hz 밑만 남기고, 밤3에 렌치를 집을 때는 같은 쇠가 밝게 난다.
	 */
	static UIGToneSequenceSoundWave* CreateTuningWrenchClink(UObject* Outer);

	/** 낮 증거 일지에서 나는 건조한 종이 들림과 손끝 스침. */
	static UIGToneSequenceSoundWave* CreateJournalPageTurn(UObject* Outer);

	/** 문틈을 통과해 복도 타일에 안착하는 얇은 종이 소리. */
	static UIGToneSequenceSoundWave* CreatePaperDoorSlide(UObject* Outer);

	/**
	 * 명랑한 오르골 가게 징글을 루프로 낸다.
	 * PitchSemitones와 TimeScale로 CH02의 일그러진 버전을 만든다. 오디오 컴포넌트 전체 피치를 바꾸면
	 * 두 값이 엮이기 때문에 그렇게 하지 않는다.
	 */
	static UIGToneSequenceSoundWave* CreateStoreJingle(
		UObject* Outer,
		float PitchSemitones = 0.0f,
		float TimeScale = 1.0f);

	/** CH03 침수된 복도의 루핑 베드다. 낮은 물의 질량감에 드문 물방울이 섞인다. */
	static UIGToneSequenceSoundWave* CreateFloodedCorridorWaterBed(UObject* Outer);

	/**
	 * 바닥을 밟는 부드러운 신발 소리. PitchScale이 표면의 성격을 바꾸고(낮을수록 먹먹한 나무,
	 * 높을수록 단단한 타일) Amplitude가 크기를 조절한다.
	 */
	static UIGToneSequenceSoundWave* CreateFootstep(UObject* Outer, float PitchScale, float Amplitude);

	/** 표면별로 만든 발소리다. 게임플레이 소음 크기는 호출자가 적용한다. */
	static UIGToneSequenceSoundWave* CreateSurfaceFootstep(
		UObject* Outer,
		EIGFootstepSurface Surface,
		float VariationPitch,
		float Amplitude = 1.0f);

	/** M-조율: 220 Hz triangle, -30 cents, rising two cents per strike. */
	static UIGToneSequenceSoundWave* CreateTuningMotif(
		UObject* Outer,
		bool bResolvedEndingA);

	/** One M-조율 strike for a newly crossed truth; index rises by two cents. */
	static UIGToneSequenceSoundWave* CreateTuningStrike(
		UObject* Outer,
		int32 ConfirmationIndex);

	/**
	 * M-공동: 44 Hz cavity mass, 180 Hz value noise and sparse water ticks.
	 * 밤3부터 벽 안의 숨과 물 틱이 촘촘해지고, 밤4에는 가는 긴장음이 한 줄 더
	 * 붙는다. 박은 끝까지 없다 — 박이 있는 음악은 추격 하나뿐이다. bFinale은 밤4
	 * 대치의 드론이다. 루프마다 열 번째 진실의 음(220 Hz −12센트)을 한 번 치고
	 * 끝내 맞추지 않는다. 그 음은 엔딩 A의 조율 걸음이 푼다.
	 */
	static UIGToneSequenceSoundWave* CreateCavityDrone(
		UObject* Outer,
		int32 NightIndex = 1,
		bool bFinale = false);

	/**
	 * 118 BPM 추격 루프다. 52 Hz 펄스와 220/223/227 Hz 클러스터로 이뤄진다.
	 * 밤2가 기준이다. 밤1은 튕긴 불협 없이 펄스와 클러스터만 가고, 밤3부터 앞박
	 * 쇳소리와 높은 불협이, 밤4에는 둘째 마디의 반박 펄스와 넷째 불협 줄이 붙는다.
	 */
	static UIGToneSequenceSoundWave* CreateChaseScore(
		UObject* Outer,
		int32 NightIndex = 2);

	/**
	 * 추격이 끝나는 자리에 남는 스탭 하나(§10.2). 클러스터 220/223/227을 한 번
	 * 치고 4초 동안 울린다. 펄스는 없다 — 그건 음악 감독이 먼저 걷는다.
	 */
	static UIGToneSequenceSoundWave* CreateChaseTail(UObject* Outer);

	/** 첫 밤에 잠을 깨우는 짧은 알람음. */
	static UIGToneSequenceSoundWave* CreateAlarmFirstNote(UObject* Outer);

	/** 실패한 통화 시도를 끝내는, 평평하게 내려가는 수화기 삑 소리 두 번. */
	static UIGToneSequenceSoundWave* CreateCallFailTone(UObject* Outer);

	/**
	 * 국내 통화 연결음. 440+480Hz를 1초 울리고 2초 쉰 뒤, 두 번째 신호가
	 * 울리다 받는 딸깍에 끊긴다. 뒤에는 열린 회선의 숨만 남고 목소리는 없다.
	 * 엔딩 B의 05:30, 두 번째 신고.
	 */
	static UIGToneSequenceSoundWave* CreateCallRingback(UObject* Outer);

	/** 계산대 호출벨. 손바닥으로 치는 종 하나의 짧은 타격과 느리게 맥놀이하는 울림. */
	static UIGToneSequenceSoundWave* CreateServiceBellDing(UObject* Outer);

	/** 작은 가전이 꺼질 때 나는 아주 작고 건조한 릴레이 딸깍 소리. */
	static UIGToneSequenceSoundWave* CreateRelayClick(UObject* Outer);

	/**
	 * 두꺼비집 차단기를 손으로 넘기는 소리. 접점이 붙는 딸깍 뒤로 레버가 멈추는
	 * 몸통과 철제 함의 짧은 울림이 온다. 소음 0.55짜리 행동이 22ms 딸깍이면 위층까지
	 * 들린다는 걸 귀로 못 배운다. 새벽 잠금·CCTV·폰은 계속 CreateRelayClick이다.
	 */
	static UIGToneSequenceSoundWave* CreateBreakerThrow(UObject* Outer);

	/** 짐이 든 비닐봉지가 콘크리트에 내려앉는다. 바스락거리다가 병이 부딪친다. */
	static UIGToneSequenceSoundWave* CreatePlasticBagSetDown(UObject* Outer);

	/** 같은 봉지를 모아 들어 올린다. 늘어나는 삐걱 소리와 가벼운 쨍그랑 소리. */
	static UIGToneSequenceSoundWave* CreatePlasticBagLift(UObject* Outer);

	/** 이불 무게가 한 번 내려앉는 소리다. 천 마찰만 있고 숨 리듬은 없다. */
	static UIGToneSequenceSoundWave* CreateClothSettle(UObject* Outer);

	/** 유연한 덕트가 펴지고 환기 팬이 낮은 RPM으로 버틴다. */
	static UIGToneSequenceSoundWave* CreateVentDuctSpinUp(UObject* Outer);

	/**
	 * 멀리 책상 위에서 폰이 진동한다. 패턴은 세 번째 마디가 끝나기 전에 죽는다. 화면은 켜지지 않으니
	 * 소리가 전부다.
	 */
	static UIGToneSequenceSoundWave* CreatePhoneVibrationUnfinished(UObject* Outer);

	// --- The Missing Floor: 위층 사람 ------------------------------

	/** 다섯 새벽 사이 검은 막간에 쓰는, 가까이서 지친 사람이 들이쉬고 내쉬는 루프. */
	static UIGToneSequenceSoundWave* CreateTrappedBreathBed(UObject* Outer);

	/**
	 * 기는 한 걸음: 손바닥이 바닥을 치고 무릎이 끌린다. 끌림 루프 위에 박자마다
	 * 얹는 유한 소리. 장판은 찍찍거리고 타일은 모래가 갈린다. 변주는 피치 배수로.
	 */
	static UIGToneSequenceSoundWave* CreateEntityCrawlStep(UObject* Outer, bool bVinyl);

	/** 위층 사람의 숨. 3.2초 루프, 들이쉬고 목이 울리고 내쉰다. 가까울수록 커진다. */
	static UIGToneSequenceSoundWave* CreateEntityBreathLoop(UObject* Outer);

	/** 어둠이 숨을 들이쉰다. 어둑시니가 나타나는 소리. 목소리가 없는 바람이다. */
	static UIGToneSequenceSoundWave* CreateDarknessInhale(UObject* Outer);

	/** 어둑시니의 숨. 3.6초 루프. 쳐다볼수록 커지게 볼륨은 부르는 쪽이 올린다. */
	static UIGToneSequenceSoundWave* CreateDarknessBreathLoop(UObject* Outer);

	/** 무엇을 들었을 때: 날카롭게 들이쉬고 낮게 으르렁. 조사가 시작되는 소리. */
	static UIGToneSequenceSoundWave* CreateEntityAlertVocal(UObject* Outer);

	/**
	 * 추격 진입(녹음 Stinger_ChaseStart가 없을 때): 손바닥 두 번, 미장 갈라짐,
	 * 끌림 밀물, 저역 타격, 불협 세 줄. 목소리는 없다. 1.5초.
	 */
	static UIGToneSequenceSoundWave* CreateEntityChaseScream(UObject* Outer);

	/** 코앞에서 마주쳤을 때의 스팅어. 타격·저역 낙하·불협 세 줄·잡음 밀물. */
	static UIGToneSequenceSoundWave* CreateCloseCallStinger(UObject* Outer);

	/** 포획 직전의 덮침. 저역과 천 스침, 목소리. 뒤에 드라이 노크 둘이 온다. */
	static UIGToneSequenceSoundWave* CreateCaptureLunge(UObject* Outer);
	static UIGToneSequenceSoundWave* CreateCaptureStruggle(UObject* Outer);

	/**
	 * 압박 층. 36Hz 저역과 2.4kHz 가는 휘파람, 느린 목울림. 6초 루프. 소리 자체는
	 * 작고 오디오 감독이 존재 거리로 볼륨을 올린다 — 14m 밖에서 0, 3m 안에서 1.
	 */
	static UIGToneSequenceSoundWave* CreatePresenceLayer(UObject* Outer);

	/** 건물 소리 넷. 밤 사이 위쪽에서 무작위로 한 번씩 난다. */
	static UIGToneSequenceSoundWave* CreateSettlePipeKnock(UObject* Outer);
	static UIGToneSequenceSoundWave* CreateSettleTimberCreak(UObject* Outer);
	static UIGToneSequenceSoundWave* CreateSettleFarDoorSlam(UObject* Outer);
	static UIGToneSequenceSoundWave* CreateSettlePlasterTick(UObject* Outer);
	/**
	 * 옥상의 전동 드릴. 다섯 번 돌다 멈춘다, 11초. 밤1에 위에서 누가 일한다는
	 * 것을 처음 듣는다 — 목한수의 첫 흔적이고, 밤4의 한 마디를 두 밤의
	 * 노동으로 번다.
	 */
	static UIGToneSequenceSoundWave* CreateCordlessDriverRun(UObject* Outer);

	/**
	 * 샛기둥 벽을 손마디로 일정한 간격에 세 번 천천히 두드린다. 위층 사람의 대기 주기다. 두드리고, 그다음 듣는다.
	 * Muffle01은 닫힌 벽 너머로 재생할 때 접촉 딱 소리를 깎는다(1이면 완전히 묻힌다).
	 */
	static UIGToneSequenceSoundWave* CreateWallKnockTriple(UObject* Outer, float Muffle01 = 0.0f);

	/** 플레이어가 박자를 맞추는 손마디 탭 한 번이다. P4가 이 호출 셋을 모아 리듬을 만든다. */
	static UIGToneSequenceSoundWave* CreateWallKnockSingle(
		UObject* Outer,
		float Muffle01 = 0.0f);

	/**
	 * 가까이 붙은 부드러운 노크 두 번이다. 대답이 닿았을 때 위층 사람이 진정해서 돌려주는 답이고,
	 * 포획된 플레이어가 마지막으로 듣는 소리이기도 하다.
	 */
	static UIGToneSequenceSoundWave* CreateWallKnockReply(UObject* Outer);

	/**
	 * 가족의 신호다. 둘, 쉬고, 하나 — 「문 열어, 나야.」 플레이어의 P4 답이고, 먹먹해진 채 샛기둥을
	 * 통해 돌아오는 답이기도 하다.
	 */
	static UIGToneSequenceSoundWave* CreateAnswerKnockPattern(
		UObject* Outer,
		float Muffle01 = 0.0f);

	/**
	 * 위층 사람의 기어가는 소리를 루프로 낸다. 손바닥을 짚고, 천과 무게가 콘크리트 위를 길고 건조하게 끌고,
	 * 석고 모래알이 꼬리를 남긴다. 볼륨은 이동 속도를 따라가서 무음이면 가만히 있다는 뜻이다.
	 *
	 * 끌림 2종 (§10.3): 콘크리트는 모래알이 까슬하고 낮게 깔린다. 장판은 몰탈 위의 얇은 비닐이라
	 * 낮은 울림이 빠지고 더 높게 쉬익거리며, 천이 붙었다 미끄러지는 자리에서 끽 소리가 난다.
	 * 위층 사람이 어느 바닥에 있는지는 어디에 있는지를 말해 주는 사실이어서, 둘 다 익힌 플레이어는
	 * 위층 사람이 안으로 들어오는 걸 듣는다.
	 */
	static UIGToneSequenceSoundWave* CreateEntityDragLoop(
		UObject* Outer,
		bool bVinyl = false);

	/**
	 * 굳은 석고 껍질이 내려앉는 소리로, 마르고 가는 금 두세 번이다.
	 * 위층 사람이 움직임을 멈추고 들으려 할 때 낸다.
	 */
	static UIGToneSequenceSoundWave* CreatePlasterSettle(UObject* Outer);

	/**
	 * 분진 낙하 (§10.3, 값은 §21.3이 고정) — 위층 사람이 끌고 가다 이음매에서 긁어낸 고운 가루가 0.90초에
	 * 걸쳐 타일 위로 체에 걸러지듯 떨어진다. 일부러 게임에서 가장 얇은 큐로 만들었다. 6 kHz 하이패스를 건
	 * 광대역 쉬익 소리에 지수 감쇠를 주고, 저주파는 전혀 넣지 않는다. 가루에는 질량이 없다. 더 낮은 소리가
	 * 들어가면 벽 자체가 움직이는 소리(CreatePlasterSettle)나 떨어지는 파편(미장 갈라짐)이 돼 버린다.
	 *
	 * 순수한 고주파라서 오히려 먹힌다. §10.2 듣기 구간이 저음을 6 dB 깎는데, 이 큐는 다른 모든 걸 삼키는
	 * 그 더킹을 견뎌서, 위층 사람이 여기 있다가 아니라 여기를 지나갔다고 말하는 유일한 큐다.
	 * BUS_ENTITY를 타므로 §10.4 리버브가 이 가루 소리가 두 층 위인지 이 복도인지 알려 준다.
	 */
	static UIGToneSequenceSoundWave* CreatePlasterDustFall(UObject* Outer);

	/**
	 * 석고 판재 더미가 넘어져 바닥을 친다(비트 2-5). 판면이 바닥을 때리는 넓은
	 * 찰싹, 무게가 실린 저역, 판이 우는 대역, 부서진 모서리의 부스러기. 문짝도
	 * 걸쇠도 없다 — 예전 자리의 문 쾅과 손잡이 덜컹은 「누가 문을 닫는다」로
	 * 들렸다. 첫 장과 나머지는 피치로 가른다.
	 */
	static UIGToneSequenceSoundWave* CreateBoardStackFall(UObject* Outer);

	/**
	 * 채널 전환 지직임 (§8 비트 2-2) — 아날로그 브라운관이 동기를 잃었다 찾는 소리.
	 *
	 * bCollapse가 false이면 0.35초의 획득이다. 화면이 맞는 동안 쉬익 소리가 잦아든다.
	 * true이면 0.90초의 죽음이다. 쉬익 소리가 부풀고, 동기가 두 번 찢어지고, 그다음은 아무것도 없다.
	 * 이 채널은 한 번 죽으면 다시 누를 수 없으니, 돌아올 수도 있는 끊김이 아니라 끝처럼 들려야 한다.
	 *
	 * 험이 60 Hz인 건 건물이 한국 교류 전원을 쓰기 때문이고, 가는 15.734 kHz 선 소리는 이 모니터가 만들어진
	 * NTSC 수평 주파수다. 둘 다 들을 수 있는 플레이어를 위해 넣었다.
	 */
	static UIGToneSequenceSoundWave* CreateCrtChannelSwitch(
		UObject* Outer,
		bool bCollapse);

	/**
	 * 모니터 험 (§8 비트 2-2) — 아무도 말하지 않을 때 켜진 브라운관이 내는 소리다. 60 Hz 교류 험과 그 배음,
	 * 숨결 같은 쉬익 소리, 선 소리. 아주 조용하다. 채널 5가 떠 있는 동안에만 재생하는 건 일부러 그렇게 했다.
	 * 4분할 모니터는 밤새 조용했으니, 화면과 함께 험이 들어오는 게 이 입력이 전에는 켜진 적이 없다는 걸
	 * 귀로 확인해 준다.
	 *
	 * 루프가 아니라 비트 길이에 맞춰 만든다. 이 신스의 음 엔벨로프는 루프 지점에서 늘 0으로 돌아가고,
	 * 1초에 한 번 맥동하는 험은 험이 없는 것보다 나쁘기 때문이다. TotalSeconds는 화면이 떠 있는 구간과
	 * 붕괴를 모두 덮어야 한다. 그래야 브라운관이 천천히 어두워지는 끝이 찢어지는 노이즈 밑에 놓인다.
	 */
	static UIGToneSequenceSoundWave* CreateCrtChannelBed(
		UObject* Outer,
		float TotalSeconds);

	/**
	 * 배관 수류, 원근 4단 (§21.3) — 마감된 벽 뒤에서 돌아가는 입상관 소리.
	 *
	 * DistanceStep 0..3은 물이 건물을 얼마나 통과해 왔는지다. 대역폭은 5000 / 2400 / 1100 / 480 Hz다.
	 * 구조물은 로우패스 필터이므로 이 단계가 곧 거리이고, 플레이어는 설명 없이도 그걸 읽는다.
	 * 가까운 물에는 똑딱 소리가 들리고 먼 물은 웅웅거릴 뿐이다. 루프.
	 */
	static UIGToneSequenceSoundWave* CreatePipeWaterFlow(
		UObject* Outer,
		int32 DistanceStep);

	/**
	 * 옥상 물탱크의 출렁임 — 강판 안에서 2톤이 아주 느리게 오간다.
	 *
	 * 배관 수류와 다른 소리다. 관 속의 물은 계속 흐르지만 탱크의 물은
	 * 밀렸다가 돌아오며, 돌아오는 끝에서 벽을 한 번 친다. 주기가 4초를
	 * 넘는 것이 요점이다 — 이 느림이 「가득 차 있다」는 뜻이고, 그것이
	 * §13의 「물 2톤 옆의 갈증」을 만든다. Looping.
	 */
	static UIGToneSequenceSoundWave* CreateRooftopTankSlosh(UObject* Outer);

	/**
	 * P3가 실제로 묻는 답이다. 속이 찬 벽은 짧게 죽고, 빈 벽은
	 * 길게 운다.
	 *
	 * 공동 벽은 사이에 공기 스프링을 낀 두 겹의 판이고, 이 질량-공기-질량 계가 공진한다. 실제 샛기둥 벽에서
	 * 100~110 Hz 근처로 잰다. 입상관이 구동하면 계속 울린다. 찬 벽에는 공기 스프링이 없어서 같은 가진에도
	 * 거의 바로 죽는다. 이 차이 하나가 퍼즐 전부이고 귀로 들려야 한다. 생각 말풍선은 플레이어가 이미 들은 걸
	 * 확인해 줘야지, 그걸 대신하면 안 된다.
	 */
	static UIGToneSequenceSoundWave* CreateWallCavityResponse(
		UObject* Outer,
		bool bHollow);

	/**
	 * 밸브 개방 (§21.3) — 1.8 kHz 금속 울림에 물이 움직이기 시작하는 1.2초짜리 램프가 붙고, 전체 2.00초다.
	 * ValveIndex 0..2가 직접 만든 휠 세 개(§10.3) 중 하나를 고른다. 큰 휠일수록 낮게 울리고 천천히 찬다.
	 */
	static UIGToneSequenceSoundWave* CreateValveOpen(
		UObject* Outer,
		int32 ValveIndex);

	/**
	 * 망치 임팩트 (§21.3) — 90 Hz 임펄스, 석고 파열, 건물이 대답하는 1.4초, 전체 1.60초다.
	 * StrikeIndex는 §10.3의 세 단계로 파열을 키운다. 처음 몇 번은 판을 멍들게 하고 뒤쪽은 뚫고 지나가는데,
	 * 소리가 어느 쪽인지 말해 줘야 한다.
	 */
	static UIGToneSequenceSoundWave* CreateHammerImpact(
		UObject* Outer,
		int32 StrikeIndex);

	/**
	 * 망치 녹음에 얹는 석고 파쇄 층. 녹음은 머리가 판에 닿는 0.2초뿐이라
	 * 다섯 번이 다 같다. 그 위에 단계만 싣는다 — 1타는 멍, 2~4타는 찢기며
	 * 속이 빈 105Hz 울림, 5타는 판이 통째로 내려앉는 저역과 파편, 가루.
	 * 머리의 저역과 접촉음은 녹음에 있으므로 넣지 않는다. 독립 큐가 아니라
	 * 망치 임팩트의 한 층이다(§21.3.1).
	 */
	static UIGToneSequenceSoundWave* CreateHammerFractureLayer(
		UObject* Outer,
		int32 StrikeIndex);

	/**
	 * 풀이 묻은 벽지를 누르는 고무 이음 롤러. 긴 상하 왕복 두 번과 젖은
	 * 종이 표면, 방향 전환 때의 작은 축 소리를 합성하며 엔딩 C에서만 쓴다.
	 */
	static UIGToneSequenceSoundWave* CreateWallpaperSeamRoller(UObject* Outer);

	/**
	 * 프로타주 문지름 (§21.3) — 흑연을 눕혀서 먹지 대장 위로 끌어, 눌린 글자가 올라올 때까지 문지른다.
	 * 900~4200 Hz 대역 노이즈이고, 홀드가 이어지는 동안 루프한다.
	 *
	 * §5.1은 이것을 발소리의 세 배인 지속 0.25로 친다. 지금까지는 소리가 전혀 없었다. 플레이어는 1.2초 동안
	 * 조용히 문질렀는데 소음 버스는 위층 사람에게 정확한 위치를 알려 주고 있었다. 플레이어가 들을 수 없는 대가는
	 * 플레이어가 고를 수 있는 대가가 아니다.
	 *
	 * 설계는 입력 속도 연동이다. 실제 상호작용은 문지르는 제스처가 아니라 홀드이므로, 홀드 진행도가 세기를
	 * 이끈다. 날짜가 떠오를수록 손길이 집요해진다.
	 */
	static UIGToneSequenceSoundWave* CreateFrottageRub(UObject* Outer);

	/**
	 * 심박 소음화 (§21.3, §5.2) — 자기 몸이 배신하는 소리.
	 *
	 * 스트레스가 0.85를 넘으면 맥박이 플레이어가 머릿속에서 듣는 것이 아니라 방 안의 소리가 되어, 위층 사람이
	 * 3미터 안에서 들을 수 있다(§4.3-5). 그 전환은 이미 소음 버스에 보고되고 있었지만 소리는 똑같아서,
	 * 게임에서 가장 위험한 상태에 표시가 없었다.
	 *
	 * 같은 박자의 평범한 두근두근이고, 6 dB 낮추고 또렷한 윗배음을 뺐다. §21.3의 220 Hz 로우패스인데,
	 * 이 신스가 가산 합성이라 필터링하지 않고 배음을 빼는 쪽으로 구현했다. 공간화해서 재생하므로
	 * §10.4가 복도가 거기에 답하게 한다.
	 */
	static UIGToneSequenceSoundWave* CreateAudibleHeartbeat(
		UObject* Outer,
		float Loudness);

	// --- 없는 층: 유담의 몸 (§21.1 BUS_PLAYER의 「호흡」) --------------------
	//
	// 심박은 있었는데 숨이 없었다. §21.4가 침묵 구간에 「플레이어 호흡만 남긴다」고
	// 적어 둔 그 호흡이다. 녹음(Player_Breath_Scared)이 있으면 그쪽이 먼저고
	// 아래는 폴백이다. 소리를 내는 자리는 UIGStressComponent 하나다.

	/**
	 * 겁먹은 숨의 루프. 4.2초에 숨 둘 — 뒤의 것이 앞의 것보다 급하다. 볼륨은
	 * 스트레스와 숨찬 정도로 오르고, 숨을 참는 동안은 0이다.
	 */
	static UIGToneSequenceSoundWave* CreatePlayerBreathLoop(UObject* Outer);
	/** 놀라서 들이켜는 숨. 참았던 숨을 놓을 때도 이것이다. 0.45초. */
	static UIGToneSequenceSoundWave* CreatePlayerGasp(UObject* Outer);
	/** 추격이 끝났을 때, 아침이 왔을 때 떨리며 내쉬는 숨. 1초. 안도이지 회복은 아니다. */
	static UIGToneSequenceSoundWave* CreatePlayerExhale(UObject* Outer);
	/**
	 * 메뉴 칸을 옮기고 고르는 소리. 나무를 손톱으로 톡 — 고를 때는 둘. 밤의
	 * 세계와 같은 재질이라 화면이 게임 밖으로 튀지 않는다. UI 버스.
	 */
	static UIGToneSequenceSoundWave* CreateMenuTick(UObject* Outer, bool bConfirm);

	// --- 없는 층: 소리로 된 선택적 목격 (§22.3) ---------------------------
	//
	// 이 게임에서 목격은 집어 드는 물건일 필요가 없다. 아래 셋은 귀로만
	// 확인되며, 어느 것도 진실을 열지 않는다.

	/**
	 * 402호 문 너머 — 비어 있는 세대의 공기.
	 *
	 * **없는 것이 내용이다.** 403호의 룸톤에는 늘 냉장고 메인즈 험이
	 * 깔려 있는데 여기에는 그 60·120Hz가 아예 없다. 게임 내내 그 험을
	 * 듣고 산 플레이어만 이 구멍을 알아챈다 — 전기가 끊긴 집이라는 뜻이고,
	 * 두 세대가 정말로 나갔다는 뜻이다.
	 */
	static UIGToneSequenceSoundWave* CreateVacantUnitTone(UObject* Outer);

	/**
	 * 옥상 철문 안쪽 — 실제 바람.
	 *
	 * 목한수는 새벽 소음을 「물탱크 바람 소리」라고 했다(§13). 이 큐의
	 * 쓸모는 반증이다: 바람은 느리게 부풀고 느리게 죽으며, 박자가 없다.
	 * 둘-쉬고-하나를 들어 온 귀에는 같은 소리로 들릴 수가 없다.
	 */
	static UIGToneSequenceSoundWave* CreateRoofDoorGust(UObject* Outer);

	/**
	 * 관리실 안쪽 방 — 방음재 너머로 새는 기계 험.
	 *
	 * 고역이 계란판에 다 먹혀 92Hz와 그 배음만 남는다. 사람이 안 쓰는
	 * 창고에서는 아무것도 돌지 않는다 — §9에서 관리인이 발견되는 방이다.
	 */
	static UIGToneSequenceSoundWave* CreateFoamedRoomHum(UObject* Outer);

	/**
	 * 험 존이 서 있는 자리에서 도는 기계 소리.
	 *
	 * 냉장고·배전반·보일러가 같은 소리로 운다. 셋이 반경과 마스킹을 같이
	 * 쓰는 것과 같은 이유다 — 기계마다 다르게 울면 규칙 하나를 배우는 데
	 * 소리 셋을 외워야 한다.
	 */
	static UIGToneSequenceSoundWave* CreateMachineHumLoop(UObject* Outer);

	// --- 없는 층: 엔딩 에필로그 (§9) ---------------------------------------

	/**
	 * 폴리스라인 테이프가 롤에서 당겨져 풀리는 소리. 몽타주의 첫 소리이며,
	 * 이 장면에서 처음으로 유담이 아닌 사람들이 건물에 들어온다.
	 */
	static UIGToneSequenceSoundWave* CreatePoliceLineTapePull(UObject* Outer);

	/** 들것 바퀴가 복도 타일 이음매를 넘어간다. 네 번, 점점 멀어진다. */
	static UIGToneSequenceSoundWave* CreateGurneyWheels(UObject* Outer);

	/** 현장 사진 셔터 세 번. 미러 슬랩과 얇은 모터 감김. */
	static UIGToneSequenceSoundWave* CreateCameraShutterTriple(UObject* Outer);

	/** 빗자루가 석고 조각을 쓸어 모은다. 마른 알갱이가 앞으로 밀리는 소리. */
	static UIGToneSequenceSoundWave* CreateDebrisSweep(UObject* Outer);

	/**
	 * 에필로그 1의 스코어. M-조율이 이 작품에서 유일하게 끝까지 간다.
	 *
	 * -30센트에서 시작해 여덟 타건에 걸쳐 220 Hz 정음으로 올라오고,
	 * 마지막에 열린 5도(A-E)를 한 번 누른 뒤 놓는다. 게임 내내 닿지
	 * 못하던 음이 여기서만 닿는 것이 §10.1의 계약이다.
	 */
	static UIGToneSequenceSoundWave* CreateEpilogueWorkshopScore(UObject* Outer);

	/**
	 * 에필로그 2의 베드. 크레인 유압의 아주 먼 저역과, 401호 창턱
	 * 라디오에서 새어 나오는 대역 제한 신호. 말은 만들지 않는다.
	 */
	static UIGToneSequenceSoundWave* CreateEpilogueAutumnBed(UObject* Outer);

	/** 열쇠 두 개가 중개사 반납함 철판 바닥에 떨어진다. */
	static UIGToneSequenceSoundWave* CreateKeyDropMetalBox(UObject* Outer);

	/**
	 * 계단 난간을 두 번. 응답 노크와 같은 손이지만 벽이 아니라 강관이라
	 * 저역 대신 금속 배음이 남는다. 이 게임의 마지막 입력의 소리다.
	 */
	static UIGToneSequenceSoundWave* CreateRailingKnockTwo(UObject* Outer);

	/**
	 * §5.5 기록되지 않는 시간 — 폰 녹음이 자기 스피커로 재생되는 소리.
	 *
	 * 캡처한 오디오가 아니라 녹음 로그에서 만든다(§14). 그래서 침묵이 정확하다. 억제된 이벤트는 음을 하나도
	 * 넣지 않고 그 길이만 지나간다. 노크가 있던 자리에 정확히 그 길이만큼의
	 * 무음. 빈 구간 위에 페이드나 크로스페이드를 걸지 않는다. 편집 자국은 부재와는 다른, 훨씬 약한 발상이다.
	 *
	 * 전부 400 Hz 위에 있다. 폰 스피커에는 저음이 없으니 녹음이라는 게 들리고, 58~80 Hz에 있는 노크는
	 * 규칙이 통과시켰더라도 거기서 살아남을 수 없었다.
	 */
	static UIGToneSequenceSoundWave* CreateRecordingPlayback(
		UObject* Outer,
		const TArray<struct FIGRecordedSound>& Sounds);

private:
	friend class AIGAudioPresentationProbe;
	/** 상태가 있는 파형(BandNoise·Pluck)의 음별 작업 기억. 렌더 스레드만 만진다. */
	struct FNoteRenderState
	{
		float FilterLow = 0.0f;
		float FilterBand = 0.0f;
		TArray<float> Delay;
		int32 DelayIndex = 0;
		double LastNoteTime = -1.0;
		uint32 NoiseState = 0u;
	};

	static float EvaluateWaveform(EIGToneWaveform Waveform, float FrequencyHz, double NoteTimeSeconds);
	float EvaluateStatefulWaveform(
		const FIGToneNote& Note, FNoteRenderState& State, double NoteTimeSeconds, int32 NoteIndex);
	static float EvaluateEnvelope(const FIGToneNote& Note, float NoteProgress01);

	// ConfigureNotes 뒤에는 바뀌지 않는다. 오디오 렌더 스레드에서 읽는다.
	TArray<FIGToneNote> Notes;
	int64 LoopSampleCount = 0;
	int64 TotalSampleCount = 0;
	float PitchWowDepthRatio = 0.0f;
	float PitchWowRateHz = 0.0f;
	int32 TailDelaySamples = 0;
	float TailFeedback = 0.0f;
	float TailDamping = 1.0f;
	float TailMix = 0.0f;

	// 렌더 스레드가 소유하는 샘플 커서와 작업 메모리.
	uint64 GeneratedSampleCount = 0;
	TArray<FNoteRenderState> NoteStates;
	TArray<float> TailBuffer;
	int32 TailIndex = 0;
	float TailLow = 0.0f;
};
