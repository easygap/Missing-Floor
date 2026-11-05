"""Triangle budgets and LOD chains for the procedurally authored meshes.

`generate_meshes.py` lathes, sweeps and booleans every hero prop from scratch.
That is how they get their real thickness and their real dimensions, and it is
also how a 500 mL bottle ends up with sixty-four radial segments through every
one of its profile rings whether the player is holding it or looking at it from
the far end of the alley.

Until now the mesh build asked the engine for a LOD *group* and stopped, and
the props flagged story-critical asked for nothing at all — those shipped as a
single full-density LOD with no reduction at any distance. This module states
what the meshes actually have to be:

* a triangle budget for LOD0 per class, enforced by simplification at bake
  time rather than by hoping the author counted;
* an explicit LOD chain with authored screen sizes, so the same prop reduces
  the same way on every machine and in a cook, instead of depending on
  whichever LOD group the engine version happens to define;
* a lightmap UV channel, because these are static props in a Lumen scene.

Kept free of ``unreal`` so the release validator and any offline tool can read
the same numbers the bake used.
"""

from __future__ import annotations


class MeshClass:
    """A budget and a reduction curve for one family of props."""

    def __init__(self, name, lod0_triangles, chain, lightmap_resolution):
        self.name = name
        self.lod0_triangles = lod0_triangles
        # (LOD0 삼각형 대비 퍼센트, LOD가 넘겨받는 화면 크기)
        self.chain = tuple(chain)
        self.lightmap_resolution = lightmap_resolution

    @property
    def lod_count(self) -> int:
        return 1 + len(self.chain)


# 화면 크기는 메시의 바운딩 스피어가 차지하는 화면 높이 비율이다. 0.5는 프레임의 절반을 채우는 것(손에 든 소품), 0.06은 방 건너편의 물건,
# 0.015는 골목 끝.
HERO = MeshClass(
    "hero",
    # 히어로 소품은 손전등 아래 팔 길이에서 살펴보므로 LOD0를 넉넉히 준다. 그래도 예산이다. 예산 이전 굽기에서는 기어가는 몸이 4만, 공구 카트가
    # 2.6만까지 갔는데, 플레이어가 닿을 수 있는 어떤 거리에서도 1080p 프레임이 풀어낼 수 있는 실루엣보다 많다.
    lod0_triangles=12000,
    chain=((0.55, 0.28), (0.25, 0.09), (0.10, 0.025)),
    lightmap_resolution=64,
)

PROP = MeshClass(
    "prop",
    # 선반·테이블 잡동사니: 병, 컵, 통, 손잡이, 쪽지.
    lod0_triangles=3000,
    chain=((0.45, 0.20), (0.18, 0.06), (0.07, 0.015)),
    lightmap_resolution=32,
)

LARGE = MeshClass(
    "large",
    # 플레이어가 돌아서 지나가는 설비: 물탱크, 접근 계단, 서비스 캐비닛, 옥상 문. 이것들은 훨씬 멀리서도 실루엣을 유지하므로 체인이 늦게 시작하고 그리 낮게
    # 내려가지 않는다.
    lod0_triangles=9000,
    chain=((0.60, 0.14), (0.30, 0.045), (0.12, 0.010)),
    lightmap_resolution=96,
)

MESH_CLASSES = {cls.name: cls for cls in (HERO, PROP, LARGE)}

# 이야기에서 플레이어 손에 쥐이거나 얼굴에서 1 m 안에 놓이는 소품.
HERO_MESHES = frozenset({
    "SM_AlleyCatRun",
    "SM_CrackedPhone",
    "SM_P3ValveWheelLarge",
    "SM_P3ValveWheelSmall",
    "SM_LabelSleeve",
    "SM_StickyNote76mm",
    "SM_CaptureMercyNote",
    "SM_ListenerEntityCrawl",
    "SM_FinalCavityClothingShell",
    "SM_FinalCavityBoneInsert",
    "SM_FinalCavityTarp",
    "SM_FinalCavityBrokenCaster",
    "SM_MokHansooWorkwear",
    "SM_MokHansooHeadHands",
    "SM_MokHansooGypsumBoard",
    "SM_TuningHammer",
    "SM_TunerToolCart",
    "SM_ComplaintLedger",
    "SM_CalendarJournal",
})

# 옥상 물탱크·방화문처럼 이름으로 묶던 큰 설비는 옛 이야기와 함께 빠졌다.
LARGE_MESH_PREFIXES = ()

# 손으로 배치한 인쇄 아트를 UV에 가진 메시: 라벨 띠, 컵 슬리브, 포스트잇. 단순화는 버텍스를 옮겨도 되지만 UV 이음을 가로질러 합치면 안 된다. 그래서
# split-vertex 보존을 켜 두고 더 공격적인 병합은 하지 않는다.
PRINTED_SURFACE_MESHES = frozenset({
    "SM_LabelSleeve",
    "SM_StickyNote76mm",
    "SM_CaptureMercyNote",
    "SM_ComplaintLedger",
    "SM_CalendarJournal",
    "SM_MilkCarton",
})


def classify(asset_name: str) -> MeshClass:
    """The budget class one generated mesh belongs to."""
    if asset_name == "SM_AcOutdoorUnit" or asset_name.startswith(LARGE_MESH_PREFIXES):
        return LARGE
    if asset_name in HERO_MESHES:
        return HERO
    return PROP


SMALL_ROUND_CHAINS = {
    # 12~36삼각형 인쇄물은 축약하면 모서리가 무너진다. 거리에 따라 숨긴다.
    "SM_DoorDeliveryMagnet": ((1.0, .20), (1.0, .06), (1.0, .015)),
    "SM_RentalNoticeA4": ((1.0, .20), (1.0, .06), (1.0, .015)),
    "SM_ApartmentCalendar2025": ((1.0, .20), (1.0, .06), (1.0, .015)),
    "SM_NeighborMemo402": ((1.0, .20), (1.0, .06), (1.0, .015)),
    # 3.4cm 마개에 일반 소품의 20% 전환점을 쓰면 눈앞에서도 원둘레가 무너진다.
    # 마지막 단계는 화면 높이 0.5%(1080p에서 약 5px)부터만 허용한다.
    "SM_BottleCap": ((.80, .035), (.55, .012), (.30, .005)),
    # 투명한 병 어깨는 윤곽과 굴절이 함께 보이므로 팔 길이에서는 원형을 보존한다.
    "SM_WaterBottle": ((.60, .10), (.30, .040), (.12, .012)),
}


def lod_plan(asset_name: str, mesh_class=None):
    """[(lod index, percent triangles, screen size)] for the reduced LODs."""
    mesh_class = mesh_class or classify(asset_name)
    return [
        (index + 1, percent, screen)
        for index, (percent, screen) in enumerate(SMALL_ROUND_CHAINS.get(asset_name, mesh_class.chain))
    ]


def triangle_budget(asset_name: str) -> int:
    return classify(asset_name).lod0_triangles


def preserves_uv_seams(asset_name: str) -> bool:
    return asset_name in PRINTED_SURFACE_MESHES
