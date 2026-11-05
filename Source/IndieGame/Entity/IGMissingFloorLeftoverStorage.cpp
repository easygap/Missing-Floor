// 「302호에 남은 짐」의 302호(밤3, P7), 덮개 조립(P6), 5층 대 보기. 밤4 5층은 IGMissingFloorLeftoverAnnex.cpp다.
// 감독 본체는 IGMissingFloorLeftoverDirector.cpp다. 좌표와 이름표는 거기 IGLeftover에 있고,
// 여기서 쓰는 것만 다시 적는다(.cpp마다 이름공간이 따로다).

#include "Entity/IGMissingFloorLeftoverDirector.h"

#include "Audio/IGAudioHelpers.h"
#include "Audio/IGToneSequenceSoundWave.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/IGPrologueWorldScene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Entity/IGJeongwooFigure.h"
#include "Entity/IGLiningEntity.h"
#include "Entity/IGManagerPatrol.h"
#include "Entity/IGNightThreatDirector.h"
#include "Entity/IGNoiseSubsystem.h"
#include "Interaction/IGAccessHatch.h"
#include "Interaction/IGHidingSpot.h"
#include "Interaction/IGLeftoverTarget.h"
#include "Materials/MaterialInterface.h"
#include "Narrative/IGMissingFloorNarrativeSubsystem.h"
#include "Player/IGFlashlightComponent.h"
#include "Player/IGHorrorHUD.h"
#include "Player/IGPlayerCharacter.h"
#include "TimerManager.h"

namespace IGLeftoverStorage
{
	constexpr float StorageZ = 600.0f;
	const FName GapNarrow(TEXT("Storage.Narrow"));
	const FName GapLarge(TEXT("Storage.Large"));
	const FName GapAlt(TEXT("Storage.Alt"));
	const FName PieceA(TEXT("PieceA"));
	const FName PieceB(TEXT("PieceB"));
	const FName PieceC(TEXT("PieceC"));
	const FName StorageFrame(TEXT("Frame"));
	const FName ToolPouch(TEXT("ToolPouch"));
	const FName DohaBox(TEXT("DohaBox"));
	const FName Cover(TEXT("Cover"));
	const FName StorageWedge(TEXT("Wedge"));
	const FName Trapped(TEXT("Trapped"));
	const FName Freed(TEXT("Freed"));
	const FName LeftTogether(TEXT("LeftTogether"));
	const FName SelfEscaped(TEXT("SelfEscaped"));
	const FName WedgeBrace(TEXT("Brace"));
	const FName WedgeSlipped(TEXT("Slipped"));
	const FName BeatText(TEXT("Leftover.N3.Text"));
	const FName BeatVoice(TEXT("Leftover.N3.Voice"));
	const FName BeatOut(TEXT("Leftover.N3.Out"));
	const FName BeatDayOneMarked(TEXT("Leftover.Day1.Marked"));
	const FName BeatDayOneBoxes(TEXT("Leftover.Day1.Boxes"));
	const FName BeatSeenMove(TEXT("Leftover.SeenMove"));
	const FName JeongwooIntroBeat(TEXT("Day.Jeongwoo.Intro"));
	const FName BeatDayTwoTalk(TEXT("Leftover.Day2.Talk"));
	const FName BeatLabel303Peeled(TEXT("Leftover.Label303Peeled"));

	/**
	 * 판 뒤 구석에 선 자리. 구석은 판 밑동에서 꼭짓점까지 65 cm인 삼각형이라 쪼그리면 몸이 벽에 들어간다
	 * (예전 자리 (100, 66)에서 두 손이 북벽·동벽 속으로 28 cm 들어갔다). 발을 모으고 서서 두 손바닥으로
	 * 판 뒷면을 짚는다(A_Jeongwoo_Hold, 손 뼈가 어깨 앞 30 cm). 벽·판과 5 cm, 덧댄 것 다리와 17 cm 떨어진다.
	 */
	const FVector JeongwooTrapSpot(91.5f, 54.5f, StorageZ);
	constexpr float JeongwooTrapYaw = -137.5f;
	/** 판이 미끄러져 더 누웠을 때. 밑동이 9 cm 들어와 한 발 물러선다. 손은 판에서 떨어지지만 판 아래로 가린다. */
	const FVector JeongwooFallenSpot(94.0f, 58.5f, StorageZ);
	constexpr float JeongwooFallenYaw = -135.0f;
	/**
	 * 판을 밀어 낸 뒤 숨을 고르는 자리. 판 뒤 자리에서 18 cm 물러나 바닥의 폰 쪽으로 돌아서서 쪼그린다.
	 * 폰은 가까운 손에서 12 cm라 일어나며 집어 든다. 벽·밀려난 판과 4 cm 떨어진다.
	 */
	const FVector JeongwooBreathSpot(73.8f, 50.5f, StorageZ);
	constexpr float JeongwooBreathYaw = -30.0f;
	/**
	 * 판 뒤에서 걸어 나와 서는 방 가운데 자리. 밀려난 판은 위로 갈수록 방 쪽으로 기울어 팔 높이의 서쪽 끝이
	 * (16, 6) 언저리다. 예전 자리 (-5, 0)에서는 서서 돌아서는 팔이 그 끝을 30 cm 지나갔다.
	 */
	const FVector JeongwooOutSpot(-32.0f, -12.0f, StorageZ);
	/**
	 * 셋째 자세의 판을 상자 위에서 받치는 자리. A_Jeongwoo_Brace는 두 손 뼈(손목)를 발보다 60 cm 앞,
	 * 136 cm 높이에 둔다. 판이 방 쪽으로 10도 기울어 그 높이의 면은 밑동보다 25 cm 방 쪽이다. 쥔 장갑은
	 * 손목보다 10 cm 앞으로 나와서 손 뼈를 면에서 10 cm 떼야 장갑 앞이 면에 닿는다(예전 4 cm에서는 두 손이
	 * 판 속 6 cm). 두 손은 판 가운데에서 서쪽 10 cm..동쪽 24 cm에 온다. 마대를 아직 안 열었으면 동쪽에 마대가
	 * 있어서(서쪽 면 X 81), 디딘 왼발은 16 cm, 걸어 들어오며 내딛는 왼발도 3 cm 넘게 떨어지게 판을 따라 서쪽에 선다.
	 */
	const FVector JeongwooBraceSpot(45.36f, -80.27f, StorageZ);
	/**
	 * 문을 잡고 기다리는 자리. 302호 문간(X -75..15) 바로 앞에 서면 유담이 방을 못 나와서, 복도의 서쪽
	 * 문설주 바깥에 서서 문틀 모서리(-75, -238.5)를 오른손으로 잡는다. A_Jeongwoo_HoldDoor는 오른손을 몸
	 * 오른쪽 42 cm, 앞 34 cm에 두니 복도를 따라 동쪽(문간 쪽)을 보고 선다. 예전 자리 (-104, -262)는 복도
	 * 북벽에서 23 cm라 문틀 쪽으로 돌아서면 팔이 벽을 뚫었다. 문간 가운데와 80 cm 떨어져 둘의 캡슐(26 + 30)이
	 * 닿지 않는다.
	 */
	const FVector JeongwooDoorSpot(-110.0f, -285.0f, StorageZ);
	constexpr float JeongwooDoorYaw = 0.0f;
	/** 302호 문간 바로 바깥과, 복도에서 문설주 모서리를 45 cm 넘게 비켜 도는 자리. */
	const FVector JeongwooDoorwayOut(-30.0f, -255.0f, StorageZ);
	const FVector JeongwooCorridorBend(-55.0f, -282.0f, StorageZ);
	/** 방 안에서 문간을 오가는 줄. 문간 가운데(X -30)로 걸으면 오른발이 조립대 상자(서쪽 면 X -4)를 스쳤다. */
	constexpr float JeongwooDoorLaneX = -35.0f;
	/** 판을 받친 채 기다리는 시간. 그사이 상자를 당기지 않으면 판을 놓고 문으로 간다. */
	constexpr double BraceWaitSeconds = 40.0;
	/** 문을 잡고 기다리는 시간. 그 뒤로는 먼저 내려간다(유담은 302호를 더 볼 수 있다). */
	constexpr double DoorWaitSeconds = 150.0;
	/** 같이 못 뺀 오빠 상자를 정우가 아침에 두고 간 자리. 403호 문 왼쪽 벽 앞, 문 열리는 길 밖이다. */
	const FTransform DeliveredBoxSpot(FRotator(0.0f, 8.0f, 0.0f), FVector(2.0f, -255.0f, 900.0f));
	/** 판: 북동 구석을 대각선으로 막는 마감판. 밑동은 x+y=113 줄이고 동쪽 끝이 동벽(X 120)에 닿는다. */
	const FVector BoardBase(83.0f, 30.0f, StorageZ);
	constexpr float BoardYaw = -45.0f;
	/** 판 동쪽 끝(밑동). 정우가 서쪽 끝을 밀어 낼 때 이 점을 축으로 돈다. */
	const FVector BoardEastEnd(118.36f, -5.36f, StorageZ);
	constexpr float BoardPushYaw = 25.0f;
	/** 쐐기 자리. 0은 판 밑동이 바닥 틀에 걸리는 곳이고 1·2는 바닥 틀이 없는 장판이다. */
	const FVector WedgeSockets[3] = {
		FVector(51.0f, 60.0f, StorageZ + 2.0f),
		FVector(61.2f, 47.9f, StorageZ + 2.0f),
		FVector(71.1f, 38.0f, StorageZ + 2.0f),
	};
	const FVector WedgePickup(-40.0f, -165.0f, StorageZ);
	/**
	 * 덮개 조각과 금속 틀을 넣은 마대. 동벽 앞, 덧댄 것이 지나가는 북서쪽 길과 판·상자를 비켰다.
	 * X 105·30도로 두면 마대 몸이 동벽(X 120)을 5 cm 파고들어서, 긴 쪽을 벽과 나란히 돌리고 5 cm 당겼다.
	 */
	const FVector PartsSack(100.0f, -100.0f, StorageZ);
	constexpr float PartsSackYaw = 90.0f;
	/**
	 * 낮1에 옮겨 온 짐 더미. 서벽(X -160)과 젖혀 둔 현관문 문짝(X -82.5) 사이는 77 cm라 상자 둘(38·40 cm)을
	 * 나란히 넣으면 서로 14 cm 겹쳤다. 303호 상자를 얹은 더미는 남서 구석에, 오빠 상자는 그 북쪽 서벽 앞에,
	 * 마대는 문짝 옆에 둔다. 장롱을 민 자리(Y -126..-44)는 셋째 밤에만 쓰고 그때 오빠 상자는 판 밑에 있다.
	 */
	const FTransform PileBase(FRotator(0.0f, 90.0f, 0.0f), FVector(-139.8f, -189.0f, StorageZ));
	const FTransform PileTop(FRotator(0.0f, 95.0f, 0.0f), FVector(-138.3f, -188.0f, StorageZ + 34.2f));
	const FTransform PileDoha(FRotator(0.0f, 92.0f, 0.0f), FVector(-139.4f, -137.5f, StorageZ));
	const FTransform PileSack(FRotator(0.0f, 90.0f, 0.0f), FVector(-102.0f, -189.0f, StorageZ));
	/** 303호 상자 이름표 앞면. 상자 원점에서 잰 자리라 상자를 돌려 얹어도 따라간다. */
	const FVector Label303Local(12.0f, -19.3f, 18.7f);
	/**
	 * 정우의 폰. 판 뒤 남쪽 끝 바닥에 화면을 아래로 엎어 두었고 긴 변이 판 밑동과 나란하다. 판이 미끄러져
	 * 밑동이 9 cm 들어와도 닿지 않는 자리다(동벽에서 2 cm). 메시는 뒷면이 +Z이고 카메라 단이 위로 온다.
	 * 플래시는 카메라 단 위에 있다. 판 뒤에 선 정우 몸이 빛의 가운데 절반쯤을 가려 천장에 그림자가 진다.
	 */
	const FTransform PhoneOnFloor(FRotator(0.0f, 45.0f, 0.0f), FVector(110.0f, 23.0f, StorageZ));
	const FVector PhoneFlashLocal(-1.55f, 4.85f, 1.21f);
	/** 폰 손전등의 세기. 손전등(빔 7600, 34도)보다 넓고 어둡다. 천장 구석이 밝고 방에는 되비친 빛만 든다. */
	constexpr float PhoneTorchIntensity = 2400.0f;
	/**
	 * 오빠 상자: 방 쪽으로 기운 판 밑, 판 동쪽 절반. 판 방 쪽 면이 상자 위 모서리에 얹혔다(틈 2.5 mm).
	 * 이름표 면이 방을 본다.
	 */
	const FTransform DohaBoxUnderBoard(FRotator(0.0f, BoardYaw, 0.0f), FVector(82.3f, -6.0f, StorageZ));
	/** 조립대. 상자 둘(X -4..72, Y -210..-160)이 남벽 앞에 붙었고 그 위에 금속 틀이 뒷면을 위로 누웠다. */
	const FVector AssemblyCenter(34.0f, -185.0f, StorageZ + 34.6f);
	const FVector AssemblyHover(-24.0f, -185.0f, StorageZ + 72.0f);

	/** 판 동쪽 끝을 축으로 수평으로 돌린 자리. 셋째 자세의 판과 상자가 같이 쓴다. */
	FTransform PushedAside(const FTransform& Resting)
	{
		const FQuat Turn(FVector::ZAxisVector, FMath::DegreesToRadians(BoardPushYaw));
		return FTransform(Turn * Resting.GetRotation(), BoardEastEnd + Turn.RotateVector(Resting.GetLocation() - BoardEastEnd));
	}
	/** 조각 셋이 처음 놓인 바닥(조립대 서쪽). */
	const FVector PieceFloor[3] = {
		FVector(-30.0f, -110.0f, StorageZ + 0.8f),
		FVector(-28.0f, -60.0f, StorageZ + 0.8f),
		FVector(-62.0f, -82.0f, StorageZ + 0.8f),
	};
	/** 덮개 좌표(cm)에서 조각마다의 무게 중심. 앞면 방수막이 X 0, 판이 -1.2. */
	const FVector PieceCentroid[3] = {
		FVector(-0.6f, -14.5f, 0.0f),
		FVector(-0.6f, 14.0f, 17.5f),
		FVector(-0.6f, 14.0f, -17.5f),
	};
	/** 고정쇠 넷: 0 A 위, 1 A 아래, 2 B 위, 3 C 아래. 기둥은 모서리 안쪽, 구멍은 조각 뒷면. */
	const FVector2D ClampPost[4] = {FVector2D(-29.6f, 34.6f), FVector2D(-29.6f, -34.6f), FVector2D(29.6f, 34.6f), FVector2D(29.6f, -34.6f)};
	const FVector2D ClampHole[4] = {FVector2D(-27.0f, 32.0f), FVector2D(-27.0f, -32.0f), FVector2D(27.0f, 32.0f), FVector2D(27.0f, -32.0f)};
	const int32 ClampPiece[4] = {0, 0, 1, 2};
	/** 5층 배관 점검 자리(덧판 앞)와 대 본 뒤 기대 두는 자리. */
	const FVector SiteMatchSpot(244.0f, 492.0f, 1265.0f);
	/** 5층 남쪽 벽에 기대 둔 철골 틀의 가운데(밤4 벽 감독이 세운다). */
	const FVector BraceLeanCenter(218.0f, 478.0f, 1310.0f);
	const FVector SiteLeanSpot(236.0f, 585.0f, 1200.0f);
	/**
	 * 덧판에 대 본 덮개. 덧판(앞면 X 248.75)에 틀 뒤 슬리브가 닿아 날개 면이 2.9 cm 앞에 선다. 덧판과
	 * 덮개 모두 점검 자리 가운데(Y 492, 높이 1265)에 맞춰져 있다.
	 */
	const FTransform SiteHold(FRotator(0.0f, 180.0f, 0.0f), FVector(245.85f, 492.0f, 1265.0f));
	const FTransform SiteLean(FRotator(-12.0f, 180.0f, 0.0f), SiteLeanSpot + FVector(0.0f, 0.0f, 37.0f));
	/** 대 보고 있는 시간과 기대 두러 옮기는 시간. 그 말이 늦게 뜨면 말이 끝날 때까지, 길어도 12초까지 든다. */
	constexpr float SiteHoldSeconds = 5.5f;
	constexpr float SiteHoldMaxSeconds = 12.0f;
	constexpr float SiteSetDownSeconds = 0.8f;

	UStaticMesh* Mesh(const TCHAR* Name)
	{
		return LoadObject<UStaticMesh>(
			nullptr, *FString::Printf(TEXT("/Game/Meshes/%s.%s"), Name, Name), nullptr, LOAD_NoWarn);
	}

	const FText& JeongwooName()
	{
		static const FText Name = NSLOCTEXT("IGMissingFloor", "JeongwooSpeaker", "정우");
		return Name;
	}
	const FText& YudamName()
	{
		static const FText Name = NSLOCTEXT("IGMissingFloor", "YudamCounterSpeaker", "백유담");
		return Name;
	}
	const FText& UnknownVoiceName()
	{
		static const FText Name = NSLOCTEXT("IGMissingFloor", "LeftoverUnknownVoice", "302호 안");
		return Name;
	}

	FQuat CoverStateQuat(const int32 Rotation, const bool bFlipped)
	{
		// 덮개 좌표에서: 법선(X)을 축으로 90도씩 돌리고, 뒤집기는 세로축(Z)을 축으로 반 바퀴.
		const FQuat Turn(FVector::XAxisVector, FMath::DegreesToRadians(90.0f * static_cast<float>(Rotation & 3)));
		const FQuat Flip = bFlipped ? FQuat(FVector::ZAxisVector, PI) : FQuat::Identity;
		return Turn * Flip;
	}

	/** 누운 틀의 자세: 덮개 앞면(+X)이 바닥(-Z)을, 덮개 세로(Z)가 +X를 본다. */
	FQuat FrameLyingQuat()
	{
		return FRotator(-90.0f, 0.0f, 0.0f).Quaternion();
	}
}

using namespace IGLeftoverStorage;

// -- 302호 ---------------------------------------------------------------------

const FText& AIGMissingFloorLeftoverDirector::StorageVoice() const
{
	return HasBeat(JeongwooIntroBeat) ? JeongwooName() : UnknownVoiceName();
}

void AIGMissingFloorLeftoverDirector::BuildStorage()
{
	// 판: 북동 구석을 대각선으로 막는 벽지 마감판. 몸이 서쪽 끝을 누르고 있다.
	SpawnProp(FName(TEXT("Storage.Board")), Mesh(TEXT("SM_FinishBoard")),
		FTransform(FRotator(0.0f, BoardYaw, -10.0f), BoardBase), true);
	// 판 밑동이 걸리는 바닥 틀(떼어 내다 둔 경량 철골 한 토막). 쐐기가 여기에 물린다.
	SpawnProp(FName(TEXT("Storage.Track")), LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")),
		FTransform(FRotator(0.0f, -45.0f, 0.0f), FVector(45.0f, 68.0f, StorageZ + 2.0f), FVector(0.46f, 0.06f, 0.04f)), true);
	if (UStaticMeshComponent* Track = Props.FindRef(FName(TEXT("Storage.Track"))))
	{
		Track->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/MI_HandCart.MI_HandCart"), nullptr, LOAD_NoWarn));
	}
	// 오빠 상자(정우가 표시해 둔 것). 기운 판 밑에 끼었다. 이름표는 앞면.
	SpawnProp(FName(TEXT("Storage.DohaBox")), Mesh(TEXT("SM_StorageBox")), DohaBoxUnderBoard, true);
	SpawnProp(FName(TEXT("Storage.DohaLabel")), Mesh(TEXT("SM_LeftoverLabelDoha")), DohaBoxUnderBoard, false);
	SpawnProp(FName(TEXT("Storage.DohaMark")), Mesh(TEXT("SM_LeftoverLabelMarked")), DohaBoxUnderBoard, false);
	// 남은 덮개 조각과 금속 틀을 넣은 마대(동벽 앞).
	SpawnProp(FName(TEXT("Storage.PartsSack")), Mesh(TEXT("SM_WasteSack")),
		FTransform(FRotator(0.0f, PartsSackYaw, 0.0f), PartsSack), true);
	// 낮1에 옮겨 온 「주인 없는 짐」. 남서 구석에 쌓였다.
	SpawnProp(FName(TEXT("Storage.Pile1")), Mesh(TEXT("SM_StorageBox")), PileBase, true);
	// 맨 위 상자는 303호 김치통이다. 이름표가 방 쪽(동쪽)을 보도록 돌려 얹었고, 관리인이 이름 위에 「주인 없음」을 붙였다.
	SpawnProp(FName(TEXT("Storage.Pile2")), Mesh(TEXT("SM_StorageBox")), PileTop, true);
	SpawnProp(FName(TEXT("Storage.Pile2Label")), Mesh(TEXT("SM_LeftoverLabel303")), PileTop, false);
	SpawnProp(FName(TEXT("Storage.Pile2Sticker")), Mesh(TEXT("SM_LeftoverStickerUnclaimed")), PileTop, false);
	SpawnProp(FName(TEXT("Storage.Pile3")), Mesh(TEXT("SM_StorageBox")), PileDoha, true);
	SpawnProp(FName(TEXT("Storage.Pile4")), Mesh(TEXT("SM_WasteSack")), PileSack, true);
	// 조립대 상자 둘. 문 길(X -30)과 동벽 점검구 앞을 비켰다.
	SpawnProp(FName(TEXT("Storage.Table1")), Mesh(TEXT("SM_StorageBox")), FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(15.0f, -185.0f, StorageZ)), true);
	SpawnProp(FName(TEXT("Storage.Table2")), Mesh(TEXT("SM_StorageBox")), FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(53.0f, -185.0f, StorageZ)), true);
	// 쐐기. 처음에는 문 옆 공사 찌꺼기 사이에 있다.
	SpawnProp(FName(TEXT("Storage.Wedge")), Mesh(TEXT("SM_TimberWedge")), FTransform(FRotator(0.0f, 70.0f, 0.0f), WedgePickup), false);
	// 정우의 폰과 손전등. 302호는 창이 없고 그 시간에는 방 등도 죽어 있다. 갇힌 정우가 폰을 엎어 천장을
	// 비춰 두어서 판 너머 천장 구석이 밝고, 그 빛이 방에 번진다. 판과 정우가 그림자를 드리운다.
	if (UStaticMeshComponent* Phone = SpawnProp(FName(TEXT("Storage.Phone")), Mesh(TEXT("SM_CrackedPhone")), PhoneOnFloor, false))
	{
		// 금 간 화면은 따로 덮는 판이라 메시는 그냥 폰 몸이다. 화면이 바닥을 보니 뒷면만 보인다.
		Phone->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/M_PlasticDark.M_PlasticDark"), nullptr, LOAD_NoWarn));
		Phone->SetCastShadow(false);
	}
	if (UStaticMeshComponent* Flash = SpawnProp(FName(TEXT("Storage.PhoneFlash")), LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
			FTransform(PhoneOnFloor.Rotator(), PhoneOnFloor.TransformPosition(PhoneFlashLocal + FVector(0.0f, 0.0f, 0.02f)), FVector(0.004f, 0.004f, 0.0004f)), false))
	{
		Flash->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Prototype/Materials/M_LightPanel.M_LightPanel"), nullptr, LOAD_NoWarn));
		Flash->SetCastShadow(false);
	}
	PhoneTorch = NewObject<USpotLightComponent>(this, TEXT("Storage_PhoneTorch"));
	PhoneTorch->SetupAttachment(PropRoot);
	PhoneTorch->SetMobility(EComponentMobility::Movable);
	PhoneTorch->SetWorldLocationAndRotation(PhoneOnFloor.TransformPosition(PhoneFlashLocal + FVector(0.0f, 0.0f, 0.5f)), FRotator(90.0f, 0.0f, 0.0f));
	// 폰 플래시는 손전등보다 퍼지고 가운데가 넓다. 엎어 둔 폰에서 천장(238 cm)까지 가운데 87 cm가 밝다.
	PhoneTorch->SetInnerConeAngle(20.0f);
	PhoneTorch->SetOuterConeAngle(50.0f);
	PhoneTorch->SetAttenuationRadius(420.0f);
	PhoneTorch->SetMaxDrawDistance(1600.0f);
	PhoneTorch->SetSourceRadius(0.3f);
	PhoneTorch->SetLightColor(FLinearColor(1.0f, 0.97f, 0.93f));
	PhoneTorch->SetCastShadows(true);
	PhoneTorch->SetVolumetricScatteringIntensity(0.0f);
	PhoneTorch->SetIntensity(0.0f);
	// 방 등이 아니라 정우의 손전등이다. 어둠 판정(어둑시니)은 이 빛을 세지 않는다.
	PhoneTorch->ComponentTags.Add(IGLightTags::PortableTorch);
	PhoneTorch->RegisterComponent();
	if (Scene)
	{
		// 3층에 있을 때만 보인다. 등의 구(420 cm)가 403호 바닥까지 닿는다.
		Scene->AddZoneLight(PhoneTorch, EIGLightZone::ThirdFloor);
	}

	const auto Bind = [this](AIGLeftoverTarget* Target, const bool bTap = false)
	{
		if (!Target)
		{
			return;
		}
		Target->OnCompleted.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleStorageTarget);
		if (bTap)
		{
			Target->SetTapAction(true);
			Target->OnTapped.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleStorageTap);
		}
	};
	Bind(SpawnTarget(FName(TEXT("Storage.WedgePick")), WedgePickup + FVector(0.0f, 0.0f, 4.0f), FRotator::ZeroRotator,
		FVector(14.0f, 14.0f, 6.0f), NSLOCTEXT("IGMissingFloor", "LeftoverWedgePickPrompt", "줍기"), 0.0f, 0.03f));
	for (int32 Socket = 0; Socket < 3; ++Socket)
	{
		if (AIGLeftoverTarget* Target = SpawnTarget(FName(*FString::Printf(TEXT("Storage.Socket%d"), Socket)),
				WedgeSockets[Socket] + FVector(0.0f, 0.0f, 3.0f), FRotator(0.0f, -45.0f, 0.0f), FVector(10.0f, 14.0f, 6.0f),
				NSLOCTEXT("IGMissingFloor", "LeftoverWedgePlacePrompt", "쐐기 끼우기"), 0.9f, 0.12f))
		{
			Target->Index = Socket;
			Bind(Target);
		}
	}
	// 장롱은 남쪽(-Y)으로 밀리니 손은 앞면 북쪽 모서리(Y 20..41)를 잡는다. 예전에는 이 표적이 앞면 전체를 덮어
	// 셋째 밤에 장롱에 숨으려고 겨누면 늘 「장롱 밀기」가 잡혔다(숨으려다 시끄럽게 밀었다). 북쪽 옆면은 그때
	// 덧댄 것이 북벽 틈을 누르고 있어 설 자리가 없다. 가운데와 남쪽을 겨누면 숨는 자리가 잡힌다.
	Bind(SpawnTarget(FName(TEXT("Storage.Wardrobe")), FVector(-112.0f, 30.5f, StorageZ + 100.0f), FRotator::ZeroRotator,
		FVector(4.0f, 10.5f, 60.0f), NSLOCTEXT("IGMissingFloor", "LeftoverWardrobePrompt", "밀기"), 1.6f, 0.45f));
	Bind(SpawnTarget(FName(TEXT("Storage.Lift")), BoardBase + FVector(-18.0f, -18.0f, 95.0f), FRotator(0.0f, -45.0f, 0.0f),
		FVector(6.0f, 46.0f, 40.0f), NSLOCTEXT("IGMissingFloor", "LeftoverBoardLiftPrompt", "세워 받치기"), 1.2f, 0.3f));
	Bind(SpawnTarget(FName(TEXT("Storage.Sack")), PartsSack + FVector(0.0f, 0.0f, 40.0f), FRotator::ZeroRotator,
		FVector(24.0f, 20.0f, 38.0f), NSLOCTEXT("IGMissingFloor", "LeftoverSackPrompt", "열어 보기"), 0.8f, 0.10f));
	{
		const FTransform PulledBox = PushedAside(DohaBoxUnderBoard);
		Bind(SpawnTarget(FName(TEXT("Storage.DohaPull")), PulledBox.TransformPosition(FVector(-31.0f, 0.0f, 17.0f)),
			PulledBox.Rotator(), FVector(8.0f, 20.0f, 14.0f), NSLOCTEXT("IGMissingFloor", "LeftoverDohaPullPrompt", "당기기"),
			1.6f, 0.25f));
	}
	Bind(SpawnTarget(FName(TEXT("Storage.Jeongwoo")), JeongwooTrapSpot + FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator,
		FVector(30.0f, 30.0f, 50.0f), NSLOCTEXT("IGMissingFloor", "LeftoverJeongwooPrompt", "말 걸기"), 0.0f, 0.04f));
	// 303호 상자의 딱지. 이름표 앞면(상자 원점에서 X 12, Y -19.3, Z 18.7 cm를 상자 방향으로 돌린 자리).
	Bind(SpawnTarget(FName(TEXT("Storage.Label303")), PileTop.TransformPosition(Label303Local), PileTop.Rotator(),
		FVector(10.0f, 4.0f, 7.0f), NSLOCTEXT("IGMissingFloor", "LeftoverLabel303Prompt", "들춰 보기"), 0.0f, 0.03f));
	// 낮1 302호의 오빠 상자(이름을 보는 자리).
	Bind(SpawnTarget(FName(TEXT("Storage.DohaName")), PileDoha.GetLocation() + FVector(0.0f, 0.0f, 20.0f), FRotator::ZeroRotator,
		FVector(28.0f, 22.0f, 20.0f), NSLOCTEXT("IGMissingFloor", "LeftoverDohaNamePrompt", "읽기"), 0.0f, 0.03f));
}

FName AIGMissingFloorLeftoverDirector::GetStorageStage() const
{
	switch (StorageStage)
	{
	case EStorage::Idle: return FName(TEXT("Idle"));
	case EStorage::Trapped: return FName(TEXT("Trapped"));
	case EStorage::Released: return FName(TEXT("Released"));
	case EStorage::Fallen: return FName(TEXT("Fallen"));
	case EStorage::Freed: return FName(TEXT("Freed"));
	case EStorage::Bracing: return FName(TEXT("Bracing"));
	case EStorage::Leaving: return FName(TEXT("Leaving"));
	case EStorage::Gone: return FName(TEXT("Gone"));
	default: return NAME_None;
	}
}

void AIGMissingFloorLeftoverDirector::SetBoardPose(const int32 Pose, const bool bAnimate)
{
	UStaticMeshComponent* Board = Props.FindRef(FName(TEXT("Storage.Board")));
	if (!Board)
	{
		return;
	}
	BoardPose = Pose;
	const FTransform Resting(FRotator(0.0f, BoardYaw, -10.0f), BoardBase);
	FTransform Target;
	switch (Pose)
	{
	case 2:
		// 몸이 떠나며 밑동이 구석 쪽으로 9 cm 미끄러지고 판이 더 누웠다. 상자 위 모서리에 얹혀 멈췄고
		// 구석이 좁아졌다. 동쪽 끝이 동벽을 안 뚫게 판 길이 방향으로 8 cm 물러났다.
		Target = FTransform(FRotator(0.0f, BoardYaw, -24.0f), BoardBase + FVector(0.67f, 11.99f, 0.0f));
		break;
	case 3:
		// 정우가 서쪽 끝을 밀어 냈다. 동쪽 끝을 축으로 25도 돌았고 밑동에 걸린 상자가 같이 끌려왔다.
		Target = PushedAside(Resting);
		break;
	default:
		Target = Resting;
		break;
	}
	const FTransform BoxTarget = Pose == 3 ? PushedAside(DohaBoxUnderBoard) : DohaBoxUnderBoard;
	UStaticMeshComponent* Box = Props.FindRef(FName(TEXT("Storage.DohaBox")));
	if (!bAnimate)
	{
		Board->SetWorldTransform(Target);
		for (const TCHAR* Key : {TEXT("Storage.DohaBox"), TEXT("Storage.DohaLabel"), TEXT("Storage.DohaMark")})
		{
			if (UStaticMeshComponent* Part = Props.FindRef(FName(Key)))
			{
				Part->SetWorldTransform(BoxTarget);
			}
		}
		return;
	}
	BoardFrom = Board->GetComponentTransform();
	BoardTo = Target;
	BoxFrom = Box ? Box->GetComponentTransform() : BoxTarget;
	BoxTo = BoxTarget;
	BoardMoveStart = GetWorld()->GetTimeSeconds();
	BoardMoveSeconds = Pose == 2 ? 0.45f : 1.2f;
	GetWorldTimerManager().SetTimer(BoardTimer, this, &AIGMissingFloorLeftoverDirector::TickBoardMove, 1.0f / 60.0f, true);
}

void AIGMissingFloorLeftoverDirector::TickBoardMove()
{
	const float Alpha = FMath::Clamp(
		static_cast<float>((GetWorld()->GetTimeSeconds() - BoardMoveStart) / FMath::Max(BoardMoveSeconds, 0.05f)), 0.0f, 1.0f);
	const float Ease = BoardPose == 2 ? Alpha * Alpha : Alpha * Alpha * (3.0f - 2.0f * Alpha);
	if (UStaticMeshComponent* Moving = Props.FindRef(FName(TEXT("Storage.Board"))))
	{
		FTransform Blend;
		Blend.Blend(BoardFrom, BoardTo, Ease);
		Moving->SetWorldTransform(Blend);
	}
	FTransform BoxBlend;
	BoxBlend.Blend(BoxFrom, BoxTo, Ease);
	for (const TCHAR* Key : {TEXT("Storage.DohaBox"), TEXT("Storage.DohaLabel"), TEXT("Storage.DohaMark")})
	{
		if (UStaticMeshComponent* Part = Props.FindRef(FName(Key)))
		{
			Part->SetWorldTransform(BoxBlend);
		}
	}
	if (Alpha >= 1.0f)
	{
		GetWorldTimerManager().ClearTimer(BoardTimer);
	}
}

void AIGMissingFloorLeftoverDirector::RefreshStorage()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 Night = GetNightIndex();
	const bool bLegacy = IsLegacyRun();
	const FIGLeftoverState* State = Narrative ? &Narrative->GetLeftover() : nullptr;
	// 짐 더미는 낮1에 옮겨 온 뒤부터 셋째 밤까지 302호에 있다. 수거차가 간 뒤에는 없다.
	const bool bPile = !bLegacy && (Night == 1 ? HasBeat(BeatDayOneBoxes) || DayOneStage >= EDayOne::Unloading : Night >= 2 && Night <= 3);
	for (const TCHAR* Key : {TEXT("Storage.Pile1"), TEXT("Storage.Pile2"), TEXT("Storage.Pile4"), TEXT("Storage.Pile2Label")})
	{
		ShowProp(FName(Key), bPile);
	}
	const bool bLabel303Peeled = HasBeat(BeatLabel303Peeled);
	ShowProp(FName(TEXT("Storage.Pile2Sticker")), bPile && !bLabel303Peeled);
	SetTargetLive(FindTarget(FName(TEXT("Storage.Label303"))), bPile && !bLabel303Peeled);
	// 오빠 상자: 낮1에는 짐 더미 맨 아래(Pile3 자리), 표시한 뒤에는 북동 구석. 셋째 밤 뒤에는
	// 빼냈으면 403호에, 못 뺐으면 수거차와 함께 갔다.
	const bool bMarked = HasBeat(BeatDayOneMarked);
	const bool bBoxInCorner = !bLegacy && Night == 3 && !HasTaken(DohaBox);
	ShowProp(FName(TEXT("Storage.Pile3")), bPile && !bBoxInCorner && Night <= 2);
	// 당겨 빼는 동안에는 챙긴 뒤에도 미끄러져 나오는 상자가 보인다.
	const bool bBoxShown = bBoxInCorner || BoxSlideStart >= 0.0;
	ShowProp(FName(TEXT("Storage.DohaBox")), bBoxShown);
	ShowProp(FName(TEXT("Storage.DohaLabel")), bBoxShown);
	ShowProp(FName(TEXT("Storage.DohaMark")), bBoxShown && bMarked);
	SetTargetLive(FindTarget(FName(TEXT("Storage.DohaName"))), !bHourActive && bPile && Night <= 2 && !bMarked);
	// 셋째 밤의 302호. 판, 바닥 틀, 마대, 조립대.
	const bool bNightThree = !bLegacy && Night == 3 && bHourActive;
	const bool bScene = bNightThree && State && (State->JeongwooState == Trapped || State->JeongwooState == Freed
		|| State->JeongwooState.IsNone());
	ShowProp(FName(TEXT("Storage.Board")), !bLegacy && Night == 3);
	ShowProp(FName(TEXT("Storage.Track")), !bLegacy && Night >= 2);
	const bool bPartsTaken = HasTaken(PieceC) && HasTaken(StorageFrame);
	ShowProp(FName(TEXT("Storage.PartsSack")), !bLegacy && Night == 3 && !bPartsTaken);
	// 낮에 이름을 들은 회차만 이름으로 부른다. 소개 전이면 판 너머에서 목소리만 들렸다.
	if (AIGLeftoverTarget* Talk = FindTarget(FName(TEXT("Storage.Jeongwoo"))))
	{
		Talk->SetInteractionPrompt(HasBeat(JeongwooIntroBeat)
			? NSLOCTEXT("IGMissingFloor", "LeftoverJeongwooPrompt", "말 걸기")
			: NSLOCTEXT("IGMissingFloor", "LeftoverJeongwooPromptUnknown", "말 걸기"));
	}
	const bool bAssemblyTable = !bLegacy && Night >= 3;
	ShowProp(FName(TEXT("Storage.Table1")), bAssemblyTable);
	ShowProp(FName(TEXT("Storage.Table2")), bAssemblyTable);
	// 조립대 상자가 놓인 자리에 있던 빨래 바구니는 치웠다(상자 속에 바구니가 파묻혀 삐져나왔다).
	if (UStaticMeshComponent* Basket = Scene ? Scene->GetStorage302Basket() : nullptr)
	{
		Basket->SetVisibility(!bAssemblyTable, true);
		Basket->SetCollisionEnabled(bAssemblyTable ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
	const bool bWedgePlaced = State && State->WedgeSocket == WedgeBrace;
	ShowProp(FName(TEXT("Storage.Wedge")), bNightThree);
	if (UStaticMeshComponent* WedgeMesh = Props.FindRef(FName(TEXT("Storage.Wedge"))))
	{
		if (bWedgePlaced)
		{
			WedgeMesh->SetWorldTransform(FTransform(FRotator(0.0f, 45.0f, 0.0f), WedgeSockets[0] - FVector(0.0f, 0.0f, 2.0f)));
		}
		else if (bWedgeInHand)
		{
			WedgeMesh->SetVisibility(false, true);
		}
		else if (!(State && State->WedgeSocket == WedgeSlipped))
		{
			WedgeMesh->SetWorldTransform(FTransform(FRotator(0.0f, 70.0f, 0.0f), WedgePickup));
		}
	}
	SetTargetLive(FindTarget(FName(TEXT("Storage.WedgePick"))), bNightThree && !bWedgeInHand && !bWedgePlaced);
	const bool bBoardHeld = StorageStage == EStorage::Trapped || StorageStage == EStorage::Fallen;
	for (int32 Socket = 0; Socket < 3; ++Socket)
	{
		SetTargetLive(FindTarget(FName(*FString::Printf(TEXT("Storage.Socket%d"), Socket))), bNightThree && bWedgeInHand && bBoardHeld);
	}
	SetTargetLive(FindTarget(FName(TEXT("Storage.Wardrobe"))), bNightThree && State && !State->bWardrobeMoved);
	SetTargetLive(FindTarget(FName(TEXT("Storage.Lift"))), bNightThree && StorageStage == EStorage::Fallen && bWedgePlaced);
	SetTargetLive(FindTarget(FName(TEXT("Storage.Sack"))), !bLegacy && Night == 3 && !bPartsTaken
		&& (StorageStage == EStorage::Freed || StorageStage == EStorage::Bracing || StorageStage == EStorage::Leaving
			|| StorageStage == EStorage::Gone || (State && State->JeongwooState == SelfEscaped) || !bHourActive));
	// 정우가 숨을 고르는 동안에는 부를 수 없고, 판 앞에 와서 손에 힘을 싣기 전에는 당길 수 없다.
	SetTargetLive(FindTarget(FName(TEXT("Storage.DohaPull"))), bNightThree && bBoxInCorner && BoxSlideStart < 0.0
		&& ((StorageStage == EStorage::Freed && bJeongwooUp) || (StorageStage == EStorage::Bracing && bBraceHeld)
			|| StorageStage == EStorage::Leaving));
	SetTargetLive(FindTarget(FName(TEXT("Storage.Jeongwoo"))), bNightThree && (StorageStage == EStorage::Trapped || StorageStage == EStorage::Fallen));
	// 판 뒤에 갇혀 있는 동안과 풀려나 숨을 고르는 동안 엎어 둔 폰이 천장을 비춘다. 일어나며 집어 든다.
	const bool bPhoneDown = bNightThree && (StorageStage == EStorage::Trapped || StorageStage == EStorage::Fallen
		|| StorageStage == EStorage::Released || (StorageStage == EStorage::Freed && !bJeongwooUp));
	ShowProp(FName(TEXT("Storage.Phone")), bPhoneDown);
	ShowProp(FName(TEXT("Storage.PhoneFlash")), bPhoneDown);
	if (PhoneTorch && (PhoneTorch->Intensity > 0.0f) != bPhoneDown)
	{
		PhoneTorch->SetIntensity(bPhoneDown ? PhoneTorchIntensity : 0.0f);
		UE_LOG(LogTemp, Display, TEXT("LEFTOVER_PHONE_TORCH %s stage=%s"), bPhoneDown ? TEXT("on") : TEXT("off"), *GetStorageStage().ToString());
	}
	// 장롱: 한 번 밀면 그 자리다. 숨는 자리도 같이 옮긴다.
	if (Scene)
	{
		if (UStaticMeshComponent* Wardrobe = Scene->GetWardrobe302())
		{
			const bool bMoved = State && State->bWardrobeMoved;
			if (WardrobeMoveStart < 0.0)
			{
				Wardrobe->SetWorldLocation(FVector(-138.0f, bMoved ? -85.0f : 0.0f, StorageZ));
			}
			if (AIGHidingSpot* Hide = Scene->GetWardrobe302HidingSpot())
			{
				Hide->SetActorLocation(FVector(-114.4f, bMoved ? -85.0f : 0.0f, StorageZ));
			}
		}
	}
	for (const FName Id : {GapLarge, GapAlt})
	{
		if (AIGAccessHatch* Hatch = GetHatch(Id))
		{
			const bool bReachable = Id == GapAlt || (State && State->bWardrobeMoved);
			Hatch->SetInteractionEnabled(!bLegacy && Night >= 3 && bReachable);
			const bool bOpen = Narrative && Narrative->HasLeftover(EIGLeftoverList::HatchesOpen, Id);
			if (Hatch->IsOpen() != bOpen && !Hatch->IsObstructed())
			{
				Hatch->ForceOpenState(bOpen);
			}
			Hatch->SetSealed(Narrative && Narrative->HasLeftover(EIGLeftoverList::GapsSealed, Id));
		}
	}
	if (!bHourActive || Night != 3)
	{
		if (BoardPose != 0 && Night != 3)
		{
			SetBoardPose(0, false);
		}
	}
}

void AIGMissingFloorLeftoverDirector::BeginStorageTrap()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Jeongwoo)
	{
		return;
	}
	FIGLeftoverState& State = Narrative->MutableLeftover();
	if (State.JeongwooState.IsNone())
	{
		State.JeongwooState = Trapped;
	}
	if (State.JeongwooState != Trapped)
	{
		return;
	}
	// 덧댄 것이 이미 다른 틈으로 옮겨 간 저장이면, 받쳐 뒀을 때는 판이 풀린 채로, 아니면 판이 더 누운
	// 채로 되살린다. 예전에는 누운 판을 세운 채 갇힘으로 되돌려서, 이미 연 점검구를 다시 열라는 힌트만
	// 남고 정우를 꺼낼 길이 힌트 밖의 동벽 점검구뿐이었다(2026-10-21).
	// 판이 누운 채로 저장했으면 덧댄 것이 어디 있든 누운 판으로 되살리고, 누운 뒤에 쐐기만 끼웠으면 판을
	// 세우는 데서 이어 간다. 덧댄 것이 누르는 틈은 다 눌러 막아야 바뀌어서 큰 점검구로 가는 도중의 저장에는
	// 아직 작업 틈이 남는다. 예전에는 그 저장을 판이 선 갇힘으로 되돌렸고, 쐐기를 끼운 저장이면 덧댄 것이
	// 다시 떠날 때 판을 세우지 않았는데도 정우가 나왔다(2026-10-22).
	// 둘째 밤 관리실의 틈 이름도 같은 칸에 남으니 302호의 다른 두 틈만 본다.
	const bool bLiningAway = State.LiningHeldGap == GapLarge || State.LiningHeldGap == GapAlt;
	StorageStage = State.bBoardFallen ? EStorage::Fallen
		: !bLiningAway ? EStorage::Trapped
		: (State.WedgeSocket == WedgeBrace ? EStorage::Released : EStorage::Fallen);
	StorageStageAt = GetWorld()->GetTimeSeconds();
	bBraceAgainSpoken = false;
	bBraceHeld = false;
	bJeongwooUp = false;
	SetBoardPose(StorageStage == EStorage::Fallen ? 2 : 0, false);
	if (Jeongwoo->LoadBody())
	{
		Jeongwoo->SetCarriedBoxes(0);
		Jeongwoo->SetBlocksPlayer(true);
		if (StorageStage == EStorage::Fallen)
		{
			Jeongwoo->Appear(JeongwooFallenSpot, JeongwooFallenYaw, AIGJeongwooFigure::EPose::Hold);
		}
		else
		{
			Jeongwoo->Appear(JeongwooTrapSpot, JeongwooTrapYaw, AIGJeongwooFigure::EPose::Hold);
		}
	}
	if (StorageStage == EStorage::Released)
	{
		// 받쳐 둔 채 덧댄 것이 이미 옮겨 간 저장이다. 곧 밀고 나온다.
		GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::FreeJeongwoo, 1.2f, false);
	}
	// 갇힌 동안 관리인은 3층을 돌지 않는다. 302호 문간에서 정우를 보는 일이 없게 한다.
	if (Manager)
	{
		Manager->SetAvoidingStorage(true);
	}
	RefreshStorage();
	UE_LOG(LogTemp, Display, TEXT("LEFTOVER_N3 trapped"));
}

void AIGMissingFloorLeftoverDirector::PollStorage()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || IsLegacyRun() || !bHourActive || GetNightIndex() != 3)
	{
		return;
	}
	FIGLeftoverState& State = Narrative->MutableLeftover();
	// 깨면 폰에 정우의 문자가 와 있다(04:12, 신호가 끊기기 전).
	if (Narrative->MarkBeatPlayed(BeatText))
	{
		// 낮에 이름을 들었거나 302호를 같이 보자고 말을 나눈 회차만 번호가 있다.
		const bool bKnown = Narrative->HasBeatPlayed(JeongwooIntroBeat);
		if (bKnown || Narrative->HasBeatPlayed(BeatDayTwoTalk))
		{
			GetWorldTimerManager().SetTimer(SceneTimer, FTimerDelegate::CreateWeakLambda(this, [this, bKnown]()
			{
				PhoneBuzz();
				AIGHorrorHUD::PushDialogue(this,
					bKnown ? JeongwooName() : NSLOCTEXT("IGMissingFloor", "LeftoverUnknownSender", "202호"),
					NSLOCTEXT("IGMissingFloor", "LeftoverJeongwooText",
						"[04:12] 302호 짐 빼러 들어왔는데 상자가 판에 끼어서 안 빠지네요. 조금만 더 해 보고 갈게요."),
					EIGDialogueChannel::Device, 0.0f, EIGDialoguePriority::Story);
			}), 9.0f, false);
		}
		BeginStorageTrap();
		return;
	}
	if (State.JeongwooState == Trapped && StorageStage == EStorage::Idle)
	{
		// 불러온 밤. 갇힌 채 저장됐다.
		BeginStorageTrap();
	}
	else if ((State.JeongwooState == Freed || State.JeongwooState == LeftTogether) && StorageStage == EStorage::Idle)
	{
		// 불러온 밤. 정우를 꺼낸 뒤에 저장됐다. 판은 꺼낼 때 비켜 둔 자리에 두고, 정우는 이미 내려갔다.
		// 예전에는 판이 갇혔을 때 자리에 다시 섰고, 마대도 그 밤에는 열리지 않았다.
		StorageStage = EStorage::Gone;
		SetBoardPose(3, false);
	}
	// 방에 들어서면 비스듬히 넘어온 판과 그 너머 구석, 벽을 누르는 것이 다 눈에 든다. 힌트는 이 뒤에야
	// 판을 누르는 것이 있다고 말한다.
	if (State.JeongwooState == Trapped && StorageRoomBoxContainsPlayer())
	{
		Narrative->MarkBeatPlayed(SawStorageRoomBeat);
	}
	// 3층에 내려서면 판 너머에서 정우가 부른다.
	if (State.JeongwooState == Trapped && StorageStage == EStorage::Trapped
		&& IsPlayerNear(FVector(-30.0f, -250.0f, StorageZ), 520.0f, 160.0f) && Narrative->MarkBeatPlayed(BeatVoice))
	{
		const FVector Voice = JeongwooTrapSpot + FVector(0.0f, 0.0f, 150.0f);
		PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, true), Voice, 0.5f, 0.9f, 120.0f, 1400.0f);
		CaptionIn(IGLeftoverDialogue::Trapped, NSLOCTEXT("IGMissingFloor", "LeftoverBoardKnockCaption", "[302호 안에서 판을 두드리는 소리]"), Voice, 2.6f);
		// 이 부름이 이 밤 302호의 목표다. 비트는 이미 찍혔으니 짧은 반응으로 냈다가 문자 뒤에 밀려 버려지면
		// 다시 나오지 않았다.
		SayIn(IGLeftoverDialogue::Trapped, StorageVoice(), NSLOCTEXT("IGMissingFloor", "LeftoverTrappedCall", "거기 누구 있어요? 판에 끼었어요."), true);
	}
}

void AIGMissingFloorLeftoverDirector::HandleStorageTap(AIGLeftoverTarget* Target)
{
	HandleAssemblyTap(Target);
}

void AIGMissingFloorLeftoverDirector::HandleStorageTarget(AIGLeftoverTarget* Target)
{
	if (!Target)
	{
		return;
	}
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	FIGLeftoverState& State = Narrative->MutableLeftover();
	const FName Key = Target->Key;
	MarkExamined(Key);
	if (Key == FName(TEXT("Storage.DohaName")))
	{
		// 낮1, 정우가 옮겨 온 짐 더미의 맨 아래 상자.
		ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverDohaNameThought", "백도하. 오빠 글씨야."), 2.6f);
		if (DayOneStage == EDayOne::Talking && Jeongwoo && Jeongwoo->IsShown())
		{
			Say(YudamName(), NSLOCTEXT("IGMissingFloor", "LeftoverKeepBox", "잠깐만요. 이 상자는 두세요. 오빠 이름이 있어요."));
			Say(JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverMarkBox", "그럼 이건 따로 빼 둘게요. 버리지 말라고 표시해 놓을게요."));
			PlayBeat(BeatDayOneMarked);
			PlaySound(UIGToneSequenceSoundWave::CreateCardboardDrag(this), PileDoha.GetLocation() + FVector(0.0f, 0.0f, 10.0f), 0.5f);
			GetWorldTimerManager().SetTimer(SceneTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				FinishDayOneBoxes();
			}), 9.0f, false);
		}
		RefreshStorage();
		return;
	}
	if (Key == FName(TEXT("Storage.Jeongwoo")))
	{
		SayIn(IGLeftoverDialogue::Trapped, StorageVoice(), StorageStage == EStorage::Fallen
			? NSLOCTEXT("IGMissingFloor", "LeftoverTrappedFallen", "구석이 더 좁아졌어요. 몸을 뺄 틈이 없어요.")
			: NSLOCTEXT("IGMissingFloor", "LeftoverTrappedTalk", "상자 빼다가 판이 넘어왔어요. 벽에 붙은 게 계속 판을 밀어요."));
		return;
	}
	if (Key == FName(TEXT("Storage.WedgePick")))
	{
		bWedgeInHand = true;
		State.WedgeSocket = NAME_None;
		Take(StorageWedge);
		// 줍는 그 순간의 반응이다. 바로 끼워 넣었으면 밀려서 늦게 뜨지 않는다.
		ThinkIn(IGLeftoverDialogue::Wedge, NSLOCTEXT("IGMissingFloor", "LeftoverWedgePicked", "문 받치는 나무 쐐기야."), 2.4f);
		RefreshStorage();
		return;
	}
	if (Key.ToString().StartsWith(TEXT("Storage.Socket")))
	{
		TryPlaceWedge(Target->Index);
		return;
	}
	if (Key == FName(TEXT("Storage.Wardrobe")))
	{
		PushWardrobe();
		return;
	}
	if (Key == FName(TEXT("Storage.Lift")))
	{
		// 쐐기를 받친 채 판을 다시 세운다. 정우가 안에서 같이 민다.
		State.bBoardFallen = false;
		SetBoardPose(1, true);
		if (Jeongwoo)
		{
			Jeongwoo->Appear(JeongwooTrapSpot, JeongwooTrapYaw, AIGJeongwooFigure::EPose::Hold);
		}
		StorageStage = EStorage::Released;
		PlaySound(UIGToneSequenceSoundWave::CreateBoardStackFall(this), BoardBase + FVector(0.0f, 0.0f, 60.0f), 0.35f, 1.2f);
		GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::FreeJeongwoo, 1.4f, false);
		RefreshStorage();
		return;
	}
	if (Key == FName(TEXT("Storage.Label303")))
	{
		// 지금 사는 집의 짐이다. 같은 말을 해설로 덧붙이지 않는다.
		if (PlayBeat(BeatLabel303Peeled))
		{
			PlaySound(UIGToneSequenceSoundWave::CreatePackingTapeRip(this), FVector(-146.3f, -170.7f, StorageZ + 52.9f), 0.3f, 1.3f);
			ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverLabel303Thought", "303호에서 맡긴 짐이네. 겨울까지만 보관해 달라고 적혀 있어."), 3.6f);
		}
		RefreshStorage();
		return;
	}
	if (Key == FName(TEXT("Storage.Sack")))
	{
		// 관리실 안쪽 방을 못 봤어도 덮개는 맞출 수 있어야 한다. 버릴 짐을 302호로 옮기면서
		// 떼어 낸 조각도 이 마대에 같이 쓸어 담았다.
		const int32 OfficePieces = (HasTaken(PieceA) ? 1 : 0) + (HasTaken(PieceB) ? 1 : 0);
		Take(PieceA);
		Take(PieceB);
		Take(PieceC);
		Take(StorageFrame);
		PlaySound(UIGToneSequenceSoundWave::CreatePlasticBagSetDown(this), PartsSack + FVector(0.0f, 0.0f, 30.0f), 0.5f);
		ThinkAboutItem(OfficePieces == 2
			? NSLOCTEXT("IGMissingFloor", "LeftoverSackThought", "관리실에 있던 거랑 같은 조각이네. 틀도 있어.")
			: OfficePieces == 1
			? NSLOCTEXT("IGMissingFloor", "LeftoverSackTwoPieces", "여기도 조각이 있네. 틀도 같이 있어.")
			: NSLOCTEXT("IGMissingFloor", "LeftoverSackAllPieces", "덮개를 잘라 놓은 건가?"), 3.6f);
		RefreshStorage();
		RefreshAssembly();
		return;
	}
	if (Key == FName(TEXT("Storage.DohaPull")))
	{
		PullDohaBox();
		return;
	}
	HandleAssemblyTarget(Target);
}

void AIGMissingFloorLeftoverDirector::TryPlaceWedge(const int32 Socket)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !bWedgeInHand)
	{
		return;
	}
	FIGLeftoverState& State = Narrative->MutableLeftover();
	bWedgeInHand = false;
	UStaticMeshComponent* WedgeMesh = Props.FindRef(FName(TEXT("Storage.Wedge")));
	if (Socket == 0)
	{
		// 판 밑동과 바닥 틀이 맞닿는 자리. 쐐기가 물리고 판이 더는 밀리지 않는다.
		State.WedgeSocket = WedgeBrace;
		if (WedgeMesh)
		{
			WedgeMesh->SetVisibility(true, true);
			WedgeMesh->SetWorldTransform(FTransform(FRotator(0.0f, 45.0f, 0.0f), WedgeSockets[0] - FVector(0.0f, 0.0f, 2.0f)));
		}
		PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, false), WedgeSockets[0], 0.45f, 1.2f);
		Hush(IGLeftoverDialogue::Wedge);
		ThinkIn(IGLeftoverDialogue::Wedge, NSLOCTEXT("IGMissingFloor", "LeftoverWedgeHeld", "물렸어. 이제 판이 안 밀려."), 2.6f);
	}
	else
	{
		// 바닥이 장판이라 쐐기가 판 밑에서 미끄러져 나온다. 소리 없이도 보인다.
		State.WedgeSocket = WedgeSlipped;
		if (WedgeMesh)
		{
			WedgeMesh->SetVisibility(true, true);
			const FVector Out = WedgeSockets[Socket] + FVector(-16.0f, -16.0f, -2.0f);
			WedgeMesh->SetWorldTransform(FTransform(FRotator(0.0f, 45.0f + 35.0f * Socket, 0.0f), Out));
		}
		PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, true), WedgeSockets[Socket], 0.35f, 1.4f);
		ThinkIn(IGLeftoverDialogue::Wedge, WedgeSlips++ == 0
			? NSLOCTEXT("IGMissingFloor", "LeftoverWedgeSlip1", "장판에서 미끄러져 빠졌어.")
			: NSLOCTEXT("IGMissingFloor", "LeftoverWedgeSlip2", "또 빠졌어. 장판 위라 걸릴 데가 없어."), 3.0f);
		// 빠진 쐐기는 그 자리에서 다시 줍는다.
		if (AIGLeftoverTarget* Pick = FindTarget(FName(TEXT("Storage.WedgePick"))))
		{
			Pick->SetActorLocation(WedgeSockets[Socket] + FVector(-16.0f, -16.0f, 2.0f));
		}
	}
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::PushWardrobe()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Scene || Narrative->GetLeftover().bWardrobeMoved)
	{
		return;
	}
	Narrative->MutableLeftover().bWardrobeMoved = true;
	UStaticMeshComponent* Wardrobe = Scene->GetWardrobe302();
	if (Wardrobe)
	{
		WardrobeFrom = Wardrobe->GetComponentLocation();
		WardrobeMoveStart = GetWorld()->GetTimeSeconds();
		PlaySound(UIGToneSequenceSoundWave::CreateCardboardDrag(this), WardrobeFrom + FVector(0.0f, 0.0f, 20.0f), 0.85f, 0.6f, 200.0f, 1800.0f);
		Caption(NSLOCTEXT("IGMissingFloor", "LeftoverWardrobeCaption", "[장롱 다리가 장판을 긁으며 밀리는 소리]"), WardrobeFrom, 2.6f);
		GetWorldTimerManager().SetTimer(WardrobeTimer, this, &AIGMissingFloorLeftoverDirector::TickWardrobeMove, 1.0f / 60.0f, true);
	}
	if (UWorld* World = GetWorld())
	{
		if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
		{
			Noise->ReportNoiseUnmasked(WardrobeFrom, 0.45f, this);
		}
	}
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::TickWardrobeMove()
{
	// 끝나면 자기 타이머를 지우고 멤버를 계속 쓴다. 람다로 걸면 지우는 순간 람다 본문이 해제돼서
	// 그 뒤 줄이 해제된 메모리를 읽는다(배포본에서 크래시). 그래서 멤버 함수로 건다.
	UStaticMeshComponent* Moving = Scene ? Scene->GetWardrobe302() : nullptr;
	if (!Moving)
	{
		GetWorldTimerManager().ClearTimer(WardrobeTimer);
		WardrobeMoveStart = -1.0;
		return;
	}
	const float Alpha = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - WardrobeMoveStart) / 1.8), 0.0f, 1.0f);
	Moving->SetWorldLocation(FMath::Lerp(WardrobeFrom, FVector(-138.0f, -85.0f, StorageZ), Alpha * Alpha * (3.0f - 2.0f * Alpha)));
	if (Alpha >= 1.0f)
	{
		GetWorldTimerManager().ClearTimer(WardrobeTimer);
		WardrobeMoveStart = -1.0;
		// 정우가 아직 판 뒤에 있을 때의 발견이다. 정우를 꺼낸 뒤에는 이 말이 뒤늦게 뜨지 않는다. 그 점검구가
		// 판을 누르던 틈보다 크다는 것, 그래서 무엇이 옮겨 갈지는 보고 듣는 사람이 잇는다.
		if (AIGAccessHatch* LargeHatch = Hatches.FindRef(GapLarge))
		{
			// 닫힌 점검구는 바람 소리를 내지 않아서 예전에는 자막만 떴다. 둘레 틈으로 새는 소리를 실제로 낸다.
			LargeHatch->PlayDraftThroughSeams(2.6f);
			Caption(NSLOCTEXT("IGMissingFloor", "LeftoverHatchDraftCaption", "[점검구 안으로 바람이 빨려 드는 소리]"),
				LargeHatch->GetActorLocation(), 2.6f);
		}
		ThinkIn(IGLeftoverDialogue::Trapped, NSLOCTEXT("IGMissingFloor", "LeftoverWardrobeHatch", "장롱 뒤에 점검구가 있었어."), 2.6f);
		RefreshStorage();
	}
}

void AIGMissingFloorLeftoverDirector::ReleaseBoard()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || StorageStage != EStorage::Trapped)
	{
		return;
	}
	const bool bBraced = Narrative->GetLeftover().WedgeSocket == WedgeBrace;
	StorageStageAt = GetWorld()->GetTimeSeconds();
	if (bBraced)
	{
		// 쐐기가 밑동을 잡고 있다. 판은 그대로 서 있고 정우가 밀고 나온다.
		StorageStage = EStorage::Released;
		// 갇혀서 부르던 말과 판 두드리는 소리는 끝난 상황이라 지금 거둔다. 정우는 「풀렸어요. 밀어
		// 볼게요.」를 다 한 뒤에 판을 민다. 예전에는 이 말도 갇힘 사건으로 내고 2.2초 타이머로 꺼내며
		// 그 사건을 거둬서, 앞줄에 밀려 늦게 뜬 이 말이 0.4초 만에 사라졌다(10-19 night3av).
		Hush(IGLeftoverDialogue::Trapped);
		const FText ReleasedLine = NSLOCTEXT("IGMissingFloor", "LeftoverReleasedBraced", "어, 판이 풀렸어요. 밀어 볼게요.");
		// 말이 다 읽히면(끊기거나 밀려서 버려져도) 판을 민다. 그 전에는 WatchReleaseLine이 기다린다.
		// 끝 알림이 먼저 오면 같은 타이머를 덮으니 둘이 겹쳐 두 번 밀지 않는다.
		GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::WatchReleaseLine,
			AIGHorrorHUD::EstimateDialogueSeconds(ReleasedLine) + 0.3f, false);
		const TWeakObjectPtr<AIGMissingFloorLeftoverDirector> WeakThis(this);
		FIGDialogueScope Scope;
		Scope.Context = IGLeftoverDialogue::Released;
		Scope.Owner = this;
		Scope.Lifetime = EIGDialogueLifetime::Story;
		Scope.OnEnded = [WeakThis](EIGDialogueEndReason)
		{
			AIGMissingFloorLeftoverDirector* Self = WeakThis.Get();
			// 이미 다른 길(다시 들어온 방, 거둔 말)로 꺼냈으면 그 뒤 인사 타이머를 덮지 않는다.
			if (Self && Self->StorageStage == EStorage::Released)
			{
				// 말끝과 판 미는 소리 사이에 숨 한 번.
				Self->GetWorldTimerManager().SetTimer(
					Self->SceneTimer, Self, &AIGMissingFloorLeftoverDirector::FreeJeongwoo, 0.3f, false);
			}
		};
		Speak(StorageVoice(), ReleasedLine, MoveTemp(Scope), 0.0f);
	}
	else
	{
		// 받친 게 없다. 누르던 몸이 떠나자 밑동이 미끄러지며 판이 더 눕는다. 소리가 크다. 밑동이 발끝까지
		// 들어와 정우가 한 발 물러선다.
		StorageStage = EStorage::Fallen;
		Narrative->MutableLeftover().bBoardFallen = true;
		SetBoardPose(2, true);
		if (Jeongwoo)
		{
			Jeongwoo->Appear(JeongwooFallenSpot, JeongwooFallenYaw, AIGJeongwooFigure::EPose::Hold);
		}
		PlaySound(UIGToneSequenceSoundWave::CreateBoardStackFall(this), BoardBase + FVector(0.0f, 0.0f, 50.0f), 0.95f, 0.95f, 200.0f, 2200.0f);
		Caption(NSLOCTEXT("IGMissingFloor", "LeftoverBoardFallCaption", "[큰 판이 미끄러지며 쾅 쓰러지는 소리]"), BoardBase, 2.8f);
		if (UWorld* World = GetWorld())
		{
			if (UIGNoiseSubsystem* Noise = World->GetSubsystem<UIGNoiseSubsystem>())
			{
				Noise->ReportNoiseUnmasked(BoardBase, 0.85f, this);
			}
		}
		SayIn(IGLeftoverDialogue::Trapped, StorageVoice(), NSLOCTEXT("IGMissingFloor", "LeftoverFallenLine", "괜찮아요! 근데 판이 더 내려왔어요."));
		GetWorldTimerManager().SetTimer(SceneTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ThinkIn(IGLeftoverDialogue::Trapped, NSLOCTEXT("IGMissingFloor", "LeftoverFallenThought", "아래가 밀리면서 판이 내려앉았어."), 3.4f);
		}), 2.6f, false);
	}
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::WatchReleaseLine()
{
	if (StorageStage != EStorage::Released)
	{
		return;
	}
	// 화면이 그려지는 동안 줄이 아직 떠 있거나 앞줄에 밀려 있으면 끝 알림을 기다린다.
	// 그려지지 않는 실행(자막을 숨긴 촬영, 화면 없는 검사)은 HUD가 줄을 넘기지 않아 끝 알림이
	// 오지 않는다. 그때는 읽었을 만큼 기다린 지금 말을 거두고 민다.
	if (AIGHorrorHUD::IsPresentingDialogue(this)
		&& AIGHorrorHUD::HasDialogueInContext(this, IGLeftoverDialogue::Released))
	{
		GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::WatchReleaseLine, 0.5f, false);
		return;
	}
	Hush(IGLeftoverDialogue::Released);
	FreeJeongwoo();
}

void AIGMissingFloorLeftoverDirector::FreeJeongwoo()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Jeongwoo || (StorageStage != EStorage::Released))
	{
		return;
	}
	StorageStage = EStorage::Freed;
	StorageStageAt = GetWorld()->GetTimeSeconds();
	Narrative->MutableLeftover().JeongwooState = Freed;
	Hush(IGLeftoverDialogue::Trapped);
	SetBoardPose(3, true);
	PlaySound(UIGToneSequenceSoundWave::CreateCardboardDrag(this), DohaBoxUnderBoard.GetLocation() + FVector(0.0f, 0.0f, 20.0f), 0.6f, 0.8f);
	Jeongwoo->SetBlocksPlayer(false);
	// 판 뒷면을 짚고 있던 두 손으로 판을 밀어 낸다. 판이 비켜나면 물러나 폰 쪽으로 돌아서서 쪼그려
	// 숨을 고르고(JeongwooCatchBreath), 다 고르면 폰을 집으며 일어나 걸어 나온다.
	bJeongwooUp = false;
	Jeongwoo->Appear(JeongwooTrapSpot, JeongwooTrapYaw, AIGJeongwooFigure::EPose::Hold);
	// 판이 다 돌아간 뒤(1.2초)에 물러선다. 그 전에 걸으면 돌아가는 판 속으로 발을 디뎠다.
	GetWorldTimerManager().SetTimer(JeongwooWalkTimer, this, &AIGMissingFloorLeftoverDirector::JeongwooCatchBreath, 1.25f, false);
	GetWorldTimerManager().SetTimer(SceneTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (StorageStage != EStorage::Freed)
		{
			// 그 사이 상자를 당겨 받치러 갔다. 인사는 걸어가며 짧게만 한다.
			SayIn(IGLeftoverDialogue::Freed, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverFreedLine", "살았다… 고마워요."), true);
			return;
		}
		const bool bBoxLeft = !HasTaken(DohaBox);
		if (PlayBeat(JeongwooIntroBeat))
		{
			// 낮에 한 번도 못 만났다. 판에서 나와서야 이름을 댄다.
			SayIn(IGLeftoverDialogue::Freed, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverFreedIntro", "살았다… 고마워요. 저 202호 정우예요."), true);
		}
		else
		{
			SayIn(IGLeftoverDialogue::Freed, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverFreedLine", "살았다… 고마워요."), true);
		}
		if (Jeongwoo)
		{
			Jeongwoo->SetBlocksPlayer(true);
		}
		// 말이 다 끝나고 한숨 돌린 뒤 문으로 간다. 그 사이 남은 물건을 둘러볼 수 있고, 상자를 당기면 판부터
		// 같이 받친다(JeongwooLeave가 받치는 중이면 하지 않는다).
		const auto GoToDoor = [this]()
		{
			if (StorageStage == EStorage::Freed)
			{
				GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::JeongwooLeave, 2.0f, false);
			}
		};
		if (bBoxLeft)
		{
			SayThen(IGLeftoverDialogue::Freed, JeongwooName(),
				NSLOCTEXT("IGMissingFloor", "LeftoverFreedBoxLine", "그 상자… 아직 판 밑에 걸려 있어요."), 8.0f, GoToDoor);
		}
		else
		{
			FTimerHandle Wait;
			GetWorldTimerManager().SetTimer(Wait, FTimerDelegate::CreateWeakLambda(this, GoToDoor), 3.2f, false);
		}
	}), 1.5f, false);
	RefreshStorage();
	UE_LOG(LogTemp, Display, TEXT("LEFTOVER_N3 freed"));
}

void AIGMissingFloorLeftoverDirector::JeongwooCatchBreath()
{
	if (!Jeongwoo || StorageStage != EStorage::Freed)
	{
		return;
	}
	// 판이 비켜났다. 판 뒤 자리에서는 쪼그릴 수 없어(구석 벽) 한 걸음 물러나 바닥의 폰 쪽으로 돌아서서
	// 쪼그려 앉아 숨을 고른다. 인사는 이 자세로 한다. 걷고 돌아서는 데 1초쯤 걸린다.
	Jeongwoo->WalkRoute({JeongwooTrapSpot, JeongwooBreathSpot}, false, AIGJeongwooFigure::EPose::Crouch, 60.0f,
		JeongwooBreathYaw);
	// 풀려나고 4.1초 뒤에 일어난다. 판이 다 돌기를 기다린 만큼 숨 고르는 시간을 줄여 일어나는 때는 그대로다.
	GetWorldTimerManager().SetTimer(JeongwooWalkTimer, this, &AIGMissingFloorLeftoverDirector::WalkJeongwooOut, 2.85f, false);
}

void AIGMissingFloorLeftoverDirector::WalkJeongwooOut()
{
	if (!Jeongwoo || StorageStage != EStorage::Freed)
	{
		return;
	}
	// 일어나며 손 앞의 폰을 집는다(RefreshStorage가 폰과 불을 거둔다).
	bJeongwooUp = true;
	RefreshStorage();
	// 바닥 틀 끝(61, 52)과 밀려난 판 밑동 사이는 33 cm라 두 발이 다 비켜 지날 수 없다. 발은 몸 옆 23 cm,
	// 앞뒤 31 cm까지 나가니 높이 4 cm 바닥 틀은 밟고 판 밑동과는 그만큼 둔다. 서쪽으로 곧게 나와 판 서쪽 끝까지는
	// 북벽 쪽으로 조금씩만 오른다. 북서로 꺾어 오르면 앞으로 내딛은 왼발이 북벽 밑 턱을 찼고, 판 끝을 스치듯 돌던
	// 예전 길은 팔이 판을 30 cm 지나갔다.
	Jeongwoo->WalkRoute({JeongwooBreathSpot, FVector(60.0f, 50.5f, StorageZ), FVector(40.0f, 52.0f, StorageZ),
		FVector(24.0f, 55.0f, StorageZ), FVector(8.0f, 55.0f, StorageZ), FVector(-18.0f, 36.0f, StorageZ), JeongwooOutSpot},
		false, AIGJeongwooFigure::EPose::Idle, 80.0f);
}

void AIGMissingFloorLeftoverDirector::PullDohaBox()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Jeongwoo)
	{
		return;
	}
	if (StorageStage == EStorage::Freed || StorageStage == EStorage::Leaving)
	{
		// 판을 받쳐 줄 사람이 있다. 정우가 판 앞으로 간다(문을 잡고 있었으면 돌아온다).
		GetWorldTimerManager().ClearTimer(SceneTimer);
		TArray<FVector> Route{Jeongwoo->GetFeet()};
		// 문을 잡고 기다린다던 말은 이제 맞지 않는다.
		Hush(IGLeftoverDialogue::DoorWait);
		if (StorageStage == EStorage::Leaving)
		{
			SayIn(IGLeftoverDialogue::Brace, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverBraceAgain", "상자요? 잠깐만요, 판 잡을게요."));
			bBraceAgainSpoken = true;
			// 복도에서 기다리고 있었으면 문간 가운데로 들어온다. 그래야 문설주와 벽 모서리를 안 뚫는다.
			// 아직 문으로 가던 길이면 그 자리에서 돌아선다(예전에는 복도까지 나갔다 들어왔다).
			const FVector Feet = Jeongwoo->GetFeet();
			if (Feet.Y < -238.0f)
			{
				if (Feet.X < JeongwooCorridorBend.X)
				{
					Route.Add(JeongwooCorridorBend);
				}
				Route.Append({JeongwooDoorwayOut, FVector(JeongwooDoorLaneX, -200.0f, StorageZ)});
			}
		}
		else
		{
			// 판 뒤에서 걸어 나오던 중이면 판 서쪽 끝을 마저 돌아 방 가운데로 나온다.
			if (Jeongwoo->GetFeet().Y > 20.0f)
			{
				Route.Append({FVector(-18.0f, 36.0f, StorageZ), JeongwooOutSpot});
			}
			// 상자를 당기는 유담은 상자 서쪽 (25, -41) 언저리에 선다. 방 가운데에서 받치는 자리로 곧장 가면 22 cm
			// 곁을 지나 몸이 유담을 뚫어서, 남서쪽으로 크게 돌아 60 cm 밖을 지난다.
			Route.Add(FVector(-40.0f, -105.0f, StorageZ));
		}
		StorageStage = EStorage::Bracing;
		StorageStageAt = GetWorld()->GetTimeSeconds();
		// 문간 쪽에서 오면 조립대 상자(X -4..72, Y -210..-160) 북쪽으로 돈다. 받치는 자리로 곧장 가로지르면
		// 발이 상자에 묻혔다.
		if (Route.Last().Y < -140.0f)
		{
			Route.Add(FVector(JeongwooDoorLaneX, -140.0f, StorageZ));
		}
		// 마지막 15 cm는 판을 보고 걸어 들어온다(도착하면 판 쪽 70도로 선다).
		Route.Append({JeongwooBraceSpot - FVector(5.1f, 14.1f, 0.0f), JeongwooBraceSpot});
		Jeongwoo->WalkRoute(Route, false, AIGJeongwooFigure::EPose::Brace, 90.0f);
		RefreshStorage();
		return;
	}
	if (StorageStage != EStorage::Bracing || !bBraceHeld || BoxSlideStart >= 0.0)
	{
		return;
	}
	++DohaBoxPulls;
	// 당길 때마다 받친 시간을 다시 센다.
	StorageStageAt = GetWorld()->GetTimeSeconds();
	if (DohaBoxPulls == 1)
	{
		// 한 뼘쯤 끌려 나오다 모서리가 판에 걸려 멈춘다.
		SlideDohaBox(7.0f, 0.3f, false);
		PlaySound(UIGToneSequenceSoundWave::CreateCardboardDrag(this), PushedAside(DohaBoxUnderBoard).GetLocation() + FVector(0.0f, 0.0f, 15.0f), 0.55f, 0.9f);
		SayIn(IGLeftoverDialogue::BoxStuck, YudamName(), NSLOCTEXT("IGMissingFloor", "LeftoverBoxStuck", "잠깐만요. 안 빠져요."));
		SayIn(IGLeftoverDialogue::BoxStuck, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverBoxStuckReply", "모서리가 판에 걸렸어요. 조금만 더요."));
		return;
	}
	// 빠졌다. 걸렸다는 말과 받치는 동안의 말은 이제 지난 일이다. 안에 오빠의 공구 주머니가 있다.
	Hush(IGLeftoverDialogue::BoxStuck);
	Hush(IGLeftoverDialogue::Brace);
	// 걸렸던 모서리가 빠지며 상자가 발치까지 끌려 나온다. 다 나오면 유담이 챙긴다.
	SlideDohaBox(40.0f, 0.55f, true);
	Take(DohaBox);
	Take(ToolPouch);
	AIGNightThreatDirector::HoldQuietAfterDiscovery(this, 60.0f);
	PlaySound(UIGToneSequenceSoundWave::CreateToolRollClink(this), PushedAside(DohaBoxUnderBoard).TransformPosition(FVector(-40.0f, 0.0f, 20.0f)), 0.55f);
	ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverPouchThought", "오빠 공구 주머니야. 집에 가져가자."), 3.2f);
	StorageStage = EStorage::Freed;
	bBraceHeld = false;
	// 상자가 다 미끄러져 나온 뒤(0.55초)에 판을 놓고 물러난다. 바로 걸으면 나오는 상자 쪽으로 디딘 발이
	// 상자에 묻혔다.
	GetWorldTimerManager().SetTimer(JeongwooWalkTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (Jeongwoo && StorageStage == EStorage::Freed && !Jeongwoo->IsWalking())
		{
			Jeongwoo->WalkRoute({Jeongwoo->GetFeet(), JeongwooOutSpot}, false, AIGJeongwooFigure::EPose::Idle, 90.0f);
		}
	}), 0.6f, false);
	GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::JeongwooLeave, 3.0f, false);
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::JeongwooLeave()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Jeongwoo || (StorageStage != EStorage::Freed && StorageStage != EStorage::Bracing))
	{
		return;
	}
	if (StorageStage == EStorage::Freed && Jeongwoo->IsWalking())
	{
		// 판 뒤에서 아직 걸어 나오는 중이다. 다 나온 뒤에 문으로 간다.
		GetWorldTimerManager().SetTimer(SceneTimer, this, &AIGMissingFloorLeftoverDirector::JeongwooLeave, 0.5f, false);
		return;
	}
	// 정우가 먼저 302호 문으로 가서 문을 잡고 기다린다. 유담이 문을 지나 나오면 같이 나간 것이고,
	// 남아서 더 보면 기다리다가 먼저 내려간다. 상자를 당기면 돌아와 판을 받친다.
	StorageStage = EStorage::Leaving;
	StorageStageAt = GetWorld()->GetTimeSeconds();
	bBraceHeld = false;
	GetWorldTimerManager().ClearTimer(BraceTimer);
	Hush(IGLeftoverDialogue::Brace);
	const bool bBoxLeft = !HasTaken(DohaBox);
	SayIn(IGLeftoverDialogue::DoorWait, JeongwooName(), bBoxLeft
		? NSLOCTEXT("IGMissingFloor", "LeftoverLeaveBoxLine", "문 잡고 있을게요. 상자 뺄 거면 말해요, 판 잡아 줄게요.")
		: NSLOCTEXT("IGMissingFloor", "LeftoverLeaveLine", "문 잡고 있을게요. 더 볼 거 있으면 보고 나와요."), true);
	// 문간 가운데로 나가 복도 남쪽으로 비켜 돈 다음, 문간 쪽으로 돌아서서 문설주를 잡는다. 문간을 나서자마자
	// 문설주 옆으로 꺾으면 오른팔이 문설주와 복도 북벽을 뚫었다.
	Jeongwoo->WalkRoute({Jeongwoo->GetFeet(), FVector(JeongwooDoorLaneX, -120.0f, StorageZ), FVector(JeongwooDoorLaneX, -222.0f, StorageZ),
		JeongwooDoorwayOut, JeongwooCorridorBend, JeongwooDoorSpot}, false, AIGJeongwooFigure::EPose::HoldDoor, 100.0f,
		JeongwooDoorYaw);
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::JeongwooTakeHold()
{
	if (StorageStage != EStorage::Bracing || !Jeongwoo || Jeongwoo->IsWalking())
	{
		return;
	}
	bBraceHeld = true;
	// 받친 채 기다리는 시간은 손에 힘을 실은 때부터 센다.
	StorageStageAt = GetWorld()->GetTimeSeconds();
	// 판이 두 손에 실리며 한 번 삐걱한다. 손이 닿는 높이(발 앞 60 cm, 130 cm 남짓)에서 난다.
	const FVector Hands = Jeongwoo->GetFeet() + Jeongwoo->GetActorForwardVector() * 60.0f + FVector(0.0f, 0.0f, 130.0f);
	PlaySound(IGAudio::Sample(TEXT("Settle_Creak_1")), Hands, 0.5f, 1.15f, 60.0f, 900.0f);
	// 다시 불려 온 길이면 오면서 이미 「판 잡을게요」라고 했다. 같은 부탁을 처음처럼 되풀이하지 않는다.
	if (bBraceAgainSpoken)
	{
		bBraceAgainSpoken = false;
		SayIn(IGLeftoverDialogue::Brace, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverBraceReady", "잡았어요. 당겨요."));
	}
	else
	{
		SayIn(IGLeftoverDialogue::Brace, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverBraceLine", "제가 받칠게요. 상자부터 당겨요."));
	}
	RefreshStorage();
}

bool AIGMissingFloorLeftoverDirector::IsBraceHeld() const
{
	return StorageStage == EStorage::Bracing && bBraceHeld;
}

bool AIGMissingFloorLeftoverDirector::IsPhoneTorchOn() const
{
	return PhoneTorch && PhoneTorch->Intensity > 0.0f;
}

void AIGMissingFloorLeftoverDirector::SlideDohaBox(const float Distance, const float Seconds, const bool bTakeAtEnd)
{
	UStaticMeshComponent* Box = Props.FindRef(FName(TEXT("Storage.DohaBox")));
	if (!Box)
	{
		return;
	}
	// 당기는 쪽은 상자의 손잡이 면(이름표 면, 상자 기준 -X)이다. 바닥을 따라 수평으로 끌려 나온다.
	const FVector Pull = Box->GetComponentQuat().RotateVector(FVector(-1.0f, 0.0f, 0.0f)).GetSafeNormal2D();
	BoxSlideFrom = Box->GetComponentLocation();
	BoxSlideTo = BoxSlideFrom + Pull * Distance;
	BoxSlideStart = GetWorld()->GetTimeSeconds();
	BoxSlideSeconds = FMath::Max(Seconds, 0.05f);
	bBoxSlideTake = bTakeAtEnd;
	GetWorldTimerManager().SetTimer(BoxSlideTimer, this, &AIGMissingFloorLeftoverDirector::TickBoxSlide, 1.0f / 60.0f, true);
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::TickBoxSlide()
{
	// 멤버 함수로 건 타이머다(끝에 자기 타이머를 지우고 멤버를 계속 쓴다).
	const float Alpha = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - BoxSlideStart) / BoxSlideSeconds), 0.0f, 1.0f);
	// 끌리다 걸리면 뚝 멈춘다. 빠질 때는 끝에서 천천히 선다.
	const float Ease = bBoxSlideTake ? 1.0f - FMath::Square(1.0f - Alpha) : FMath::Sin(Alpha * UE_HALF_PI);
	const FVector Where = FMath::Lerp(BoxSlideFrom, BoxSlideTo, Ease);
	for (const TCHAR* Key : {TEXT("Storage.DohaBox"), TEXT("Storage.DohaLabel"), TEXT("Storage.DohaMark")})
	{
		if (UStaticMeshComponent* Part = Props.FindRef(FName(Key)))
		{
			Part->SetWorldLocation(Where);
		}
	}
	if (Alpha < 1.0f)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(BoxSlideTimer);
	BoxSlideStart = -1.0;
	if (bBoxSlideTake)
	{
		// 챙겼다. 숨긴 소품은 다음에 이 밤을 다시 세울 때 원래 자리에서 시작한다.
		for (const TCHAR* Key : {TEXT("Storage.DohaBox"), TEXT("Storage.DohaLabel"), TEXT("Storage.DohaMark")})
		{
			if (UStaticMeshComponent* Part = Props.FindRef(FName(Key)))
			{
				Part->SetWorldLocation(BoxSlideFrom);
			}
		}
	}
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::JeongwooStopBracing()
{
	if (StorageStage != EStorage::Bracing || !Jeongwoo)
	{
		return;
	}
	Hush(IGLeftoverDialogue::Brace);
	SayIn(IGLeftoverDialogue::DoorWait, JeongwooName(), NSLOCTEXT("IGMissingFloor", "LeftoverBraceRelease", "판 놓을게요. 상자는 이따 다시 해요."));
	JeongwooLeave();
}

void AIGMissingFloorLeftoverDirector::JeongwooGoDownstairs(const bool bTogether)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Jeongwoo)
	{
		return;
	}
	if (Narrative)
	{
		// 같이 나왔든 먼저 내려갔든 유담이 꺼내 준 것이다. 낮의 문자와 결말이 이 상태를 본다.
		Narrative->MutableLeftover().JeongwooState = LeftTogether;
		if (bTogether)
		{
			Narrative->MarkBeatPlayed(BeatOut);
		}
	}
	StorageStage = EStorage::Gone;
	// 문을 잡고 있겠다는 말과 받치는 말은 이제 지난 일이다.
	Hush(IGLeftoverDialogue::DoorWait);
	Hush(IGLeftoverDialogue::Brace);
	Say(JeongwooName(), bTogether
		? NSLOCTEXT("IGMissingFloor", "LeftoverByeLine", "짐은 낮에 마저 뺄게요. 들어가세요.")
		: NSLOCTEXT("IGMissingFloor", "LeftoverGoAheadLine", "저 먼저 내려갈게요. 문은 열어 둘게요. 오래 있지 마요."));
	Jeongwoo->WalkRoute({Jeongwoo->GetFeet(), FVector(-120.0f, -300.0f, StorageZ), AIGPrologueWorldScene::GetStairDoorwayFeet(2)},
		false, AIGJeongwooFigure::EPose::Idle, 110.0f);
	if (Manager)
	{
		Manager->SetAvoidingStorage(false);
	}
	RefreshStorage();
}

void AIGMissingFloorLeftoverDirector::UpdateJeongwooArrival()
{
	if (!Jeongwoo || !bHourActive)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	// 구출 뒤 말이 끝났는데 문으로 가는 타이머가 없다(불러온 밤 등). 곧장 문으로 간다.
	if (StorageStage == EStorage::Freed && !Jeongwoo->IsWalking() && Now - StorageStageAt > 12.0
		&& !GetWorldTimerManager().IsTimerActive(SceneTimer))
	{
		JeongwooLeave();
		return;
	}
	if (StorageStage == EStorage::Bracing && !Jeongwoo->IsWalking())
	{
		// 판을 받친 채 유담이 방을 나갔거나 오래 안 당겼다. 받치는 장면이 밤 내내 남지 않게 판을 놓는다.
		if (!StorageRoomBoxContainsPlayer() || Now - StorageStageAt > BraceWaitSeconds)
		{
			JeongwooStopBracing();
		}
		return;
	}
	if (StorageStage != EStorage::Leaving || Jeongwoo->IsWalking())
	{
		return;
	}
	// 유담이 302호를 나와 복도에 서면 같이 나온 것이다. 남아서 더 보면 기다리다가 먼저 내려간다.
	if (!StorageRoomBoxContainsPlayer())
	{
		JeongwooGoDownstairs(true);
	}
	else if (Now - StorageStageAt > DoorWaitSeconds)
	{
		JeongwooGoDownstairs(false);
	}
}

bool AIGMissingFloorLeftoverDirector::StorageRoomBoxContainsPlayer() const
{
	const FVector Feet = GetPlayerFeet();
	return Feet.X > -165.0f && Feet.X < 125.0f && Feet.Y > -218.0f && Feet.Y < 90.0f
		&& Feet.Z > StorageZ - 30.0f && Feet.Z < StorageZ + 120.0f;
}

void AIGMissingFloorLeftoverDirector::SelfEscapeAtDawn()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || GetNightIndex() != 3)
	{
		return;
	}
	FIGLeftoverState& State = Narrative->MutableLeftover();
	if (State.JeongwooState == Trapped || State.JeongwooState == Freed)
	{
		// 새벽이 오며 누르던 것이 풀렸다. 판이 이미 풀려 밀고 나오던 참(Released)이면 유담이 꺼낸 것이고,
		// 판 뒤에 갇혀 있었으면 정우는 혼자 판을 밀고 나갔다.
		const bool bRescued = State.JeongwooState == Freed || StorageStage == EStorage::Released;
		State.JeongwooState = bRescued ? LeftTogether : SelfEscaped;
	}
	StorageStage = EStorage::Idle;
	bBraceAgainSpoken = false;
	bBraceHeld = false;
	GetWorldTimerManager().ClearTimer(BraceTimer);
	if (Jeongwoo)
	{
		Jeongwoo->Vanish();
	}
	if (Manager)
	{
		Manager->SetAvoidingStorage(false);
	}
}

// -- 덮개 조립(P6) ------------------------------------------------------------------

void AIGMissingFloorLeftoverDirector::BuildAssembly()
{
	FrameRoot = NewObject<USceneComponent>(this, TEXT("CoverFrameRoot"));
	FrameRoot->SetupAttachment(PropRoot);
	FrameRoot->SetMobility(EComponentMobility::Movable);
	FrameRoot->RegisterComponent();
	FrameRoot->SetWorldLocationAndRotation(AssemblyCenter, FrameLyingQuat());
	const auto MakeMesh = [this](const TCHAR* Name, const TCHAR* MeshName, USceneComponent* Parent)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this, Name);
		Component->SetupAttachment(Parent);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Mesh(MeshName));
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->bDisallowNanite = true;
		Component->RegisterComponent();
		return Component;
	};
	MakeMesh(TEXT("CoverFrameMesh"), TEXT("SM_CoverFrame"), FrameRoot);
	for (int32 Clamp = 0; Clamp < 4; ++Clamp)
	{
		UStaticMeshComponent* Component = MakeMesh(*FString::Printf(TEXT("CoverClamp%d"), Clamp), TEXT("SM_CoverClamp"), FrameRoot);
		Clamps.Add(Component);
	}
	const TCHAR* PieceNames[3] = {TEXT("SM_CoverPieceA"), TEXT("SM_CoverPieceB"), TEXT("SM_CoverPieceC")};
	for (int32 Piece = 0; Piece < 3; ++Piece)
	{
		UStaticMeshComponent* Component = MakeMesh(*FString::Printf(TEXT("CoverPiece%d"), Piece), PieceNames[Piece], PropRoot);
		PieceMeshes.Add(Component);
		if (Piece < 2)
		{
			UStaticMeshComponent* Flap = MakeMesh(*FString::Printf(TEXT("CoverFlap%d"), Piece),
				Piece == 0 ? TEXT("SM_CoverFlapA") : TEXT("SM_CoverFlapB"), Component);
			Flap->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
			FlapMeshes.Add(Flap);
		}
	}
	for (int32 Clamp = 0; Clamp < 4; ++Clamp)
	{
		SetClamp(Clamp, 0);
	}
	const auto Bind = [this](AIGLeftoverTarget* Target, const bool bTap)
	{
		if (!Target)
		{
			return;
		}
		Target->OnCompleted.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleStorageTarget);
		if (bTap)
		{
			Target->SetTapAction(true);
			Target->OnTapped.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleStorageTap);
		}
	};
	for (int32 Piece = 0; Piece < 3; ++Piece)
	{
		if (AIGLeftoverTarget* Target = SpawnTarget(FName(*FString::Printf(TEXT("Assembly.Pick%d"), Piece)), PieceFloor[Piece] + FVector(0.0f, 0.0f, 3.0f),
				FRotator::ZeroRotator, FVector(20.0f, 22.0f, 4.0f), NSLOCTEXT("IGMissingFloor", "LeftoverPiecePickPrompt", "집기"), 0.0f, 0.03f))
		{
			Target->Index = Piece;
			Bind(Target, false);
		}
	}
	if (AIGLeftoverTarget* Held = SpawnTarget(FName(TEXT("Assembly.Held")), AssemblyHover, FRotator::ZeroRotator,
			FVector(22.0f, 22.0f, 14.0f), NSLOCTEXT("IGMissingFloor", "LeftoverHeldPrompt", "돌리기\n뒤집기"), 0.55f, 0.02f))
	{
		// 누르면 돌리고 길게 누르면 뒤집는다. 안내의 둘째 줄이 길게 눌러 하는 동작이다.
		Held->Tags.AddUnique(FName(TEXT("MissingFloor.Prompt.HoldAlternative")));
		Bind(Held, true);
	}
	const FVector2D SlotCenter[3] = {FVector2D(-14.5f, 0.0f), FVector2D(14.0f, 17.5f), FVector2D(14.0f, -17.5f)};
	const FVector2D SlotHalf[3] = {FVector2D(15.0f, 34.0f), FVector2D(15.0f, 16.0f), FVector2D(15.0f, 16.0f)};
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		// 누운 틀에서 덮개 Y는 월드 Y, 덮개 Z는 월드 X다.
		const FVector World = AssemblyCenter + FVector(SlotCenter[Slot].Y, SlotCenter[Slot].X, 3.0f);
		if (AIGLeftoverTarget* Target = SpawnTarget(FName(*FString::Printf(TEXT("Assembly.Slot%d"), Slot)), World,
				FRotator::ZeroRotator, FVector(SlotHalf[Slot].Y, SlotHalf[Slot].X, 2.0f),
				NSLOCTEXT("IGMissingFloor", "LeftoverSlotPrompt", "대 보기"), 0.0f, 0.04f))
		{
			Target->Index = Slot;
			Bind(Target, false);
		}
	}
	Bind(SpawnTarget(FName(TEXT("Assembly.Flip")), AssemblyCenter + FVector(0.0f, 0.0f, 4.0f), FRotator::ZeroRotator,
		FVector(36.0f, 32.0f, 3.0f), NSLOCTEXT("IGMissingFloor", "LeftoverAssemblyFlipPrompt", "뒤집어 보기"), 0.6f, 0.06f), false);
	Bind(SpawnTarget(FName(TEXT("Assembly.Membrane")), AssemblyCenter + FVector(29.0f, 0.0f, 4.0f), FRotator::ZeroRotator,
		FVector(8.0f, 30.0f, 3.0f), NSLOCTEXT("IGMissingFloor", "LeftoverMembranePrompt", "들춰 보기"), 0.9f, 0.05f), false);
	Bind(SpawnTarget(FName(TEXT("Assembly.Take")), AssemblyCenter + FVector(0.0f, 0.0f, 5.0f), FRotator::ZeroRotator,
		FVector(36.0f, 32.0f, 4.0f), NSLOCTEXT("IGMissingFloor", "LeftoverCoverTakePrompt", "챙기기"), 0.0f, 0.06f), false);
	// 5층 원래 자리. 덧판 앞에서 대 본다.
	if (AIGLeftoverTarget* Site = SpawnTarget(FName(TEXT("Annex.SiteMatch")), SiteMatchSpot, FRotator::ZeroRotator,
			FVector(4.0f, 32.0f, 45.0f), NSLOCTEXT("IGMissingFloor", "LeftoverSitePrompt", "대 보기"), 1.0f, 0.06f))
	{
		Site->OnCompleted.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleSiteMatch);
	}
	// 대 본 뒤 벽 밑에 기대 둔 덮개. 틀과 조각 셋이 한 장으로 맞춰져 있다.
	SpawnProp(FName(TEXT("Annex.CoverLean")), Mesh(TEXT("SM_CoverFrame")), SiteLean, false);
	SpawnProp(FName(TEXT("Annex.CoverLeanA")), Mesh(TEXT("SM_CoverPieceA")), SiteLean, false);
	SpawnProp(FName(TEXT("Annex.CoverLeanB")), Mesh(TEXT("SM_CoverPieceB")), SiteLean, false);
	SpawnProp(FName(TEXT("Annex.CoverLeanC")), Mesh(TEXT("SM_CoverPieceC")), SiteLean, false);
}

FTransform AIGMissingFloorLeftoverDirector::PieceHoverTransform(const int32 Piece) const
{
	const FQuat Base = FrameLyingQuat();
	const FQuat StateQ = CoverStateQuat(HeldRotation, bHeldFlipped);
	const FQuat World = Base * StateQ;
	const FVector Offset = World.RotateVector(-PieceCentroid[FMath::Clamp(Piece, 0, 2)]);
	return FTransform(World, AssemblyHover + Offset);
}

void AIGMissingFloorLeftoverDirector::SetClamp(const int32 Clamp, const int32 Pose)
{
	if (!Clamps.IsValidIndex(Clamp) || !Clamps[Clamp])
	{
		return;
	}
	// 기둥에서 구멍 쪽(안쪽 대각선)이 맞물린 자세, 그 반대가 비켜 둔 자세. 들뜬 것은 끝이 들린다.
	const FVector2D Post = ClampPost[Clamp];
	const FVector2D Hole = ClampHole[Clamp];
	const FVector2D Dir = (Hole - Post).GetSafeNormal();
	float Angle = FMath::Atan2(Dir.Y, Dir.X);
	if (Pose == 0)
	{
		Angle += PI;
	}
	FQuat Q = FQuat(FVector::XAxisVector, Angle);
	if (Pose == 2)
	{
		Q = Q * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(24.0f));
	}
	Clamps[Clamp]->SetRelativeLocationAndRotation(FVector(-2.2f, Post.X, Post.Y), Q);
}

void AIGMissingFloorLeftoverDirector::RefreshAssembly()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	const int32 Night = GetNightIndex();
	const bool bLegacy = IsLegacyRun();
	const FIGLeftoverState* State = Narrative ? &Narrative->GetLeftover() : nullptr;
	const bool bTable = !bLegacy && Night >= 3 && State;
	const bool bHaveFrame = HasTaken(StorageFrame);
	const int32 Stage = State ? State->AssemblyStage : 0;
	const bool bTaken = HasTaken(Cover);
	const bool bPlaced[3] = {
		HasBeat(FName(TEXT("Leftover.Assembly.A"))), HasBeat(FName(TEXT("Leftover.Assembly.B"))), HasBeat(FName(TEXT("Leftover.Assembly.C")))};
	const FName PieceIds[3] = {PieceA, PieceB, PieceC};
	if (FrameRoot)
	{
		const bool bShowFrame = bTable && bHaveFrame && !bTaken;
		FrameRoot->SetVisibility(bShowFrame, true);
		FrameRoot->SetHiddenInGame(!bShowFrame, true);
		if (Stage >= 2 || (Stage >= 1 && HasBeat(FName(TEXT("Leftover.Assembly.Flipped")))))
		{
			// 뒤집어 앞면이 위다.
			FrameRoot->SetWorldLocationAndRotation(AssemblyCenter + FVector(0.0f, 0.0f, 1.4f),
				FrameLyingQuat() * FQuat(FVector::ZAxisVector, PI));
		}
		else if (FitFeedbackUntil <= 0.0)
		{
			FrameRoot->SetWorldLocationAndRotation(AssemblyCenter, FrameLyingQuat());
		}
	}
	for (int32 Piece = 0; Piece < 3; ++Piece)
	{
		UStaticMeshComponent* PieceMesh = PieceMeshes.IsValidIndex(Piece) ? PieceMeshes[Piece].Get() : nullptr;
		if (!PieceMesh)
		{
			continue;
		}
		const bool bHave = HasTaken(PieceIds[Piece]);
		// 집으려면 틀이 있어야 한다. 둘째 밤에 챙긴 조각이 마대를 열기 전부터 바닥에 보이면, 보이는데 안
		// 집히는 물건이 된다. 틀과 함께 꺼내 놓는다.
		const bool bShow = bTable && bHave && bHaveFrame && !bTaken;
		PieceMesh->SetVisibility(bShow, true);
		PieceMesh->SetHiddenInGame(!bShow, true);
		if (!bShow)
		{
			continue;
		}
		if (bPlaced[Piece] && FrameRoot)
		{
			if (PieceMesh->GetAttachParent() != FrameRoot)
			{
				PieceMesh->AttachToComponent(FrameRoot, FAttachmentTransformRules::KeepWorldTransform);
			}
			PieceMesh->SetRelativeTransform(FTransform::Identity);
		}
		else if (Piece == HeldPiece)
		{
			if (PieceMesh->GetAttachParent() != PropRoot)
			{
				PieceMesh->AttachToComponent(PropRoot, FAttachmentTransformRules::KeepWorldTransform);
			}
			if (FitFeedbackPiece != Piece)
			{
				PieceMesh->SetWorldTransform(PieceHoverTransform(Piece));
			}
		}
		else
		{
			if (PieceMesh->GetAttachParent() != PropRoot)
			{
				PieceMesh->AttachToComponent(PropRoot, FAttachmentTransformRules::KeepWorldTransform);
			}
			// 바닥에 누운 조각. 처음 놓인 자세(앞면이 위, 제각각 돌아간 채)다.
			const FQuat Lying = FrameLyingQuat() * CoverStateQuat(PieceRotation[Piece], bPieceFlipped[Piece]);
			const FVector Floor = PieceFloor[Piece] + Lying.RotateVector(-PieceCentroid[Piece]) + FVector(0.0f, 0.0f, 0.6f);
			PieceMesh->SetWorldTransform(FTransform(Lying, Floor));
		}
	}
	for (int32 Clamp = 0; Clamp < 4; ++Clamp)
	{
		SetClamp(Clamp, bPlaced[ClampPiece[Clamp]] ? 1 : 0);
	}
	if (FlapMeshes.Num() >= 2)
	{
		const bool bLifted = Stage >= 2 && !bTaken;
		for (UStaticMeshComponent* Flap : FlapMeshes)
		{
			if (Flap && MembraneLiftStart < 0.0)
			{
				Flap->SetRelativeRotation(bLifted ? FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-120.0f)) : FQuat::Identity);
			}
		}
	}
	const bool bAllPlaced = bPlaced[0] && bPlaced[1] && bPlaced[2];
	const bool bAtTable = bTable && bHaveFrame && !bTaken;
	for (int32 Piece = 0; Piece < 3; ++Piece)
	{
		SetTargetLive(FindTarget(FName(*FString::Printf(TEXT("Assembly.Pick%d"), Piece))),
			bAtTable && HasTaken(PieceIds[Piece]) && !bPlaced[Piece] && Piece != HeldPiece);
	}
	SetTargetLive(FindTarget(FName(TEXT("Assembly.Held"))), bAtTable && HeldPiece != INDEX_NONE && FitFeedbackPiece == INDEX_NONE);
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		SetTargetLive(FindTarget(FName(*FString::Printf(TEXT("Assembly.Slot%d"), Slot))),
			bAtTable && HeldPiece != INDEX_NONE && !bPlaced[Slot] && FitFeedbackPiece == INDEX_NONE);
	}
	const bool bFlipped = HasBeat(FName(TEXT("Leftover.Assembly.Flipped")));
	SetTargetLive(FindTarget(FName(TEXT("Assembly.Flip"))), bAtTable && bAllPlaced && !bFlipped);
	SetTargetLive(FindTarget(FName(TEXT("Assembly.Membrane"))), bAtTable && bAllPlaced && bFlipped && Stage < 2);
	SetTargetLive(FindTarget(FName(TEXT("Assembly.Take"))), bAtTable && Stage >= 2);
	// 5층 대 보기와 기대 둔 덮개.
	const bool bMatched = State && State->bSiteMatched;
	SetTargetLive(FindTarget(FName(TEXT("Annex.SiteMatch"))), !bLegacy && bTaken && !bMatched && IsInspectionOverlayOn());
	for (const TCHAR* Key : {TEXT("Annex.CoverLean"), TEXT("Annex.CoverLeanA"), TEXT("Annex.CoverLeanB"), TEXT("Annex.CoverLeanC")})
	{
		ShowProp(FName(Key), !bLegacy && bMatched);
	}
}

void AIGMissingFloorLeftoverDirector::HandleAssemblyTap(AIGLeftoverTarget* Target)
{
	if (!Target || Target->Key != FName(TEXT("Assembly.Held")) || HeldPiece == INDEX_NONE)
	{
		return;
	}
	// 짧게 누르면 90도 돌린다.
	HeldRotation = (HeldRotation + 1) & 3;
	PieceRotation[HeldPiece] = HeldRotation;
	PlaySound(UIGToneSequenceSoundWave::CreatePickupRustle(this), AssemblyHover, 0.3f, 1.2f);
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::HoldPiece(const int32 Piece)
{
	if (Piece < 0 || Piece > 2)
	{
		return;
	}
	if (HeldPiece != INDEX_NONE)
	{
		PieceRotation[HeldPiece] = HeldRotation;
		bPieceFlipped[HeldPiece] = bHeldFlipped;
	}
	HeldPiece = Piece;
	HeldRotation = PieceRotation[Piece];
	bHeldFlipped = bPieceFlipped[Piece];
	PlaySound(UIGToneSequenceSoundWave::CreatePickupRustle(this), AssemblyHover, 0.35f, 1.0f);
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::HandleAssemblyTarget(AIGLeftoverTarget* Target)
{
	if (!Target)
	{
		return;
	}
	const FName Key = Target->Key;
	const FString KeyString = Key.ToString();
	if (KeyString.StartsWith(TEXT("Assembly.Pick")))
	{
		HoldPiece(Target->Index);
		if (PlayBeat(FName(TEXT("Leftover.Assembly.FirstPick"))))
		{
			ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverFirstPickThought", "잘린 데가 거칠어."), 2.6f);
		}
		return;
	}
	if (Key == FName(TEXT("Assembly.Held")))
	{
		// 길게 누르면 뒤집는다(앞면 방수막 ↔ 뒷면 나사 구멍).
		bHeldFlipped = !bHeldFlipped;
		bPieceFlipped[HeldPiece] = bHeldFlipped;
		PlaySound(UIGToneSequenceSoundWave::CreatePickupRustle(this), AssemblyHover, 0.4f, 0.85f);
		RefreshAssembly();
		return;
	}
	if (KeyString.StartsWith(TEXT("Assembly.Slot")))
	{
		TryFit(Target->Index);
		return;
	}
	if (Key == FName(TEXT("Assembly.Flip")))
	{
		FinishAssemblyFlip();
		return;
	}
	if (Key == FName(TEXT("Assembly.Membrane")))
	{
		LiftMembrane();
		return;
	}
	if (Key == FName(TEXT("Assembly.Take")))
	{
		TakeAssembledCover();
		return;
	}
}

void AIGMissingFloorLeftoverDirector::TryFit(const int32 Slot)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || HeldPiece == INDEX_NONE || Slot < 0 || Slot > 2 || FitFeedbackPiece != INDEX_NONE)
	{
		return;
	}
	const int32 Piece = HeldPiece;
	// 크기가 안 맞으면 테두리에 들어가지도 않는다. A는 길쭉하고 B·C는 거의 정사각형이다.
	const bool bTall = (HeldRotation & 1) == 0;
	const bool bSizeFits = bTall && ((Slot == 0) == (Piece == 0));
	if (!bSizeFits)
	{
		PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, false), AssemblyCenter, 0.3f, 1.3f);
		ThinkIn(IGLeftoverDialogue::Fit, NSLOCTEXT("IGMissingFloor", "LeftoverFitNoRoom", "이 자리엔 안 들어가."), 2.2f);
		return;
	}
	const bool bCorrect = Piece == Slot && HeldRotation == 0 && !bHeldFlipped;
	UStaticMeshComponent* PieceMesh = PieceMeshes.IsValidIndex(Piece) ? PieceMeshes[Piece].Get() : nullptr;
	if (bCorrect)
	{
		SeatPiece(Piece);
		return;
	}
	// 크기는 맞아 칸에 들어갔는데 뒷면이 안 맞는다. 고정쇠가 구멍에 안 물리고 들뜬다.
	++WrongFits;
	FitFeedbackPiece = Piece;
	FitFeedbackUntil = GetWorld()->GetTimeSeconds() + 1.4;
	if (PieceMesh && FrameRoot)
	{
		const FQuat Base = FrameRoot->GetComponentQuat();
		const FQuat StateQ = CoverStateQuat(HeldRotation, bHeldFlipped);
		const FVector SlotCentroid = PieceCentroid[Slot];
		const FVector World = FrameRoot->GetComponentLocation()
			+ Base.RotateVector(SlotCentroid + StateQ.RotateVector(-PieceCentroid[Piece]))
			+ FVector(0.0f, 0.0f, 1.2f);
		PieceMesh->SetWorldTransform(FTransform(Base * StateQ, World));
	}
	for (int32 Clamp = 0; Clamp < 4; ++Clamp)
	{
		if (ClampPiece[Clamp] == Slot)
		{
			SetClamp(Clamp, 2);
		}
	}
	PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, false), AssemblyCenter + FVector(0.0f, 0.0f, 4.0f), 0.4f, 1.6f);
	Caption(NSLOCTEXT("IGMissingFloor", "LeftoverClampLiftCaption", "[고정쇠가 덜컥 들뜨는 소리]"), AssemblyCenter, 1.8f);
	// 어디가 어긋났는지 보이는 대로만 말한다. 틀은 뒷면이 위라 얼룩은 안 보인다. 막 쪽이 위면
	// 고정쇠가 막에서 미끄러지고, 자리가 틀리면 잘린 면이 바깥으로 나오고, 돌아가 있으면 구멍이
	// 어긋난다. 뒤집힘을 먼저 본다. 뒤집힌 B를 반 바퀴 돌려 C 자리에 대면 윤곽은 맞는데, 예전에는
	// 잘린 면 탓을 했다. 몇 번 틀렸다고 답을 대신 말하지 않는다(H로 물으면 단계별로 떠올린다).
	const FText Hint = bHeldFlipped
		? NSLOCTEXT("IGMissingFloor", "LeftoverFitFlipped", "고정쇠가 방수막 위에서 미끄러져.")
		: Piece != Slot
			? NSLOCTEXT("IGMissingFloor", "LeftoverFitWrongSlot", "잘린 면이 바깥으로 나와.")
			: NSLOCTEXT("IGMissingFloor", "LeftoverFitRotated", "자리는 맞는데 구멍이 어긋나.");
	ThinkIn(IGLeftoverDialogue::Fit, Hint, 3.0f);
	if (WrongFits >= 3)
	{
		if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
		{
			if (AIGHorrorHUD* Hud = Cast<AIGHorrorHUD>(Controller->GetHUD()))
			{
				Hud->OfferHintTip();
			}
		}
	}
	SetTargetLive(FindTarget(FName(TEXT("Assembly.Held"))), false);
	GetWorldTimerManager().SetTimer(FitFeedbackTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		FitFeedbackPiece = INDEX_NONE;
		FitFeedbackUntil = 0.0;
		RefreshAssembly();
	}), 1.4f, false);
}

void AIGMissingFloorLeftoverDirector::SeatPiece(const int32 Piece)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative)
	{
		return;
	}
	const TCHAR* Beats[3] = {TEXT("Leftover.Assembly.A"), TEXT("Leftover.Assembly.B"), TEXT("Leftover.Assembly.C")};
	Narrative->MarkBeatPlayed(FName(Beats[Piece]));
	HeldPiece = INDEX_NONE;
	PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, false), AssemblyCenter + FVector(0.0f, 0.0f, 4.0f), 0.45f, 1.9f);
	Hush(IGLeftoverDialogue::Fit);
	Caption(NSLOCTEXT("IGMissingFloor", "LeftoverClampSeatCaption", "[고정쇠가 딸깍 물리는 소리]"), AssemblyCenter, 1.6f);
	const bool bAll = Narrative->HasBeatPlayed(FName(Beats[0])) && Narrative->HasBeatPlayed(FName(Beats[1]))
		&& Narrative->HasBeatPlayed(FName(Beats[2]));
	if (bAll)
	{
		Narrative->MutableLeftover().AssemblyStage = FMath::Max(Narrative->GetLeftover().AssemblyStage, 1);
		ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverAssembledThought", "다 맞았어. 한 장짜리 덮개였네."), 3.0f);
	}
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::FinishAssemblyFlip()
{
	if (!PlayBeat(FName(TEXT("Leftover.Assembly.Flipped"))))
	{
		return;
	}
	PlaySound(UIGToneSequenceSoundWave::CreatePickupRustle(this), AssemblyCenter, 0.45f, 0.8f);
	ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverFlipThought", "얼룩이 한 줄로 이어져. 위에서 물이 샜나?"), 3.6f);
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::LiftMembrane()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || Narrative->GetLeftover().AssemblyStage >= 2)
	{
		return;
	}
	Narrative->MutableLeftover().AssemblyStage = 2;
	MembraneLiftStart = GetWorld()->GetTimeSeconds();
	PlaySound(UIGToneSequenceSoundWave::CreatePackingTapeRip(this), AssemblyCenter + FVector(30.0f, 0.0f, 4.0f), 0.45f, 0.8f);
	GetWorldTimerManager().SetTimer(MembraneTimer, this, &AIGMissingFloorLeftoverDirector::TickMembraneLift, 1.0f / 60.0f, true);
	GetWorldTimerManager().SetTimer(SceneTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverVentThought", "통풍구에 방음재를 쑤셔 넣었네. 왜 막아 놨지?"), 4.0f);
	}), 1.2f, false);
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::TickMembraneLift()
{
	// TickWardrobeMove와 같은 이유로 멤버 함수 타이머다.
	const float Alpha = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds() - MembraneLiftStart) / 0.9), 0.0f, 1.0f);
	for (UStaticMeshComponent* Flap : FlapMeshes)
	{
		if (Flap)
		{
			Flap->SetRelativeRotation(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-120.0f * Alpha)));
		}
	}
	if (Alpha >= 1.0f)
	{
		GetWorldTimerManager().ClearTimer(MembraneTimer);
		MembraneLiftStart = -1.0;
		RefreshAssembly();
	}
}

void AIGMissingFloorLeftoverDirector::PollSightings()
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !Player || IsLegacyRun())
	{
		return;
	}
	const FIGLeftoverState& State = Narrative->GetLeftover();
	// 그 자리를 이미 다룬 저장이면 본 것이다(이전 판 저장 포함).
	if (State.bSiteMatched || State.WallStage >= 2)
	{
		Narrative->MarkBeatPlayed(SeenAnnexInspectionBeat);
	}
	if (State.bFramePlaced)
	{
		Narrative->MarkBeatPlayed(SeenBraceFrameBeat);
	}
	const bool bInspectionSeen = Narrative->HasBeatPlayed(SeenAnnexInspectionBeat);
	const bool bFrameSeen = Narrative->HasBeatPlayed(SeenBraceFrameBeat);
	if (bInspectionSeen && bFrameSeen)
	{
		return;
	}
	const APlayerController* Controller = Cast<APlayerController>(Player->GetController());
	if (!Controller || !Controller->PlayerCameraManager || !GetWorld())
	{
		return;
	}
	// 5층은 손전등이 비춰야 보인다.
	const UIGFlashlightComponent* Torch = Player->GetFlashlight();
	if (!Torch || !Torch->IsOn())
	{
		return;
	}
	const FVector Eye = Controller->PlayerCameraManager->GetCameraLocation();
	const FVector Look = Controller->PlayerCameraManager->GetCameraRotation().Vector();
	auto Sees = [this, &Eye, &Look](const FVector& Spot)
	{
		const FVector To = Spot - Eye;
		const float Distance = To.Size();
		if (Distance < 1.0f || Distance > 450.0f || FVector::DotProduct(To / Distance, Look) < 0.86f)
		{
			return false;
		}
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(LeftoverSighting), false, Player);
		return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Spot, ECC_Visibility, Params)
			|| Hit.Distance > Distance - 40.0f;
	};
	if (!bInspectionSeen && Sees(SiteMatchSpot))
	{
		Narrative->MarkBeatPlayed(SeenAnnexInspectionBeat);
	}
	if (!bFrameSeen && Sees(BraceLeanCenter))
	{
		Narrative->MarkBeatPlayed(SeenBraceFrameBeat);
	}
}

void AIGMissingFloorLeftoverDirector::TakeAssembledCover()
{
	Take(Cover);
	PlaySound(UIGToneSequenceSoundWave::CreatePickupRustle(this), AssemblyCenter, 0.5f, 0.9f);
	// 5층 구석을 본 적이 있을 때만 그 자리를 떠올린다. 못 봤으면 손에 든 것만 말한다.
	ThinkAboutItem(HasBeat(SeenAnnexInspectionBeat)
		? NSLOCTEXT("IGMissingFloor", "LeftoverCoverTakeThought", "이만한 덧판을 어디서 봤는데.")
		: NSLOCTEXT("IGMissingFloor", "LeftoverCoverTakeUnseen", "틀 날개에 나사 구멍이 네 개 있네. 어디서 떼어 온 거지?"), 3.6f);
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::HandleSiteMatch(AIGLeftoverTarget* Target)
{
	UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || !HasTaken(Cover) || Narrative->GetLeftover().bSiteMatched)
	{
		return;
	}
	Narrative->MutableLeftover().bSiteMatched = true;
	AIGNightThreatDirector::HoldQuietAfterDiscovery(this, 60.0f);
	Narrative->RecordWitness(EIGMissingFloorWitness::InspectionCoverMatched);
	MarkExamined(FName(TEXT("Annex.SiteMatch")));
	// 덮개를 덧판에 대 본다. 틀 날개 구멍 넷 뒤로 덧판 나사 넷이 보이고, 덧판 양쪽 끝 나사 둘은 덮개 밖에
	// 남는다. 유담은 보이는 것만 말한다. 덮개를 떼어 간 뒤 그 구멍에 덧판을 박았다는 것은 보는 사람이
	// 잇고, 넷째 밤 관리인 앞에서 유담이 처음 입 밖에 낸다.
	PlaySound(UIGToneSequenceSoundWave::CreateKickedPropKnock(this, true), SiteMatchSpot, 0.4f, 0.9f);
	SiteHoldStart = GetWorld()->GetTimeSeconds();
	SiteSetDownStart = -1.0;
	bSiteLinePending = true;
	GetWorldTimerManager().SetTimer(SiteHoldTimer, this, &AIGMissingFloorLeftoverDirector::TickSiteHold, 1.0f / 60.0f, true);
	// 대는 순간부터 덧판 앞에 있다(첫 타이머를 기다리면 한 프레임 벽 밑에 기댄 채 보인다).
	TickSiteHold();
	RefreshAssembly();
}

void AIGMissingFloorLeftoverDirector::TickSiteHold()
{
	// 멤버 함수로 건 타이머다(끝에 자기 타이머를 지우고 멤버를 계속 쓴다).
	const double Now = GetWorld()->GetTimeSeconds();
	const float Seconds = static_cast<float>(Now - SiteHoldStart);
	if (bSiteLinePending && Seconds >= 1.8f)
	{
		bSiteLinePending = false;
		ThinkIn(IGLeftoverDialogue::SiteMatch,
			NSLOCTEXT("IGMissingFloor", "LeftoverSiteMatch1", "덧판 나사가 틀 구멍에 딱 맞네."), 3.6f, true);
	}
	// 그 말이 다른 말 뒤에 밀리면 덮개를 내려놓은 뒤에야 「딱 맞네」가 떴다. 말이 떠 있거나 기다리는 동안은
	// 덧판 앞에 든 채로 둔다.
	if (SiteSetDownStart < 0.0 && Seconds >= SiteHoldSeconds
		&& (Seconds >= SiteHoldMaxSeconds || !AIGHorrorHUD::HasDialogueInContext(this, IGLeftoverDialogue::SiteMatch)))
	{
		SiteSetDownStart = Now;
	}
	FTransform Where = SiteHold;
	if (SiteSetDownStart >= 0.0)
	{
		const float Alpha = FMath::Clamp(static_cast<float>(Now - SiteSetDownStart) / SiteSetDownSeconds, 0.0f, 1.0f);
		Where.Blend(SiteHold, SiteLean, Alpha * Alpha * (3.0f - 2.0f * Alpha));
		if (Alpha >= 1.0f)
		{
			GetWorldTimerManager().ClearTimer(SiteHoldTimer);
			SiteHoldStart = -1.0;
			SiteSetDownStart = -1.0;
		}
	}
	for (const TCHAR* Key : {TEXT("Annex.CoverLean"), TEXT("Annex.CoverLeanA"), TEXT("Annex.CoverLeanB"), TEXT("Annex.CoverLeanC")})
	{
		if (UStaticMeshComponent* Part = Props.FindRef(FName(Key)))
		{
			Part->SetWorldTransform(Where);
		}
	}
}

void AIGMissingFloorLeftoverDirector::StartDayOneBoxesForTesting()
{
	BeginDayOneBoxes();
}

// -- 힌트와 새벽이 쓰는 자리 판정 -------------------------------------------------

bool AIGMissingFloorLeftoverDirector::IsPlayerAtAssemblyTable() const
{
	return IsPlayerNear(AssemblyCenter, 260.0f, 160.0f);
}

bool AIGMissingFloorLeftoverDirector::IsPlayerAtInspectionSite() const
{
	return IsPlayerNear(SiteMatchSpot, 220.0f, 160.0f);
}

bool AIGMissingFloorLeftoverDirector::IsPlayerNearStorage() const
{
	// 302호 안이거나 문 앞 복도(문 길 X -30, 문 Y -230 둘레).
	return StorageRoomBoxContainsPlayer() || IsPlayerNear(FVector(-30.0f, -300.0f, StorageZ), 450.0f, 160.0f);
}

int32 AIGMissingFloorLeftoverDirector::GetAssemblyHintStage() const
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || IsLegacyRun() || GetNightIndex() < 3 || !HasTaken(StorageFrame))
	{
		return -1;
	}
	if (HasTaken(Cover))
	{
		// 챙긴 뒤에도 덧판에 대 보는 일이 남는다. 예전에는 여기서 힌트가 끊겼다.
		return !Narrative->GetLeftover().bSiteMatched && IsInspectionOverlayOn() ? 4 : -1;
	}
	const bool bAll = HasBeat(FName(TEXT("Leftover.Assembly.A"))) && HasBeat(FName(TEXT("Leftover.Assembly.B")))
		&& HasBeat(FName(TEXT("Leftover.Assembly.C")));
	if (!bAll)
	{
		return 0;
	}
	if (!HasBeat(FName(TEXT("Leftover.Assembly.Flipped"))))
	{
		return 1;
	}
	return Narrative->GetLeftover().AssemblyStage >= 2 ? 3 : 2;
}

void AIGMissingFloorLeftoverDirector::PutDownHeldPiece()
{
	if (HeldPiece == INDEX_NONE)
	{
		return;
	}
	// 든 자세 그대로 바닥 자리에 둔다. 다시 집으면 그 자세다.
	PieceRotation[HeldPiece] = HeldRotation;
	bPieceFlipped[HeldPiece] = bHeldFlipped;
	HeldPiece = INDEX_NONE;
	GetWorldTimerManager().ClearTimer(FitFeedbackTimer);
	FitFeedbackPiece = INDEX_NONE;
	FitFeedbackUntil = 0.0;
	RefreshAssembly();
}

// -- 정우가 문 앞에 둔 오빠 상자 ---------------------------------------------------

void AIGMissingFloorLeftoverDirector::RefreshDeliveredBox()
{
	const UIGMissingFloorNarrativeSubsystem* Narrative = GetNarrative();
	if (!Narrative || IsLegacyRun())
	{
		return;
	}
	// 셋째 밤에 정우를 꺼냈는데 상자는 같이 못 뺐다. 정우가 아침에 302호 짐을 빼며 표시해 둔 그 상자를
	// 403호 문 앞에 두었다(낮3 문자). 판 뒤에 혼자 남았던 회차는 상자도 수거차와 같이 갔다.
	const int32 Night = GetNightIndex();
	const bool bAfterNightThree = Night > 3 || (Night == 3 && !bHourActive);
	const bool bShow = bAfterNightThree && Narrative->GetLeftover().JeongwooState == LeftTogether && !HasTaken(DohaBox);
	const FName BoxKey(TEXT("Home.DeliveredBox"));
	const FName TargetKey(TEXT("Home.DeliveredBoxTake"));
	if (bShow && !Props.Contains(BoxKey))
	{
		SpawnProp(BoxKey, Mesh(TEXT("SM_StorageBox")), DeliveredBoxSpot, false);
		SpawnProp(FName(TEXT("Home.DeliveredBoxLabel")), Mesh(TEXT("SM_LeftoverLabelDoha")), DeliveredBoxSpot, false);
		SpawnProp(FName(TEXT("Home.DeliveredBoxMark")), Mesh(TEXT("SM_LeftoverLabelMarked")), DeliveredBoxSpot, false);
		if (AIGLeftoverTarget* Take = SpawnTarget(TargetKey, DeliveredBoxSpot.GetLocation() + FVector(0.0f, 0.0f, 22.0f),
				DeliveredBoxSpot.Rotator(), FVector(26.0f, 22.0f, 20.0f),
				NSLOCTEXT("IGMissingFloor", "LeftoverDeliveredBoxPrompt", "들여놓기"), 0.6f, 0.04f))
		{
			Take->OnCompleted.AddUObject(this, &AIGMissingFloorLeftoverDirector::HandleDeliveredBox);
		}
	}
	ShowProp(FName(TEXT("Home.DeliveredBox")), bShow);
	ShowProp(FName(TEXT("Home.DeliveredBoxLabel")), bShow);
	// 「버리지 마세요」 딱지는 낮1에 정우가 표시해 둔 회차에만 붙어 있다.
	ShowProp(FName(TEXT("Home.DeliveredBoxMark")), bShow && HasBeat(BeatDayOneMarked));
	SetTargetLive(FindTarget(TargetKey), bShow);
}

void AIGMissingFloorLeftoverDirector::HandleDeliveredBox(AIGLeftoverTarget* Target)
{
	if (HasTaken(DohaBox))
	{
		return;
	}
	Take(DohaBox);
	Take(ToolPouch);
	AIGNightThreatDirector::HoldQuietAfterDiscovery(this, 60.0f);
	PlaySound(UIGToneSequenceSoundWave::CreateToolRollClink(this), DeliveredBoxSpot.GetLocation() + FVector(0.0f, 0.0f, 20.0f), 0.5f);
	ThinkAboutItem(NSLOCTEXT("IGMissingFloor", "LeftoverDeliveredBoxThought", "오빠 상자야. 안에 공구 주머니가 들어 있어."), 3.8f);
	RefreshDeliveredBox();
}
