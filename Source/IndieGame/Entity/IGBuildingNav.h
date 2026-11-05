#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

/** 건물 안을 기어 다니는 길의 한 점. 발이 닿는 높이에 있다. */
struct INDIEGAME_API FIGBuildingNavNode
{
	FVector Feet = FVector::ZeroVector;
	/** 0이 1층, 3이 4층. 반 층 참은 아래층으로 친다. */
	int32 Floor = 0;
	/** 계단이나 반 층 참 위. 여기서는 바닥을 쓸며 기지 않고 디딤판을 따라 오르내린다. */
	bool bOnStair = false;
	/** 문 앞과 방 안, 복도 끝. 놓친 소리를 찾을 때 들러서 귀를 대 볼 만한 자리다. */
	bool bLookout = false;
	/**
	 * 계단참에서 도는 자세. 몸 가운데가 Feet에 와서 Yaw를 본다. 내려갈 때와 올라갈 때 도는 길이 달라서 이런 점은
	 * 앞 점에서 뒤 점으로 한쪽으로만 이어지고, 가까운 점을 찾을 때(FindNearest)는 빠진다.
	 */
	bool bPose = false;
	float Yaw = 0.0f;
	/**
	 * 잡은 뒤 물러나 있어도 되는 복도 한가운데. 2 m 몸을 옆으로 눕혀도 벽과 문에 닿지 않는 자리만 표시한다.
	 * 엘리베이터 앞이나 계단 출입구, 방 안은 빠진다. 몸이 문짝을 지나거나 닫힌 문 안에 갇힌다.
	 */
	bool bRetreatSpot = false;
	TArray<int32> Links;
};

/**
 * 위층 사람이 층을 오가는 길. 1~4층 복도의 점과 문 앞, 1층 연결통로와 관리실,
 * 그리고 서쪽 계단탑의 디딤판 위 점을 잇는다. 계단 치수는 씬이 한 곳에서 들고
 * (GetStairClimbFeet), 여기서는 그 점을 받아 잇기만 한다. 계단참에서 도는 길은
 * 자리와 방향을 같이 정한 자세 점으로 잇는다.
 *
 * 옥상과 5층은 없다. 위층 사람은 자기가 갇혔던 층에는 올라가지 않는다(설정집 §8 3-3).
 */
class INDIEGAME_API FIGBuildingNav
{
public:
	void Build();
	bool IsBuilt() const { return Nodes.Num() > 0; }
	const TArray<FIGBuildingNavNode>& GetNodes() const { return Nodes; }

	/** 발 높이로 층을 정한다. 0~3은 1~4층이고, 옥상·5층은 4다. */
	static int32 FloorOfFeet(float FeetZ);
	/** 계단탑 안(층 참, 반 층 참, 계단)인가. */
	static bool IsInStairCore(const FVector& Feet);
	/** 1층 관리실 안이나 그 문간인가. 안팎을 오가는 걸음은 자세 길로 드나든다. */
	static bool IsInBooth(const FVector& Feet);

	/** 2·3·4층 층 참에서 되돌아서는 길. 어디서 어느 쪽을 보던 몸이 어디로 가는가. */
	enum class ELandingUTurn : uint8
	{
		/** 출입구에서 동쪽(복도)을 보던 몸이 갈림 자리로 가서 서쪽을 본다. 서쪽 계단으로 오른다. */
		DoorToJunction,
		/** 출입구에서 동쪽을 보던 몸이 동쪽 계단 머리로 가서 북쪽을 본다. 동쪽 계단으로 내려간다. */
		DoorToEastFlight,
		/** 갈림 자리에서 서쪽을 보던 몸이 출입구로 가서 동쪽을 본다. 복도로 나간다. */
		JunctionToDoor,
		/** 갈림 자리에서 서쪽을 보던 몸이 동쪽 계단 머리로 가서 북쪽을 본다. */
		JunctionToEastFlight,
	};
	/** 되돌아서는 자세(X, Y, Yaw). 층 참 바닥 높이에 둔다. 첫 자세와 끝 자세가 출입구·갈림 자리·계단 머리다. */
	static TConstArrayView<FVector> GetLandingUTurn(ELandingUTurn Turn);

	/**
	 * Feet과 같은 층에서 벽에 막히지 않고 닿는 가장 가까운 점. 계단탑 안이면 계단
	 * 점도 후보다. 찾지 못하면 INDEX_NONE.
	 */
	int32 FindNearest(const UWorld* World, const FVector& Feet, const AActor* Ignore) const;
	/** 가장 짧은 길. From과 To가 같으면 그 점 하나다. */
	bool FindPath(int32 From, int32 To, TArray<int32>& OutPath) const;
	/** From에서 길을 따라 MaxDistance 안에 드는 점과 그 거리. */
	void GatherWithin(int32 From, float MaxDistance, TArray<TPair<int32, float>>& OutNodes) const;

private:
	int32 Add(const FVector& Feet, bool bOnStair, bool bLookout = false);
	void Link(int32 A, int32 B);
	/**
	 * From에서 자세 점들을 차례로 지나 To로 가는 한쪽 길. Poses는 (X, Y, Yaw)이고 높이는 Z다. bHalfTurn이면 계단탑
	 * 가운데를 축으로 반 바퀴 돌려 놓는다(반 층 참 길을 층 참에 쓴다).
	 */
	void AddTurn(int32 From, int32 To, TConstArrayView<FVector> Poses, float Z, bool bHalfTurn);
	/** 한 층의 복도 점을 서쪽에서 동쪽으로 잇는다. 문 앞 점은 복도 줄에 끼워 넣는다. */
	void LinkChain(const TArray<int32>& Chain);
	void MarkRetreatSpots(std::initializer_list<int32> Spots);

	TArray<FIGBuildingNavNode> Nodes;
};
