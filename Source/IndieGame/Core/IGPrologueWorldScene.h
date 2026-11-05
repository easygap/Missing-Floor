#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "IGPrologueWorldScene.generated.h"

class AIGCheckoutCounter;
class APawn;
class AIGElevator;
class AIGFridge;
class AIGHidingSpot;
class AIGInspectable;
class AIGNeighborhoodLifeDirector;
class AIGPickupItem;
class AIGFlashlightPickup;
class AIGSlidingDoor;
class AIGStairSensorLights;
class AIGSwingDoor;
class AIGZoneTrigger;
class UAudioComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UPostProcessComponent;
class UPrimitiveComponent;
class USceneComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UIGSettledDustComponent;
class UInstancedStaticMeshComponent;
enum class EIGPurchaseProfile : uint8;

/**
 * 광원이 속한 공간. 보이지 않는 공간의 광원은 켜 두지 않는다.
 * 층을 가로지르면 바닥에 가려도 거리 컷(16 m) 안이라 계산됐다.
 */
enum class EIGLightZone : uint8
{
	Always,
	FourthFloor,
	UpperStair,
	Annex,
	Lobby,
	Alley,
	Store,
	// 4층 승강기 칸. 계단이나 옥상, 닫힌 403호 안에서는 보이지 않는다.
	FourthFloorRooms,
	// 403호 안. 문이 닫혀 있으면 복도에서 보이지 않는다.
	HomeInterior,
	// 2층과 3층의 복도와 집. 그 층에 있을 때만 켠다.
	SecondFloor,
	ThirdFloor,
	// 서쪽 계단탑. 층을 가리지 않고 건물 안이면 켠다 — 계단을 오르내리는 동안
	// 위아래 참이 보이기 때문이다. 옥상에서는 끈다.
	StairCore,
	Count
};

/**
 * 빌라(403호·복도·로비·5층·옥상)와 골목, 편의점을 BeginPlay에 기본 도형과
 * 저작 메시로 세우는 월드. 다 세운 뒤에는 Tick하지 않는다. 밤마다 무엇이
 * 일어나는지는 없는 층 디렉터들이 정하고, 이 씬은 아래 동사로만 건물을 바꾼다.
 */
UCLASS(NotBlueprintable, Transient)
class INDIEGAME_API AIGPrologueWorldScene : public AActor
{
	GENERATED_BODY()

public:
	/**
	 * 403호가 앉은 4층 슬래브의 월드 Z. 도로에서 세 층 위다.
	 *
	 * 밤 디렉터들이 이 숫자를 각자 다시 적고 있었다. 씬의 좌표 이름공간이
	 * .cpp 안에 있어 밖에서 볼 수 없었기 때문인데, 그 상태로 슬래브를 옮기면
	 * 문·노크·순찰 높이가 옛 층에 남는다. 건물의 사실은 건물이 하나만 든다.
	 */
	static constexpr float FourthFloorZ = 900.0f;
	/** 옥상 슬래브 윗면이자 5층 부속동 바닥(cm). */
	static constexpr float RoofZ = 1200.0f;

	/**
	 * 403호 현관문이 선 자리(cm). 남쪽 벽이 Y=-225라 집 안은 Y가
	 * 0에 가까운 쪽, 복도는 그 반대쪽이다.
	 *
	 * 성분으로 내는 것은 FVector의 세 인자 생성자가 constexpr이
	 * 아니어서다. 밤 2가 이 문에서 노크·문구멍·인물 자리를 재므로
	 * 정적 초기화 순서에 걸리지 않는 값이어야 한다.
	 */
	static constexpr float HomeDoorX = 78.0f;
	static constexpr float HomeDoorY = -225.0f;
	static constexpr float WideDoorLeafWidth = 106.0f;
	static constexpr float WideDoorClearWidth = 108.0f;

	/** 실제 배치된 벽과 문에 플레이어 캡슐을 통과시킨다. 시작 구간 검사에서 사용한다. */
	bool AuditPlayerClearance(APawn* Pawn, AIGSwingDoor* BoothDoor);

	/** 검수 실행에서만 호출한다. 403호 가구와 소품의 접점을 실제 지지 메시 면에 대조한다. */
	bool AuditApartmentPlacement();

	/** 403호 현관문. 위층 사람이 문 앞에서 두드리려면 문이 닫혀 있는지 알아야 한다. */
	AIGSwingDoor* GetHomeDoor() const { return HomeDoor; }
	AIGNeighborhoodLifeDirector* GetNeighborhoodLifeDirector() const { return NeighborhoodLifeDirector; }

	/** 1층 공동현관. 그 시간에 밀어 본 것을 밖에서 이어 받는다(폰 신호). */
	AIGSwingDoor* GetBuildingDoor() const { return BuildingDoor; }

	/** 종이는 책상 메시의 실제 상판 높이에 놓는다. */
	float GetDeskSurfaceWorldZ() const { return DeskSurfaceWorldZ; }

	/**
	 * 복도 동쪽 끝 설비 벽장. §5.1의 세 번째 험 존이 여기 붙는다.
	 *
	 * 보일러실이라는 방은 이 게임에 없다 — §6의 공간 표에 행이 없고 배관
	 * 샤프트 설명에 한 번 나올 뿐이다. 배전반과 같은 방식으로 벽에 붙인
	 * 벽장이며, 문도 창도 없는 X 475~690 구간에 선다.
	 */
	static FVector GetBoilerCupboardLocation();

	/**
	 * 5층 베이 위를 지나는 공용 라이저.
	 *
	 * 밤 4의 망치가 「움직이는 라이저가 먼저 자기를 부른다」고
	 * 소리를 내는 자리이자, §32 자비 디렉터의 배관 울음이 나는
	 * 자리다. 둘이 같은 배관이어야 그 울음이 「이 건물에 물이 있고
	 * 움직인다」는 같은 말을 한다.
	 */
	static constexpr float SharedRiserX = 310.0f;
	static constexpr float SharedRiserY = 700.0f;
	static constexpr float SharedRiserZ = 1300.0f;
	static FVector GetSharedRiserLocation()
	{
		return FVector(SharedRiserX, SharedRiserY, SharedRiserZ);
	}

	/**
	 * 플레이어가 처음 눈뜨는 자리. 캡처 투어가 여기로 보내는데, 좌표를
	 * 투어 쪽에 적어 두면 침대를 옮겼을 때 투어만 옛 방을 찍는다.
	 */
	static FVector GetPlayerStartLocation();

	/**
	 * 서쪽 계단탑을 걷는 발자리(cm). 층 번호는 1층이 0이다. 순찰하는 관리인과
	 * 밤 연출이 같은 계단을 쓴다. 계단 치수는 씬이 한 곳에서 든다.
	 */
	static float GetStoreyFloorZ(int32 FloorIndex);
	/** 층 FloorIndex의 계단탑 출입구 바로 밖, 발 높이. 1층은 주차장 쪽이다. */
	static FVector GetStairDoorwayFeet(int32 FloorIndex);
	/**
	 * FromFloor 출입구에서 한 층 위 출입구까지 걷는 점들. 계단 위 두 점 사이는
	 * 디딤판 윗면 가운데를 잇는 경사라 곧게 걸으면 단을 탄다. 내려갈 때는
	 * 거꾸로 걷는다.
	 */
	static void GetStairClimbFeet(int32 FromFloor, TArray<FVector>& OutFeet);
	/** 계단탑 안쪽(벽 안)인가. 높이는 보지 않는다. */
	static bool IsInsideStairCore(const FVector& Location);
	/** 계단 위인가(층 참과 반 층 참은 아니다). 높이는 보지 않는다. */
	static bool IsOnStairFlight(const FVector& Location);

	/**
	 * 로비 CCTV 모니터 화면의 실치수(cm).
	 *
	 * 케이스와 4분할 발광면은 씬이 세우고, 채널 5의 렌더 면은
	 * AIGCctvChannelFive가 세운다. 같은 화면이다. 치수를 각자 적어
	 * 두면 모니터를 키웠을 때 채널 5만 옛 크기로 남아, 화면 안에
	 * 화면이 뜬다.
	 */
	static constexpr float CctvScreenWidth = 34.0f;
	static constexpr float CctvScreenHeight = 25.5f;
	static constexpr float CctvScreenCenterZ = 105.5f;

	AIGPrologueWorldScene();

protected:
	virtual void BeginPlay() override;

public:
	// --- 챕터 제어용 공개 함수 ---------------------------------------------
	// 프롤로그의 지오메트리와 조명은 전부 이 씬이 갖고 있고, 바깥에서 직접 건드리지 않는다.
	// 챕터 디렉터는 아래의 작은 함수 묶음으로만 월드를 움직인다.

	/**
	 * 서쪽 복도 조명을 챕터 디렉터에게 넘긴다.
	 *
	 * 프롤로그는 세션 내내 이 조명에 10 Hz 깜빡임 타이머를 돌린다.
	 * 넘겨받은 동안에는 타이머가 조명을 건드리지 않는다.
	 */
	void SuspendCorridorFlicker(bool bSuspend);

	/**
	 * 천장 조명 하나를 켜거나 끈다. 점광원과 발광 원판을 같이 다룬다.
	 *
	 * 복도 조명은 서쪽에서 동쪽 순서로 4개, 로비 조명은 우편함 쪽에서 엘리베이터 쪽 순서로 2개다.
	 * 범위를 벗어난 인덱스는 오류로 치지 않고 무시한다. 호출하는 쪽이 챕터 스크립트라
	 * 복도에 등이 몇 개인지까지 알 필요가 없게 하려는 것이다.
	 */
	void SetFixtureLive(int32 Index, bool bLive, bool bCorridor);
	FVector GetCorridorFixtureLocation(int32 Index) const;

	int32 GetCorridorFixtureCount() const { return CorridorLights.Num(); }
	int32 GetLobbyFixtureCount() const { return LobbyLights.Num(); }

	/**
	 * 없는 층 '그 시간' (§1): 건물 외피를 막거나 푼다.
	 *
	 * 막아야 하는 곳은 둘이다. 공동현관이 눈에 띄는 문이지만, 1층 계단 입구는 열린 필로티
	 * 주차장으로 이어져서 계단으로 내려가면 현관을 건드리지 않고 골목으로 나갈 수 있다.
	 * 연결 게이트가 이 구멍을 막는다.
	 *
	 * 봉쇄는 HUD 안내가 아니라 물리적으로 보여 준다. 닫힌 문짝, 꺼진 엘리베이터 버튼,
	 * 통로를 가로지른 셔터다.
	 */
	void SetTheHourSealed(bool bSealed);

	/**
	 * §11 V2 403호 3단계 노화. 0단계는 프롤로그라 그냥 평범한 집이다. 2단계는 밤4로,
	 * 천장 모서리가 갈라지고 동쪽 벽을 따라 습기가 번져 있다.
	 * 상호작용도 스토리 조건도 없다. 유담이 사는 동안 건물이 낡아 갈 뿐이고,
	 * 천장을 두 번 올려다보는 플레이어만 알아챈다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Missing Floor")
	void SetUnit403AgeStage(int32 Stage);

	UFUNCTION(BlueprintPure, Category = "Missing Floor")
	int32 GetUnit403AgeStage() const { return Unit403AgeStage; }

	/** 현재 단계에서 실제로 드러난 평면 수. 계약 검사와 진단용. */
	int32 GetUnit403AgingPlaneCount() const;

	UFUNCTION(BlueprintPure, Category = "Story|Night")
	bool IsTheHourSealed() const { return bTheHourSealed; }

	/** BuildAlley가 봉쇄에 필요한 필로티 셔터를 만들었을 때만 true. */
	bool HasNightSealGeometry() const { return StairCoreNightGate != nullptr; }

	/** P1 조명. 퍼즐 디렉터가 씬을 다시 짓지 않고도 연출을 입힐 수 있게 내준다. */
	UStaticMeshComponent* GetFifthMeterDisc() const { return FifthMeterDisc; }
	void AdvanceUtilityMeters(float Degrees, bool bUnnamedPowered, bool bCommonPowered);
	float GetUtilityMeterUpdateInterval() const;
	UStaticMeshComponent* GetUnnamedBreakerToggle() const { return UnnamedBreakerToggle; }
	UStaticMeshComponent* GetCommonBreakerToggle() const { return CommonBreakerToggle; }
	void SetCommonInspectionLightsEnabled(bool bEnabled);
	bool AreCommonInspectionLightsOff() const;
	bool AreCommonInspectionLightsEnabled() const { return bCommonInspectionLightsEnabled; }
	/**
	 * 넷째 밤 관리인의 차단기. 내려가면 건물 안 등이 다 죽는다. 별관과 윗계단 등, 계단
	 * 센서등, 복도와 로비, 2·3층, 403호의 전등까지다. 비상구 유도등은 축전지라 남고, 달빛과
	 * 창에 비친 빛도 남는다.
	 */
	bool IsMissingFloorAnnexPowered() const { return bMissingFloorAnnexPowered; }
	/** 검사용. 403호 전등 가운데 지금 그려지는 것이 있는가. */
	bool IsAnyUnitLightVisibleForTesting() const;
	/** 계단탑 층 참의 센서등. 어둑시니와 첫째 밤 연출이 켜지고 꺼지는 것을 듣는다. */
	AIGStairSensorLights* GetStairSensorLights() const { return StairSensorLights; }

	/**
	 * 없는 층 밤3의 해방 경로 구조 검증. 경로는 실제 콜리전 면으로 만든다.
	 * 위층 계단 14단, 옥상 문턱, ㄴ자로 꺾이는 6.4 m 정비 통로다.
	 * 문 뒤에 숨겨 둔 텔레포트 트리거가 아니라 구조 자체를 검증한다.
	 */
	bool ValidateMissingFloorRooftopRoute(
		float& OutCenterlineLengthCentimeters,
		int32& OutUpperStepCount) const;

	/** 밤4 차단기 차단. 지오메트리와 손전등은 영향받지 않게 따로 둔다. */
	void SetMissingFloorAnnexPower(bool bPowered);
	/**
	 * 관리실 CCTV 5번처럼 다른 층을 따로 렌더하는 화면이 살아 있는 동안 층별 조명
	 * 구역을 풀어 모든 층의 등을 켜 둔다. 켤 때와 끌 때 짝을 맞춰 부른다.
	 */
	void SetRemoteViewActive(bool bActive);

	/**
	 * §14 CCTV 채널 5의 촬영 위치. 비트가 아니라 월드가 갖고 있다.
	 *
	 * 카메라 하우징은 별관에 늘 있는 소품이다. §17에서 플레이어가 밤3에 이 자리에 서서
	 * 밤2에 본 화면과 같은 구도를 알아봐야 하기 때문이다. 씬 캡처가 이 세 값을 빌려 쓰므로
	 * 라이브 채널과 소품이 촬영 위치를 두고 어긋날 일이 없다.
	 */
	UStaticMeshComponent* GetMissingFloorCctvCamera() const
	{
		return MissingFloorCctvCamera;
	}
	FVector GetMissingFloorCctvCameraLocation() const;
	FRotator GetMissingFloorCctvCameraRotation() const;
	float GetMissingFloorCctvFieldOfView() const;

	/** 공동 쪽을 향한 석고보드만 떼고, 구조 스터드는 건드리지 않는다. */
	bool OpenMissingFloorCavity();
	/** 밤 4 재시도 때 탈착 패널의 외형과 충돌을 함께 복구한다. */
	bool ResetMissingFloorCavity();
	/** 5층 남쪽 끝 배관 점검 자리의 석고 덧판. 뜯으면 큰 점검구가 열린다(밤4 두 번째 단계). */
	bool SetMissingFloorInspectionOverlayRemoved(bool bRemoved);
	bool IsMissingFloorInspectionOverlayRemoved() const { return bMissingFloorInspectionOverlayRemoved; }
	/** 관리실 안쪽 방 백열등. 끌 때는 세기만 0이다(구역 표시는 UpdateLightZones가 쥔다). */
	void SetInnerRoomBulbOn(bool bOn);
	bool IsInnerRoomBulbOn() const { return bInnerRoomBulbOn; }
	/** 302호 장롱(짐 줄기 감독이 한 번 민다). */
	UStaticMeshComponent* GetWardrobe302() const { return Wardrobe302Mesh; }
	/** 302호 남벽 밑 빨래 바구니. 셋째 밤부터 그 자리에 조립대 상자가 놓이면 감독이 치운다. */
	UStaticMeshComponent* GetStorage302Basket() const { return Storage302Basket; }
	/** 302호 장롱 문틈 숨는 자리. 장롱을 밀면 감독이 같이 옮긴다. */
	AIGHidingSpot* GetWardrobe302HidingSpot() const { return Wardrobe302Hide; }
	/**
	 * 다른 액터가 만든 등을 층 구역에 넣는다. 그 층에 있지 않으면 UpdateLightZones가 숨긴다.
	 * 켜고 끄는 것은 만든 쪽이 세기로 한다.
	 */
	void AddZoneLight(class ULightComponent* Light, EIGLightZone Zone);
	bool IsMissingFloorCavityOpen() const { return bMissingFloorCavityOpen; }

	/**
	 * 복도 소화기를 브래킷에서 떨어뜨린다. 이 호출 전까지 소품은 계속 키네마틱이라
	 * 가만히 있을 때 시뮬레이션 비용이 0이고, 굴러서 멈추면 다시 고정된다.
	 * 이미 떨어뜨렸으면 false를 반환한다.
	 */
	bool DropCorridorExtinguisher();
	bool IsCorridorExtinguisherDropped() const { return bCorridorExtinguisherDropped; }
	FVector GetCorridorExtinguisherLocation() const;

	/**
	 * 냉장고가 실제로 서 있는 자리. §5.1의 험 존이 여기 붙는다.
	 * 좌표를 다른 파일에 한 번 더 적으면 냉장고만 옮겨지고 험은
	 * 옛 자리에서 계속 운다.
	 */
	FVector GetFridgeLocation() const;

private:
	// --- assembly helpers -------------------------------------------------
	UStaticMeshComponent* CreateBlock(
		const FVector& Center,
		const FVector& SizeCentimeters,
		UMaterialInterface* Material,
		bool bEnableCollision = true,
		UStaticMesh* MeshOverride = nullptr,
		const FRotator& Rotation = FRotator::ZeroRotator,
		USceneComponent* Parent = nullptr);
	/**
	 * 인쇄면을 몸통에서 떼어 낸 블록. 몸통을 돌려준다.
	 *
	 * 엔진 큐브는 여섯 면이 같은 UV를 쓴다. 그래서 두꺼운 몸통에 인쇄 재질을
	 * 그대로 주면 정면뿐 아니라 옆면·윗면·뒷면에도 같은 글자가 눌려 찍힌다.
	 * 소화전함 9 cm 마구리에 「소화전」이 한 번 더 나오고, 계량기함 6 cm
	 * 옆면에 「분전반」이 세로로 눌려 있던 것이 그것이다.
	 *
	 * PrintFacing은 월드 단위축이어야 한다. bPrintBothFaces는 돌출 간판처럼
	 * 양쪽에서 읽는 것에 쓴다.
	 */
	UStaticMeshComponent* CreatePrintedBlock(
		const FVector& Center,
		const FVector& SizeCentimeters,
		UMaterialInterface* BodyMaterial,
		UMaterialInterface* PrintMaterial,
		const FVector& PrintFacing,
		bool bEnableCollision = false,
		bool bPrintBothFaces = false);
	UStaticMeshComponent* CreatePhysicsProp(
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& Scale,
		const FVector& Location,
		const FRotator& Rotation,
		float MassKg);
	UPointLightComponent* CreateLight(
		const FVector& Location,
		float Intensity,
		float Radius,
		const FLinearColor& Color,
		bool bCastShadows,
		float SourceRadius = 0.0f,
		USceneComponent* Parent = nullptr,
		bool bDownlight = false);
	UAudioComponent* CreateAmbientBed(
		USoundBase* Sound,
		const FVector& Location,
		float Volume,
		float InnerRadius,
		float FalloffDistance);

	/** 기존 컴포넌트에 붙이는, 콜리전 없는 장식용 메시. */
	UStaticMeshComponent* CreateDecoOnComponent(
		USceneComponent* Parent,
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FVector& RelativeLocation,
		const FRotator& RelativeRotation,
		const FVector& RelativeScale);

	/** 생성된 텍스처 머티리얼을 불러온다. 없는 항목은 단색으로 대체한다. */
	void LoadTexturedMaterials();
	UMaterialInterface* TexMat(FName MaterialName, UMaterialInterface* Fallback) const;

	/** 반입한 포토그래메트리 소품의 스태틱 메시를 찾는다. 없으면 nullptr. */
	UStaticMesh* FindPhotoPropMesh(const TCHAR* AssetId) const;

	/**
	 * /Game/Meshes에서 직접 만든 소품 메시를 가져온다(Scripts/generate_meshes.py가 생성).
	 * 아직 생성되지 않았으면 Fallback을 반환한다.
	 */
	UStaticMesh* PropMesh(const TCHAR* MeshName, UStaticMesh* Fallback = nullptr) const;

	/**
	 * 직접 만든 소품 메시를 실제 크기로 놓는다. 이 메시들은 센티미터 단위로 모델링했고
	 * 바닥면이 원점에 있어서, BaseLocation이 물건이 놓이는 자리다.
	 * 메시가 아직 생성되지 않았으면 nullptr를 반환한다.
	 */
	UStaticMeshComponent* CreateProp(
		const TCHAR* MeshName,
		const FVector& BaseLocation,
		UMaterialInterface* Material,
		float YawDegrees = 0.0f,
		float UniformScale = 1.0f,
		bool bEnableCollision = false);

	/**
	 * 상호작용이 없는 편의점 상품 하나를 메시/머티리얼 배치에 추가한다.
	 * 편의점 상품은 게임플레이 콜리전이 없고, 너무 작아서 읽을 수 없게 되면 사라질 수 있다.
	 */
	bool AddStoreStockInstance(
		UStaticMesh* Mesh,
		UMaterialInterface* Material,
		const FTransform& RelativeTransform,
		bool bCastShadow);

	/** 직접 만든 매장 소품을 실제 크기로 추가한다. 메시가 없으면 false를 반환한다. */
	bool AddStoreStockProp(
		const TCHAR* MeshName,
		const FVector& BaseLocation,
		UMaterialInterface* Material,
		float YawDegrees = 0.0f,
		float UniformScale = 1.0f,
		bool bCastShadow = true);

	/** 같은 매장 상품 배칭 경로에 큐브 대체품을 추가한다. */
	void AddStoreStockBlock(
		const FVector& Center,
		const FVector& SizeCentimeters,
		UMaterialInterface* Material,
		bool bCastShadow,
		const FRotator& Rotation = FRotator::ZeroRotator);

	/** 배칭된 병 하나에 그림자를 드리우지 않는 인쇄 라벨을 둘러 붙인다. */
	void AddStoreStockBottleLabel(
		const FVector& BottleBase,
		float Radius,
		float BandBottomZ,
		float BandHeight,
		const TCHAR* LabelMaterialName,
		float YawDegrees);

	/** 인스턴스를 전부 추가한 뒤, 완성된 배치를 한 번만 등록한다. */
	void FinalizeStoreStockBatches();

	/** 드로우 콜 배칭과 인스턴스별 컬링을 확인하는 릴리스 런타임 계약. */
	bool ValidateStoreStockBatches(
		int32& OutBatchCount,
		int32& OutInstanceCount) const;

	/**
	 * 스캔한 소품을 TargetSize에 맞게 균등 스케일로 키우거나 줄여서 FloorCenter.Z 위에 놓는다.
	 * 소품을 반입하지 않았으면 nullptr를 반환하고, 그레이박스 대체품은 호출한 쪽이 처리한다.
	 */
	UStaticMeshComponent* PlacePhotoProp(
		const TCHAR* AssetId,
		const FVector& FloorCenter,
		const FVector& TargetSize,
		float YawDegrees,
		bool bEnableCollision = true);

	/**
	 * 실측한 실제 치수대로 가구를 세 축 모두 맞춰 놓는다.
	 *
	 * 2 m짜리 사무용 책상 같은 포토 스캔은 좁은 방에 맞추려고 균등 축소하면 높이가
	 * 커피 테이블만큼 낮아진다. 받침 높이와 앉았을 때의 자세가 게임플레이 조건인 곳에서만 쓰고,
	 * 장식용 스캔은 위의 비율 유지 함수로 계속 처리한다.
	 */
	UStaticMeshComponent* PlacePhotoPropExactSize(
		const TCHAR* AssetId,
		const FVector& FloorCenter,
		const FVector& TargetSize,
		float YawDegrees,
		bool bEnableCollision = true);

	UStaticMeshComponent* PlacePhotoPropInternal(
		const TCHAR* AssetId,
		const FVector& FloorCenter,
		const FVector& TargetSize,
		float YawDegrees,
		bool bEnableCollision,
		bool bPreserveAspectRatio);

	// --- construction stages ---------------------------------------------
	void InitializePrologue();
	bool PositionPlayer();
	void BuildApartment();
	/** 403호 현관 옆 욕실. BuildApartment 뒤, 같은 4층 기준 좌표로 짓는다. */
	void BuildBathroom();

	/** 현재 단계까지 온 노화 평면은 보이고 나머지는 숨긴다. */
	void ApplyUnit403AgeStage();
	void BuildCorridor();
	/** 서쪽 계단탑. 1층부터 4층까지 실제 계단과 층·반 층 참, 바깥 벽돌. */
	void BuildStairCore();
	/** 2층과 3층 복도, 201호 자재 창고와 302호 빈집. */
	void BuildLowerFloors();
	void BuildLobby();
	/** 관리실 안쪽 방(BuildLobby가 부른다). */
	void BuildInnerRoom();
	/**
	 * 없는 층 밤3: 실제 4층 계단을 옥상까지 이어 짓고, 6.4 m 물탱크 옆 통로를 만들고,
	 * 같은 슬래브 위에 덜 지은 별관을 놓는다.
	 */
	void BuildFifthFloorAnnex();
	void BuildAlley();
	void BuildStore();
	void BuildSkyAndFog();
	/** 옥상과 골목 하늘 끝에 보이는 먼 동네. 새벽 네 시 반의 빌라촌 불빛이다. */
	void BuildDistantSkyline();
	void SpawnInteractables();
	/** §4 숨는 자리, 건전지, 계단실 방화문과 고임목, 403호 걸쇠. */
	void SpawnShelterProps(const FActorSpawnParameters& SpawnParameters);
	void AddStaticPurchaseBagProxy(
		AIGPickupItem* WaterBottle,
		EIGPurchaseProfile PurchaseProfile);
	void RefreshPurchaseProfilePresentation();
	void CreateAmbience();

	UFUNCTION()
	void HandleStoryStateChanged(FGameplayTag StateTag, bool bAdded);

	/** 물병을 바꿔 들면 계산대 문구와 봉투 표시를 다시 맞춘다. */
	UFUNCTION()
	void HandlePurchaseSelectionChanged(AIGPickupItem* Item);

	/** 발에 걸린 물리 소품이 부딪는 소리. 소화기는 제 낙하음이 따로 있어 뺀다. */
	UFUNCTION()
	void HandlePhysicsPropHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit);

	/** 복도 형광등 하나에 걸리는, 낡은 안정기의 떨림. */
	void HandleCorridorFlicker();

	// --- components -------------------------------------------------------
	UPROPERTY(VisibleAnywhere, Category = "Prologue|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> GeometryComponents;

	/**
	 * 상호작용이 없는 빽빽한 편의점 상품. 아이템마다 UObject와 드로우 제출을 쓰지 않고,
	 * 머티리얼/메시 쌍마다 컴포넌트 하나를 쓴다.
	 */
	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> StoreStockBatches;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Lighting")
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Lighting")
	TObjectPtr<UPostProcessComponent> PostProcess;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> AmbientBeds;

	// --- assets -----------------------------------------------------------
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> PlaneMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> ConeMesh;

	/** Scripts/create_textured_materials.py가 만든 텍스처 PBR 머티리얼. */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UMaterialInterface>> TexturedMaterials;

	/** Scripts/generate_meshes.py가 만든 회전체·베벨 처리 소품 메시. */
	UPROPERTY(Transient) mutable TMap<FName, TObjectPtr<UStaticMesh>> PropMeshes;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Atmosphere")
	TObjectPtr<UExponentialHeightFogComponent> HeightFog;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Atmosphere")
	TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Atmosphere")
	TObjectPtr<USkyLightComponent> SkyAmbient;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Atmosphere")
	TObjectPtr<UDirectionalLightComponent> PreDawnSun;

	UPROPERTY(VisibleAnywhere, Category = "Prologue|Atmosphere")
	TObjectPtr<UDirectionalLightComponent> MoonLight;

	/** 4층 전체(403호와 그 복도)가 이 아래에 붙는다. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> UpperFloorRoot;

	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WallMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> FloorMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WoodMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> BeddingMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DoorMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> AlarmMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> AsphaltMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> ConcreteMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> ConcreteDarkMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> StoreFloorMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> LightPanelMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SignMintMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SignWhiteMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> GlassMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> MetalFrameMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> FridgeBodyMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> FridgeInteriorMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> PlasticDarkMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> TrashBagMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> CardboardMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WaterBlueMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> BottleGreenMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> BottleBrownMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SnackRedMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SnackYellowMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SnackBlueMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WindowGlowMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WindowDarkMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> NightSkyMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> CloudSkyMaterial;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> CloudSkyMesh;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CloudSkyInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> StreetLampGlowMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> CoolerBodyMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> CounterTopMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> ScreenGlowMaterial;

	// --- spawned actors ---------------------------------------------------
	UPROPERTY(Transient) TObjectPtr<AIGFridge> Fridge;
	UPROPERTY(Transient) TObjectPtr<AIGSwingDoor> HomeDoor;
	UPROPERTY(Transient) TObjectPtr<AIGSwingDoor> BuildingDoor;
	UPROPERTY(Transient) TObjectPtr<AIGElevator> Elevator;
	UPROPERTY(Transient) TObjectPtr<AIGSlidingDoor> StoreDoor;
	UPROPERTY(Transient) TObjectPtr<AIGCheckoutCounter> Checkout;
	UPROPERTY(Transient) TObjectPtr<AIGNeighborhoodLifeDirector> NeighborhoodLifeDirector;
	UPROPERTY(Transient) TObjectPtr<AIGZoneTrigger> ChapterOneApartmentExitZone;
	UPROPERTY(Transient) TObjectPtr<AIGZoneTrigger> LeftHomeZone;
	UPROPERTY(Transient) TObjectPtr<AIGZoneTrigger> StoreEntryZone;
	UPROPERTY(Transient) TArray<TObjectPtr<AIGPickupItem>> WaterBottles;

	// 천장 조명. 나중 챕터에서 하나씩 끌 수 있게 들고 있는다.
	// 조명 하나는 점광원과 그 밑의 발광 원판 두 가지로 이루어져 있다.
	// 광원만 끄면 검은 천장에 밝은 고리만 매달려 있어서, 정전이 아니라 렌더링 버그처럼 보인다.
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> CorridorLights;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> CorridorLightDiscs;
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> LobbyLights;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LobbyLightDiscs;
	UPROPERTY(Transient) TObjectPtr<AIGFlashlightPickup> Flashlight;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> HomeCeilingLight;
	/** 403호 욕실 천장 등. 욕실 문 옆 스위치가 세기를 정한다. */
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> BathroomLight;
	/**
	 * 없는 층: 필로티 주차장 거리 쪽에 내려오는 셔터. 계단탑 1층 출입구와
	 * 연결통로가 셔터 안쪽에 남아 그 시간에도 1층 로비와 관리실까지 걸어갈 수
	 * 있다. 감추고 충돌을 끈 채 지어 두고, SetTheHourSealed만 내린다.
	 */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> StairCoreNightGate;
	/** 2·3층 복도와 집의 등. 그 시간에는 꺼진다. */
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> LowerFloorLights;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LowerFloorLightDiscs;
	/** 위 묶음의 낮 세기. 밤과 차단기가 0으로 내렸다가 이 값으로 되돌린다. */
	TArray<float> LowerFloorLightIntensities;
	/** 계단탑 1~4층 참의 센서등과 갓. 켜고 끄는 일은 StairSensorLights가 한다. */
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> StairSensorLightComponents;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> StairSensorLamps;
	UPROPERTY(Transient) TObjectPtr<AIGStairSensorLights> StairSensorLights;
	void ApplyServiceLights();
	/** P1: 돌지 않는 다섯 번째 계량기의 다이얼과 죽은 차단기. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> FifthMeterDisc;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> UtilityMeterDiscs;
	TArray<float> UtilityMeterPhases;

	/** §14 CCTV 채널 5's housing, high in the annex's south-west corner. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> MissingFloorCctvCamera;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> UnnamedBreakerToggle;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> CommonBreakerToggle;
	/** 밤1: the corridor extinguisher, kinematic until its scripted fall. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> CorridorExtinguisher;
	bool bCorridorExtinguisherDropped = false;
	FTimerHandle ExtinguisherSettleTimer;
	/** 소품마다 마지막으로 소리를 낸 시각. 구르며 닿는 접촉이 톡톡 이어지지 않게. */
	TMap<TWeakObjectPtr<UPrimitiveComponent>, double> PropImpactLastSeconds;
	double PropImpactLastAnySeconds = -1.0;
	/** 막 생긴 소품이 바닥에 자리 잡는 충돌은 소리가 아니다. 이 시각 전은 듣지 않는다. */
	double PropImpactArmedAtSeconds = 0.0;

	/** 챕터가 서쪽 복도 조명을 맡고 있는 동안 true. 깜빡임 핸들러 참고. */
	bool bCorridorFlickerSuspended = false;
	bool bCommonInspectionLightsEnabled = true;
	bool bTheHourSealed = false;

	/**
	 * 밤의 등 배율. 그 시간에는 복도 등 넷 중 서쪽 하나만 떨리며 남고 로비는
	 * 우편함 위 하나만 남는다. SetFixtureLive가 다시 켤 때도 이 배율을 곱하므로
	 * 연출이 밤에 등을 되살려도 낮의 밝기로 돌아오지 않는다.
	 */
	float NightFixtureScale(int32 Index, bool bCorridor) const;
	void SetFixtureDiscLit(UStaticMeshComponent* Disc, bool bLit) const;
	/** 등·안개·카메라 룩을 그 시간에 맞추거나 새벽으로 되돌린다. */
	void ApplyNightAtmosphere(bool bSealed);
	/** 밤이 끝난 뒤의 아침빛. 입주 저녁과 새벽의 조명을 구분한다. */
	void ApplyExteriorTimeOfDay();
	/** 공용 복도의 센서등. 계량기 퍼즐과 야간 연출이 등을 끄면 개입하지 않는다. */
	void UpdateCorridorSensors(const FVector& LocalEye);
	/** 골목 바깥에서 보는 동안 밝은 쪽을 더 눌러 편의점 유리 안이 하얗게 날지 않게 한다. */
	void UpdateAlleyLook(const FVector& LocalEye);
	TArray<double> CorridorSensorLastSeen;
	/**
	 * 창 너머 도로. 그 시간에는 건물이 닫혀 바깥이 멀어지고, 새벽에는 천천히
	 * 차오른다. 페이더만 움직인다 — 배수를 건드리거나 0으로 내리면 멈춘다.
	 */
	void ApplyStreetNightLevel(bool bNight);

	/**
	 * §11 V1 ③ 세대 문틈 누광. 그 시간 401호는 라디오를 끄고 불만 켠 채 벽
	 * 소리를 듣는다. 작년 7월 29일 새벽 벽에 같은 리듬으로 대답한 사람이다(§3.5).
	 * 문 아래로 따뜻한 줄 하나와 바닥에 번지는 빛이 새고, 유담이 문 앞에 서면
	 * 안쪽에서 발 그림자가 그 줄을 끊는다. 밤마다 한 번, 문 너머로 확인하는 순간이다.
	 */
	void SetUnit401GapLit(bool bLit);
	void PollUnit401GapVisitor();
	void AdvanceUnit401GapBeat();
	/** 문틈 줄을 칸으로 나눠 발이 선 자리만 가린다. First < 0이면 전부 켠다. */
	void SetUnit401GapShadow(int32 FirstSegment, int32 SegmentCount);

	/**
	 * 카메라가 있는 층에서 보일 수 없는 공간의 광원을 끈다. 4층의 창은 모두
	 * 불투명한 원경이라 창으로 드는 골목 빛도 그 층의 광원으로 치고, 계단의 층 압축은
	 * 모퉁이 뒤라 로비가 보이지 않는다. 세기(연출)는 건드리지 않고 표시 여부만 바꾼다.
	 */
	void UpdateLightZones();

	/**
	 * 창밖과 옥상 둘레의 동네가 몇 집이나 깨어 있는지(0~1). 입주한 저녁에는 거의
	 * 다 켜져 있고, 04:30에는 몇 집만 남았다가 새벽 출근하는 집부터 하나둘 켜진다.
	 * 원경 재질이 커스텀 프리미티브 데이터 0번으로 받아 창마다 켜고 끈다.
	 */
	void UpdateNeighborhoodAwake();
	UPROPERTY(Transient) TArray<TObjectPtr<UPrimitiveComponent>> NightViewSurfaces;
	FTimerHandle NeighborhoodAwakeTimer;
	double HourSealedAtSeconds = -1.0;
	EIGLightZone BuildingLightZone = EIGLightZone::Always;
	TArray<TWeakObjectPtr<class ULightComponent>> ZoneLights[static_cast<int32>(EIGLightZone::Count)];
	int32 ActiveLightBand = -1;
	// 0: 403호 문이 열려 있거나 4층이 아님, 1: 닫힌 403호 안, 2: 닫힌 403호 밖.
	int32 ActiveHomeView = -1;
	FTimerHandle LightZoneTimer;

	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Unit401GapSegments;
	/** 303호 문 옆 새벽배송 보냉 가방. 그 시간에만 놓여 있다. */
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> DawnDeliveryBag;
	UPROPERTY(Transient) TObjectPtr<class URectLightComponent> Unit401GapLight;
	/**
	 * §11 V1 ⑥ 창으로 드는 골목 빛. 건너편 빌라 벽이 아래 보안등을 받아 주황빛으로 밝고, 그 빛이
	 * 4층 복도 창 넷과 403호 창으로 들어온다. 밤에만 켜고 정전과 상관없다.
	 */
	UPROPERTY(Transient) TArray<TObjectPtr<class URectLightComponent>> CorridorWindowGlows;
	UPROPERTY(Transient) TObjectPtr<class URectLightComponent> BedroomWindowGlow;
	float CorridorWindowGlowIntensity = 2000.0f;
	float BedroomWindowGlowIntensity = 2400.0f;
	FTimerHandle Unit401GapPollTimer;
	FTimerHandle Unit401GapBeatTimer;
	float Unit401GapLightIntensity = 0.0f;
	int32 Unit401GapBeatStep = 0;
	bool bUnit401GapBeatPlayed = false;

	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> DegradedCorridorLight;
	UPROPERTY(Transient) TObjectPtr<class AIGStoreClerk> StoreClerk;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> JingleComponent;
	/** Bed_City_Night. 새벽마다 차오르는 도로. */
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> StreetBedComponent;

	/** 설정해 두면 조립 헬퍼가 SceneRoot 대신 이쪽에 붙인다. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ActiveParent;

	/** 포털 없이 이어지는 없는 층 경로의 콜리전 확인 기록. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MissingFloorRooftopRouteFloors;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> MissingFloorUpperStairSteps;

	/** 밤4: 위층 계단·옥상·별관 회로에 걸린 실용 조명 셋. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> MissingFloorAnnexLights;
	/**
	 * 403호의 전등. 머리맡 스탠드, 싱크대 아래 등, 천장 등, 욕실 등이다. 넷째 밤 차단기가
	 * 내려가면 같이 죽는다. 달빛과 창에 비친 빛은 전기가 아니라 여기 넣지 않는다.
	 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> UnitPoweredLights;
	/** 4일 차 밤의 별관 차단기. 층별 조명 구역이 이 값을 거스르지 않는다. */
	bool bMissingFloorAnnexPowered = true;
	/** SetRemoteViewActive로 켜 둔 화면 수. 0보다 크면 조명 구역은 모든 층을 켠다. */
	int32 RemoteViewCount = 0;

	/** §11 V2: 발자국과 끌린 자국이 남는 5층 먼지. */
	UPROPERTY(Transient)
	TObjectPtr<UIGSettledDustComponent> SettledDust;

	/** §11 V2: 403호 3단계 노화. Both stages are built hidden and revealed. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Unit403AgeStageOne;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Unit403AgeStageTwo;

	int32 Unit403AgeStage = 0;

	/** 가운데 칸에서 떼어 낼 수 있는 석고보드 면. 스터드와 증거는 그대로 남는다. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> MissingFloorCavityWallPanel;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> MissingFloorInspectionOverlay;
	bool bMissingFloorInspectionOverlayRemoved = false;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> InnerRoomBulb;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> InnerRoomBulbGlow;
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> InnerRoomBulbLight;
	bool bInnerRoomBulbOn = false;
	static constexpr float InnerRoomBulbIntensity = 1500.0f;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Wardrobe302Mesh;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Storage302Basket;
	UPROPERTY(Transient)
	TObjectPtr<AIGHidingSpot> Wardrobe302Hide;

	/** 앞면의 손자국은 석고보드를 떼면 같이 따라 나온다. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> MissingFloorCavityWallResidue;
	bool bMissingFloorCavityOpen = false;

	/** 실측한 책상 상판 높이. */
	float DeskSurfaceWorldZ = 0.0f;

	/** 배치 검사는 생성된 컴포넌트를 재사용하며, 평소에는 추적 검사를 실행하지 않는다. */
	TWeakObjectPtr<UStaticMeshComponent> ApartmentPlacementFloor;
	TWeakObjectPtr<UStaticMeshComponent> ApartmentPlacementBedside;
	TWeakObjectPtr<UStaticMeshComponent> ApartmentPlacementDesk;
	TWeakObjectPtr<UStaticMeshComponent> ApartmentPlacementLamp;
	TWeakObjectPtr<UStaticMeshComponent> ApartmentPlacementPencilCup;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> ApartmentPlacementDeskFeet;

	FTimerHandle CorridorFlickerHandle;
	/**
	 * 위층 사람이 죽어 가는 서쪽 등에 얼마나 가까운지(0~1). 두드리거나 쫓으면
	 * 더 올라간다. 등이 끊기는 빈도가 이 값을 따른다 — 그 시간에만 쓴다.
	 */
	float ComputeListenerNearness();
	TWeakObjectPtr<class AIGListenerEntity> CachedListener;
	double NextListenerSearchSeconds = 0.0;
	float DegradedLightBaseIntensity = 850.0f;
	uint32 FlickerHashCounter = 0;
	int32 PlayerPositionAttempts = 0;
	int32 BlockCounter = 0;
	bool bPrologueInitialized = false;
};
