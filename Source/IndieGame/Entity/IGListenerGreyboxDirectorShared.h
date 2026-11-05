#pragma once

// IGListenerGreyboxDirector의 세 .cpp(본체, Probe, Capture)가 같이 쓰는 상수와 도우미.
// 이 감독의 구현 파일 말고 다른 곳에서 부르지 않는다.

namespace IGListenerGreybox
{
	// 복도를 세운 것과 같은 상수를 쓴다. 이제 주석이 아니라 코드가 그렇다.
	constexpr float FourthFloorZ = AIGPrologueWorldScene::FourthFloorZ;

	/** 303호 쪽지가 붙은 낮. 저장에 남는다. 첫 쪽지는 입주 날부터 붙어 있다. */
	const FName Note303SecondBeat(TEXT("Day.Note303.Second"));
	const FName Note303ThirdBeat(TEXT("Day.Note303.Third"));
	/** 눈 감는 새벽 화면이 걷히고 이만큼 뒤에 문 밖에서 쪽지 붙이는 소리가 난다. */
	constexpr float Note303PostedSoundSeconds = 9.0f;
	/** 정우와 나눈 낮 대화. 저장에 남는다. 이름은 첫째 낮에 알게 된다. */
	const FName JeongwooIntroBeat(TEXT("Day.Jeongwoo.Intro"));
	const FName JeongwooGuestBeat(TEXT("Day.Jeongwoo.Guest"));
	/** 정우가 오토바이에 앉았는지 다시 보는 간격. 오토바이는 유담이 안 볼 때 바뀐다. */
	constexpr float JeongwooPollSeconds = 1.0f;
	/** 셋째 낮의 303호. 마지막 신고 속말 뒤 이만큼 지나 303호 문을 나선다. */
	constexpr float StairNeighborDelaySeconds = 8.0f;
	constexpr float StairNeighborPollSeconds = 1.0f;
	/** 세 줄을 다 볼 만큼은 서 있다가 말이 끝나면 내려간다. 줄이 밀려도 이만큼 지나면 간다. */
	constexpr double StairNeighborMinTalkSeconds = 10.0;
	constexpr double StairNeighborMaxTalkSeconds = 18.0;
	/** 내려가기 시작하고 이만큼 뒤에 유담이 속으로 되뇐다. */
	constexpr double StairNeighborThoughtDelaySeconds = 3.0;
	/** 차체 중심 바닥에서 앉은 기사의 가슴까지. */
	constexpr float JeongwooChestHeight = 105.0f;
	/** 차체 중심 바닥에서 앉은 기사의 입까지. 정우의 목소리가 여기서 난다. */
	constexpr float JeongwooMouthHeight = 140.0f;
	/** 계단에 선 303호의 발에서 입까지. */
	constexpr float StairNeighborMouthHeight = 140.0f;
	/** 정우에게 말을 건 뒤 다시 받기까지. 나린의 호출벨과 같은 식이다. */
	constexpr double JeongwooTalkCooldownSeconds = 6.0;
	/**
	 * 마주 서서 나누는 낮 대화. 이 거리 밖으로 나가면 남은 말은 따라오지 않는다. 정우와
	 * 나린의 말은 접어 두었다가 다시 말을 걸면 끊긴 데부터 잇는다.
	 */
	constexpr float TalkEarshotRadius = 900.0f;
	const FName JeongwooTalkContext(TEXT("Day.Jeongwoo.Talk"));
	const FName StairNeighborTalkContext(TEXT("Day.Neighbor303.Talk"));
	/** 303호의 마지막 말(작년 여름에도 났다)을 끝까지 들었다. 뒤따르는 혼잣말이 이걸 본다. */
	const FName StairNeighborHeardBeat(TEXT("Day.Neighbor303.Heard"));
	/** 황순금이 한 번씩 하는 말. 입주 저녁의 어둠 이야기와 둘째 낮의 손 있는 날. */
	const FName HwangWarningBeat(TEXT("Arrival.HwangWarning"));
	const FName HwangSonDayBeat(TEXT("Day.Hwang.SonDay"));
	/** 첫째 밤 옥상 드릴의 까닭을 401호가 말해 준 낮. 한 번만. */
	const FName HwangDrillBeat(TEXT("Day.Hwang.Drill"));
	/** 셋째 낮 계단에서 303호와 마주쳐 말을 나눴다. */
	const FName StairNeighborBeat(TEXT("Day.Neighbor303.Stairs"));
	/** 403호 안(욕실까지). 쪽지 붙이는 소리는 여기서만 들려준다. */
	const FBox Unit403Earshot(
		FVector(-190.0f, -235.0f, FourthFloorZ - 20.0f),
		FVector(410.0f, 235.0f, FourthFloorZ + 230.0f));
	constexpr float EntityHalfHeight = 58.0f;
	// 403호 냉장고 험. §5.1의 첫 마스킹 주머니다. 자리는 냉장고에게
	// 묻는다 — 좌표를 여기 다시 적으면 냉장고만 옮겨지고 험은 옛
	// 자리에 남는다. 기계 몸통 한가운데 높이만 여기서 정한다.
	constexpr float FridgeHumHeightOffset = 60.0f;
	constexpr float FridgeHumRadius = 200.0f;
	constexpr float FridgeHumMasking = 0.2f;

	// §5.1의 세 번째 험. 복도 동쪽 끝 설비 벽장이고, 자리는 벽장에게 묻는다.
	// 반경과 마스킹은 다른 둘과 같아야 한다 — 기계마다 다르면 플레이어가
	// 배운 「기계 옆이 안전하다」가 기계마다 다른 규칙이 된다.
	constexpr float BoilerHumRadius = 200.0f;
	constexpr float BoilerHumMasking = 0.2f;

	constexpr float SetupRetryIntervalSeconds = 0.3f;
	constexpr float SetupGiveUpSeconds = 6.0f;
	constexpr float ProbePollSeconds = 0.25f;

	/**
	 * 낮의 밤 베드. 안정기 떨림과 벽 사이 공기는 그 시간의 소리라서 낮에는
	 * 거의 없어야 한다 — 세계가 멀쩡하다는 감각은 낮의 몫이다(§10.2). 0이
	 * 아닌 것은 녹음 베드 위에 얹힌 두 번째 복도 공기가 통째로 빠지면 낮이
	 * 진공이 되기 때문이다.
	 */
	constexpr float NightBedDayScale = 0.22f;
	/**
	 * 밤1 여는 시각표(§8 0-5, 1-1). 기준은 깨는 순간이다. 카드(4.2초)와 알람이
	 * 먼저이고, 카드가 걷힌 뒤에야 천장이 세 번 두드린다. 카드 밑에서 나는
	 * 소리는 아무도 보지 못한다.
	 */
	constexpr float NightOneCeilingKnockSeconds = 4.6f;
	/** 천장 노크가 시작되고 이만큼 뒤에 같은 자리가 끌린다. 노크 셋(2.6초)이 먼저 끝난다. */
	constexpr float NightOneDragDelaySeconds = 4.6f;
	constexpr float NightOneDragSeconds = 1.35f;
	/** 첫 밤, 노크가 멎고 손이 머리맡을 더듬는다. 노크 기준 초, 그리고 딸깍까지. */
	constexpr float NightOneTorchReachSeconds = 1.9f;
	constexpr float NightOneTorchClickSeconds = 0.6f;
	/** 끌림이 시작되고 이만큼 뒤에 유담이 천장을 보며 한 줄 생각한다. */
	constexpr float NightOneTopFloorThoughtSeconds = 1.5f;

	/**
	 * 밤1 결론(§8 1-6). T1이 맞물리면 조율음이 먼저 울리고, 그 뒤에 위에서
	 * 안정기가 켜진다. 그 뒤로도 밤은 이어진다 — 위에서 켜진 것을 직접 확인하고,
	 * 403호 침대에서 아침까지 쉬기로 밤을 끝낸다.
	 */
	constexpr float NightOneBallastCueSeconds = 1.4f;
	constexpr float NightOneRealizationSeconds = 2.6f;

	/**
	 * 밤2~4를 여는 소리(§8 2-1·3-1·4-1). 밤2는 NightTwoBeats가 6초에 현관문을
	 * 두드린다. 위층 사람이 문 앞에 세워지기 전까지 복도 첫 칸에 붙들어 두는 한도.
	 */
	constexpr float NightTwoDoorHoldSeconds = 6.75f;
	/** 밤3·밤4와 문 비트를 다 쓴 되풀이 밤2를 여는 소리. 카드(4.2초)가 걷힌 뒤다. */
	constexpr float NightOpeningSettleSeconds = 6.0f;
	/** 밤3 옥상 철문의 문짝 가운데. 둘째 돌풍(1.65초)이 부풀 때 문이 덜컹인다. */
	const FVector NightThreeRoofGate(-277.5f, 220.0f, 1300.0f);
	constexpr float NightThreeRoofRattleSeconds = 1.8f;
	/**
	 * 밤4. 드릴(10.9초)이 멎고 조금 뒤 5층 바닥의 발소리 넷이 철문 쪽으로 가고
	 * 문이 닫힌다. 발소리 자리는 벽 앞에서 5층 철문 안쪽까지다.
	 */
	constexpr float MokLeavesAfterDrillSeconds = 11.6f;
	constexpr float MokStepSpacingSeconds = 0.55f;
	constexpr int32 MokStepCount = 4;
	const FVector MokStepsFrom(236.0f, 660.0f, 1205.0f);
	const FVector MokStepsTo(140.0f, 480.0f, 1205.0f);
	const FVector MokAnnexDoor(130.0f, 452.5f, 1300.0f);
	/** 드릴이 멎은 직후의 한 줄. 요구서의 일곱 시와 지금의 네 시 반. */
	constexpr float NightFourDrillThoughtSeconds = 11.9f;
	const FName NightFourDrillBeat(TEXT("Night4.MokDrill"));

	/** 공동현관을 민 독백이 뜨고 폰을 꺼내 걸어 보기까지. 소리가 글보다 먼저다. */
	constexpr float NoSignalDelaySeconds = 2.0f;
	const FName NoSignalBeat(TEXT("Hour.NoSignal"));

	/**
	 * 1-7. 밤1을 채운 낮, 401호 문을 등지고 지나가면 문이 조금 열렸다 닫힌다.
	 * 문짝은 움직이지 않는 증거라 보고 있을 때는 열지 않는다. 소리는 복도 쪽
	 * 문면에서 낸다 — 공유 월드에서 401호 문 안쪽은 403호 방이다.
	 */
	const FName HwangPeekBeat(TEXT("Night1.HwangPeek"));
	const FVector HwangPeekDoor(-140.0f, -246.0f, 1010.0f);
	/**
	 * 황순금의 목소리가 나는 자리. 401호 문면 복도 쪽의 입 높이다. 공유 월드에서 문 안쪽은
	 * 403호 방이라 라디오처럼 문 앞에 두고, 문이 닫혀 있으면 필터로 문짝을 씌운다.
	 */
	const FVector Hwang401VoiceLocation(-150.0f, -246.0f, 1045.0f);
	constexpr float HwangPeekPollSeconds = 0.5f;
	constexpr float HwangPeekMinDistance = 120.0f;
	constexpr float HwangPeekMaxDistance = 700.0f;
	/** 문을 보고 있지 않다: 시선과 문 방향의 내적이 이보다 작다. */
	constexpr float HwangPeekFacingDot = 0.2f;
	constexpr float HwangPeekLineSeconds = 0.9f;
	constexpr float HwangPeekCloseSeconds = 3.6f;
	/**
	 * 문이 열려 있는 동안 시선을 보는 간격. 내적 0.2는 문이 화각 밖에 있을
	 * 때라, 돌아보는 도중에 닫히는 소리가 먼저 난다.
	 */
	constexpr float HwangPeekScenePollSeconds = 0.1f;
	/** 걸쇠와 문 열리는 소리(0.6~0.7초)가 거의 다 난 뒤에야 닫을 수 있다. */
	constexpr float HwangPeekMinOpenSeconds = 0.5f;

	/**
	 * 신고 뒤의 낮, 황순금에게 벽의 대답을 전하는 첫 노크. 대화 줄이 빌 때까지
	 * 기다리되, 문 앞을 떠나거나 너무 오래 걸리면 접고 다음 노크에 넘긴다.
	 */
	const FName HwangPermissionBeat(TEXT("Day.Hwang.Permission"));
	constexpr float HwangPermissionPollSeconds = 0.25f;
	constexpr float HwangPermissionMaxWaitSeconds = 45.0f;
	constexpr float HwangPermissionReach = 400.0f;

	/**
	 * 콜드 오픈(§8 0-1, §26.2). 검은 화면에서 계약서가 놓인 방이 먼저 드러나고,
	 * 위에서 바퀴 하나가 구르다 멎은 뒤에 제목이 선다. 카드가 먼저 오면 소리가
	 * 카드 밑에 묻힌다. 제목은 페이드인까지 4.3초 안에 선다.
	 */
	constexpr float ArrivalOpeningFadeSeconds = 1.2f;
	constexpr float ArrivalCasterRollSeconds = 1.5f;
	constexpr float ArrivalTitleCardSeconds = 3.6f;
	/** 옥상 자물쇠를 흔들고 이만큼 뒤, 철문 너머에서 쇠붙이가 내려앉는다. */
	constexpr float ArrivalRoofClinkSeconds = 1.5f;

	/**
	 * 401호 라디오의 자리. 문짝 바로 앞 복도 쪽, 귀를 댈 높이다. 공유 월드에서
	 * 401호 문 안쪽은 403호 방이라 소리를 문 너머에 두면 방 안에서 들린다.
	 * 문 앞에 두고 필터로 철문을 씌운다.
	 */
	const FVector Unit401PrayerLocation(-150.0f, -244.0f, 1030.0f);
	constexpr float Unit401PrayerVolume = 0.46f;
	/** 지나가며 듣는 크기. 귀를 대면 페이더가 1까지 오른다. */
	constexpr float Unit401PrayerDayLevel = 0.3f;
	constexpr float Unit401PrayerDoorLowPassHz = 1200.0f;

	/** 402호 메모와 문 안의 정적을 한데 묶는 한 줄. 에필로그의 냉장고 문장이 이것을 되받는다. */
	inline FText Unit402VacancyHeardThought()
	{
		return NSLOCTEXT(
			"IGMissingFloor",
			"Unit402VacancyThought",
			"메모는 붙어 있는데, 안에서 냉장고 소리도 안 나네.");
	}

	/** 닫힌 401호 문 너머로 하는 황순금의 말. 녹음이 있으면 문짝이 고역을 먹은 목소리로 난다. */
	inline void SayThroughUnit401Door(const UObject* Context, const FText& Speaker, const FText& Line)
	{
		IGVoice::Say(Context, Speaker, Line, FIGDialogueScope(), []() { return Hwang401VoiceLocation; },
			IGVoice::ESource::PersonThroughDoor);
	}
}

namespace IGListenerGreybox
{
	/**
	 * 나린과 인사를 나눈 뒤다. 뒤편 안내문을 먼저 읽고 와도 자기소개가 먼저다.
	 * 누구 동생인지도 모르는 사람에게 「오빠분이 부탁했다」고 말하면 안 된다.
	 * 입주가 끝나야 밤이 오므로 밤 번호가 있으면 이미 만난 것이다.
	 */
	inline bool HasMetNarin(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.GetNightIndex() > 0
			|| Narrative.HasBeatPlayed(FName(TEXT("Arrival.Store")));
	}

	/** 뒤편 택배 안내문을 읽었고 아직 그 얘기를 하지 않았다. */
	inline bool IsNarinDeliveryTalkDue(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return HasMetNarin(Narrative)
			&& Narrative.HasBeatPlayed(FName(TEXT("Neighborhood.Delivery")))
			&& !Narrative.HasBeatPlayed(FName(TEXT("Neighborhood.DeliveryDiscussed")));
	}

	/**
	 * 낮3(밤 번호 2), 관리실 대장을 보고 온 다음 날에 한 번. 입주 날 잠겨 있던
	 * 옥상 문을 묻는다. 질문과 대답이 이 한 조건을 같이 봐야 짝이 맞는다.
	 */
	const FName NarinRoofBeat(TEXT("Day3.NarinRoof"));

	/**
	 * 둘째 낮에 한 번. 실종 단서가 아니라 단골이던 오빠의 버릇을 듣는다(§16.1).
	 * 우유는 늘 두 개였고, 하나는 동생 몫이었다.
	 */
	const FName NarinMilkBeat(TEXT("Day2.NarinMilk"));
	inline bool IsNarinMilkTalkDue(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.GetNightIndex() == 1
			&& !Narrative.HasBeatPlayed(NarinMilkBeat);
	}
	/**
	 * 택배 얘기를 들은 뒤 한 번. 유담이 찾아간 기록을 묻고, 나린이 포스에서 찾아 뽑아 준다.
	 * 둘이 같이 확인한 이 종이가 뒤의 진술로 이어진다.
	 */
	const FName NarinReceiptBeat(TEXT("Neighborhood.ParcelLedger"));
	const FName NarinReceiptTakenBeat(TEXT("Neighborhood.ParcelReceipt"));
	/** 영수증 장면의 나린 대사와 단말기·출력 자막의 사건 이름. */
	const FName StoreReceiptContext(TEXT("Store.Receipt"));
	/** 영수증 장면 밖에서 계산대를 사이에 두고 나누는 말. */
	const FName StoreCounterTalkContext(TEXT("Store.CounterTalk"));
	/** 계산대 가운데(손님이 서는 앞쪽 가장자리 근처). 포스와 프린터 자리는 AIGStoreClerk가 갖는다. */
	const FVector StoreCounterCenter(2600.0f, -230.0f, 100.0f);
	/**
	 * 가게 안 바닥. 서쪽 유리와 자동문(X 2405..2413), 동쪽 벽 X 3120, 남북 벽 Y -830·-40
	 * (IGPrologueWorldScene::BuildStore). 자동문 문턱을 넘어서야 안이다.
	 */
	const FBox StoreInterior(FVector(2420.0f, -820.0f, -100.0f), FVector(3110.0f, -50.0f, 400.0f));
	/** 계산대 안에 선 나린의 입 높이. 녹음된 말은 여기서 난다. */
	const FVector NarinVoiceLocation(2590.0f, -128.0f, 158.0f);
	/** 나린의 말이 끝났다는 알림이 오지 않는 실행(화면 없는 검사)에서 다음 단계로 넘어가기까지. */
	constexpr float StoreReceiptFallbackSeconds = 16.0f;
	constexpr float StoreReceiptFoundFallbackSeconds = 12.0f;
	/** 화면이 그려지는 판에서 나린의 말이 아직 줄에 있으면 이만큼 더 기다린다. */
	constexpr float StoreReceiptFallbackRetrySeconds = 4.0f;
	inline bool IsNarinReceiptTalkDue(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.HasBeatPlayed(FName(TEXT("Neighborhood.DeliveryDiscussed")))
			&& !Narrative.HasBeatPlayed(NarinReceiptBeat);
	}
	inline bool IsNarinRoofTalkDue(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.GetNightIndex() == 2
			&& Narrative.IsPuzzleSolved(FName(TEXT("P2")))
			&& !Narrative.HasBeatPlayed(NarinRoofBeat);
	}
}

namespace IGListenerGreybox
{
	// 05:30 신고 뒤의 문자 줄기(§1 밤3 이후 현실 대응). 단계마다 저장되는 비트로
	// 기억해야 새벽 자동 저장 직후에 끈 게임도 빠진 문자부터 다시 받는다.
	const FName ReportSentBeat(TEXT("Night3.ReportSent"));
	const FName ReportReceiptBeat(TEXT("Night3.ReportReceipt"));
	const FName SiteCheckBeat(TEXT("Night3.SiteCheck"));
	const FName EvictionPhotoBeat(TEXT("Day.EvictionPhoto"));
	const FName EvictionDeadlineBeat(TEXT("Day.EvictionDeadline"));
	constexpr float ReportLanePollSeconds = 0.25f;
	/** 새벽 암전 뒤 「문이 열린다. 아침이다.」가 먼저 줄에 서도록 기다리는 시간. */
	constexpr float ReportDawnLeadSeconds = 2.4f;
	/** 접근성 배율 2배에서 새벽 독백과 보낸 문자가 다 지나가는 시간보다 길다. */
	constexpr float ReportLaneMaxWaitSeconds = 24.0f;
	/** 앞의 말이 사라지고 첫 문자가 뜨기까지 한 숨. */
	constexpr float ReportLeadGapSeconds = 0.5f;
	/** 보낸 문자가 사라지고 접수 문자가 오기까지. */
	constexpr float ReportReceiptGapSeconds = 1.4f;
	/** 접수 문자 뒤 경찰의 출동 문자까지. */
	constexpr float SiteCheckGapSeconds = 12.0f;
	/** 출동 문자를 보낸 회차. 목표 줄이 「옥상에서 경찰 만나기」로 바뀐다. */
	const FName SiteCheckDispatchBeat(TEXT("Night3.SiteCheckDispatched"));
	/** 출동 문자 뒤 두 사람이 옥상 계단 밑에 나타나기까지. 유담이 먼저 올라갈 만큼. */
	constexpr float SiteCheckArriveSeconds = 35.0f;
	/** 다시 불러온 게임은 문자 없이 조금 뒤에 온다. */
	constexpr float SiteCheckResumeSeconds = 8.0f;
	constexpr float SiteCheckPollSeconds = 0.5f;
	/** 확인이 끝나고 요구서 차례를 보기까지. 관리인이 옥상에서 내려올 시간이다. */
	constexpr float SiteCheckAfterSeconds = 12.0f;
	/** 현장 확인 문자 뒤 요구서가 붙기까지. 경찰이 다녀간 것을 관리인도 봤다. */
	constexpr float EvictionPostGapSeconds = 7.0f;
	/** 403호로 돌아오기를 기다리며 다시 보는 간격. */
	constexpr float EvictionPostPollSeconds = 0.5f;
	/** 사진 문자와 마지막 한 줄 사이. */
	constexpr float EvictionDeadlineGapSeconds = 0.4f;
	/** 문자가 다 오기 전에 누우려 했으면 이보다 오래 쉬지 않는다. */
	constexpr float ReportRushedGapSeconds = 0.8f;

	enum class EFirstReportText : uint8
	{
		None,
		Sent,
		Receipt,
		SiteCheck,
		EvictionPosted,
		EvictionPhoto,
		EvictionDeadline,
	};

	/** 지금 받을 차례인 신고 문자. 받을 것이 없으면 None이다. */
	static EFirstReportText NextFirstReportText(
		const UIGMissingFloorNarrativeSubsystem& Narrative,
		const AIGMissingFloorNightFourDirector* NightFourDirector)
	{
		if (Narrative.GetNightIndex() != 3
			|| !Narrative.WasFirstReportMade()
			|| !Narrative.HasTruth(EIGMissingFloorTruth::WaitingForAnAnswer))
		{
			return EFirstReportText::None;
		}
		if (!Narrative.HasBeatPlayed(ReportSentBeat))
		{
			return EFirstReportText::Sent;
		}
		if (!Narrative.HasBeatPlayed(ReportReceiptBeat))
		{
			return EFirstReportText::Receipt;
		}
		if (!Narrative.HasBeatPlayed(SiteCheckBeat))
		{
			return EFirstReportText::SiteCheck;
		}
		if (NightFourDirector && !NightFourDirector->IsEvictionNoticePosted())
		{
			return EFirstReportText::EvictionPosted;
		}
		// 여기부터는 요구서를 읽은 뒤의 일이다.
		if (!Narrative.HasSource(
			EIGMissingFloorTruth::StillCoveringIt,
			EIGMissingFloorSource::EvictionWarning))
		{
			return EFirstReportText::None;
		}
		if (!Narrative.HasBeatPlayed(EvictionPhotoBeat))
		{
			return EFirstReportText::EvictionPhoto;
		}
		if (!Narrative.HasBeatPlayed(EvictionDeadlineBeat))
		{
			return EFirstReportText::EvictionDeadline;
		}
		return EFirstReportText::None;
	}

	/** 문자가 잠시 멎어도 요구서를 읽고 후속 신고를 마치기 전에는 밤4로 가지 않는다. */
	inline bool HasCompletedFirstReportDay(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.WasFirstReportMade()
			&& Narrative.HasBeatPlayed(ReportSentBeat)
			&& Narrative.HasBeatPlayed(ReportReceiptBeat)
			&& Narrative.HasBeatPlayed(SiteCheckBeat)
			&& Narrative.HasSource(
				EIGMissingFloorTruth::StillCoveringIt,
				EIGMissingFloorSource::EvictionWarning)
			&& Narrative.HasBeatPlayed(EvictionPhotoBeat)
			&& Narrative.HasBeatPlayed(EvictionDeadlineBeat);
	}

	/** 화면에 대사가 떠 있거나 줄을 서 있다. */
	inline bool IsDialogueLaneBusy(const UWorld* World)
	{
		const APlayerController* Controller = World
			? World->GetFirstPlayerController()
			: nullptr;
		const AIGHorrorHUD* Hud = Controller
			? Cast<AIGHorrorHUD>(Controller->GetHUD())
			: nullptr;
		return Hud && !Hud->IsDialogueLaneIdle();
	}

	/**
	 * 요구서의 「내일 오전 7시」를 본 회차인가. 담당자에게 보낸 사진 문자가
	 * 그 시각을 적고, 요구서를 읽으면 단서 기록의 요구서 항목에도 남는다.
	 */
	inline bool KnowsEvictionDeadline(const UIGMissingFloorNarrativeSubsystem& Narrative)
	{
		return Narrative.HasBeatPlayed(EvictionPhotoBeat)
			|| Narrative.HasSource(
				EIGMissingFloorTruth::StillCoveringIt,
				EIGMissingFloorSource::EvictionWarning);
	}
}
