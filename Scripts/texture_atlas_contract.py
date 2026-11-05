"""Shared, dependency-free contract for the printed-artwork texture atlas.

Every notice, plate, label and shop sign in the game is a separate
1-channel colour texture on its own material, and each of those is a separate
draw call and a separate streaming entry. There are twenty-five of them, none of
them tiles, and most of them are on screen at the same time in the store and on
the fourth-floor landing. That is exactly the set an atlas is for.

This module is imported by three very different callers -- the offline packer,
the release validator, and the in-editor material builder -- so it must stay
free of both Pillow and ``unreal``.

The atlas is authored, not discovered: ``PRINT_ATLAS_ENTRIES`` is the list of
textures allowed in, in a fixed order, so two machines pack identical pages.
"""

from __future__ import annotations

import json
import os


PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SOURCE_ART_DIR = os.path.join(PROJECT_ROOT, "Content", "SourceArt")
ATLAS_DIR = os.path.join(SOURCE_ART_DIR, "Atlas")
MANIFEST_PATH = os.path.join(ATLAS_DIR, "print_atlas.json")

# 페이지가 개별 텍스처 옆으로 임포트되는 패키지 경로.
ATLAS_TEXTURE_ROOT = "/Game/Prototype/Textures"
ATLAS_PAGE_PREFIX = "T_PrintAtlas"

MANIFEST_VERSION = 2

# 2048은 PERFORMANCE.md의 최소 사양에서 8 MB BC7 블록 하나로 스트리밍되는 가장 큰 페이지다.
#
# 지금 인쇄물은 25장, 6.91 Mpx라 넓이만 보면 두 장에 들어간다. 그런데 폭이 1024인 메모 둘과 라벨 넷은 거터 때문에 한 줄에 둘씩 설 수 없어
# 세로로만 쌓이고, 그래서 2048 두 장 뒤에 1024 한 장이 붙는다.
#
# 페이지는 내용이 필요한 만큼만 커진다. 최대 크기로 패킹한 뒤 각 페이지를 내용이 들어가는 가장 작은 2의 거듭제곱 박스에 다시 패킹한다. 그래서 한 페이지의
# 3분의 1만 찬 꼬리 페이지는 거의 빈 2048x2048이 아니라 2048x1024로 나간다. 모든 페이지는 두 축 모두 2의 거듭제곱을 유지하고, 블록
# 압축기가 원하는 것이 그것이다.
PAGE_SIZE = 2048

# 후보 페이지 모양을 면적이 작은 순으로. 패커가 이 목록을 따라가며 페이지 내용이 들어가는 첫 모양을 쓴다.
PAGE_SHAPES = tuple(sorted(
    (
        (width, height)
        for width in (256, 512, 1024, 2048)
        for height in (256, 512, 1024, 2048)
    ),
    key=lambda shape: (shape[0] * shape[1], max(shape)),
))

# 모든 항목 둘레에 가장자리를 늘린 번짐 8픽셀. 2048에서 1/32 밉까지 이웃이 샘플에 못 들어오고, 그 이상은 이 아트가 읽힐 거리를 한참 넘는다.
GUTTER = 8

# 거터가 이웃을 구분하는 밉 체인의 깊이. 밉마다 절반이 되어 8, 4, 2, 1이고 다섯 번째 레벨에서는 반 텍셀이라 항목들이 서로 평균에 섞이기 시작한다.
# Unreal에는 밉 체인을 텍스처별로 일찍 끊는 방법이 없어서 강제하지는 않는다. 거터가 충분히 크다는 것을 말해 주는 숫자일 뿐이다. 밉 3에서 2048
# 페이지는 256 px이고 256 px 공지문은 32 px이라, 거기에 적힌 것이 읽힐 거리를 한참 지났다.
GUTTER_SAFE_MIP_LEVELS = GUTTER.bit_length() - 1

# 항목은 이 순서로 패킹된다. 텍스처를 추가할 때는 끝에 붙여서 기존 페이지 배치가 유지되게 한다. 순서를 다시 섞는 것은 의도된 행위여야 한다.
PRINT_ATLAS_ENTRIES = (
    # 세대 문과 4층 층계참.
    "T_Plate401_D",
    "T_Plate402_D",
    "T_Plate403_D",
    "T_DoorLock_D",
    "T_Intercom_D",
    "T_SwitchPlate_D",
    "T_MercyNoteUnderDoor_D",
    "T_CaptureMercyNote_D",
    # Lobby.
    "T_SignVilla_D",
    "T_Calendar_D",
    # Apartment paper.
    "T_ArrivalContract_D",
    "T_NoteFridge_D",
    # 매장 내부 인쇄물.
    "T_PosterSale_D",
    "T_TobaccoNotice_D",
    "T_SignAux5MonitorOnly_D",
    # Product artwork.
    "T_LabelWater_D",
    "T_LabelGreenTea_D",
    "T_LabelBarley_D",
    "T_LabelSoda_D",
    # Alley shopfronts.
    "T_SignLaundry_D",
    "T_SignHair_D",
    "T_SignHof_D",
    "T_SignSuper_D",
    "T_SignPC_D",
    "T_SignKaraoke_D",
)

# 아틀라스에서 빠져야 하는 텍스처와 그 이유. 나중에 읽는 사람이 '친절하게' 다시 넣지 않도록 명시해 둔다.
#
# HUD가 경로로 로드하는 셋이 까다롭다. 일반 월드 인쇄 머티리얼이기도 해서 아틀라스 후보로 딱 보이는데, 아틀라스에 넣으면 생기는 피해가 에디터에서는 전혀
# 드러나지 않는다. 캔버스 그리기는 텍스처 전체를 샘플링하고 사각형을 가리킬 UV 변환이 없다. 더 나쁘게는, 리터럴 경로에 대한 LoadObject는 쿠커에게
# 보이지 않아서 머티리얼이 그 텍스처를 샘플링하지 않게 되는 순간 pak에 남겨 둘 것이 없고 HUD는 아무것도 그리지 않는다. 그 셋 중 하나가
# PRINT_ATLAS_ENTRIES에 다시 나타나면 Scripts/check_cook_references.py가 실패한다.
ATLAS_EXCLUSIONS = {
    "T_SignMain_D": "1K facade hero sign, lit by its own emissive path",
    "T_SignBlade_D": "1K facade hero sign, lit by its own emissive path",
    "T_TitleBackground_D": "full-screen frontend art, never in the world",
    "T_EpilogueWorkshop_D": "§9 에필로그 정지 화면, 월드에 놓이지 않는다",
    "T_EpilogueAutumn_D": "§9 에필로그 정지 화면, 월드에 놓이지 않는다",
    "T_EpilogueServiceBay_D": "§9 에필로그 정지 화면, 월드에 놓이지 않는다",
    "T_EpilogueDoorNote_D": "§9 에필로그 정지 화면, 월드에 놓이지 않는다",
    "T_MissingFloorJournalPaper_D": "UI group, no mips, not streamed",
    "T_AudioCalibrationWall_D": "UI group, no mips, not streamed",
    "T_MeterBox_D": "the journal draws it to the canvas; HUD path load",
    "T_PaperClean_V2_D": "the receipt panel draws it to the canvas; HUD path load",
    "T_PaperOld_V2_D": "the reading panel draws it to the canvas; HUD path load",
}


class AtlasContractError(RuntimeError):
    """Raised when the atlas on disk does not satisfy the contract."""


def page_asset_name(page_index: int) -> str:
    return f"{ATLAS_PAGE_PREFIX}{page_index}_D"


def page_file_name(page_index: int) -> str:
    return f"{page_asset_name(page_index)}.png"


def page_package_path(page_index: int) -> str:
    return f"{ATLAS_TEXTURE_ROOT}/{page_asset_name(page_index)}"


def source_texture_path(stem: str) -> str:
    return os.path.join(SOURCE_ART_DIR, f"{stem}.png")


def page_dimensions(manifest: dict, page_index: int) -> tuple[int, int]:
    """(width, height) of one page. Pages are not all the same shape."""
    page = manifest["pages"][page_index]
    return (page["width"], page["height"])


def load_manifest(path: str = MANIFEST_PATH, strict: bool = True) -> dict:
    """Reads the packed layout, or raises if it has not been built.

    ``strict`` also checks membership against PRINT_ATLAS_ENTRIES. A caller
    that only needs the layout -- where each stem landed and on what page --
    passes False, so it works on any well-formed manifest instead of only on
    this project's contracted one.
    """
    if not os.path.isfile(path):
        raise AtlasContractError(
            f"No atlas manifest at {path}. Run Scripts/build_texture_atlas.py."
        )
    with open(path, "r", encoding="utf-8") as handle:
        manifest = json.load(handle)
    if strict:
        validate_manifest(manifest)
    else:
        validate_manifest_geometry(manifest)
    return manifest


def try_load_manifest(path: str = MANIFEST_PATH, strict: bool = True):
    """Manifest if it is present and valid, otherwise None.

    The material builder uses this: a checkout that has not run the packer
    yet still produces a playable build from the individual textures.
    """
    try:
        return load_manifest(path, strict=strict)
    except (AtlasContractError, ValueError):
        return None


def validate_manifest(manifest: dict) -> None:
    """Full check: the geometry, plus the entry set this project contracted."""
    validate_manifest_geometry(manifest)

    entries = manifest.get("entries") or {}
    missing = [name for name in PRINT_ATLAS_ENTRIES if name not in entries]
    if missing:
        raise AtlasContractError(
            f"Atlas is missing {len(missing)} contracted entries: "
            + ", ".join(missing[:6])
        )
    extra = [name for name in entries if name not in PRINT_ATLAS_ENTRIES]
    if extra:
        raise AtlasContractError(
            "Atlas holds textures outside the contract: " + ", ".join(extra)
        )


def validate_manifest_geometry(manifest: dict) -> None:
    """Shape, bounds, gutters and UV maths, for any set of entries.

    Split out from validate_manifest so the packer's self-test can check the
    same maths against synthetic fixtures, which are deliberately nothing to
    do with this project's contracted texture list.
    """
    if manifest.get("version") != MANIFEST_VERSION:
        raise AtlasContractError(
            f"Atlas manifest version {manifest.get('version')} "
            f"!= {MANIFEST_VERSION}"
        )
    page_size = manifest.get("page_size")
    if page_size != PAGE_SIZE:
        raise AtlasContractError(f"Atlas page size {page_size} != {PAGE_SIZE}")
    if manifest.get("gutter") != GUTTER:
        raise AtlasContractError(
            f"Atlas gutter {manifest.get('gutter')} != {GUTTER}"
        )

    entries = manifest.get("entries") or {}
    pages = manifest.get("pages") or []
    if not pages:
        raise AtlasContractError("Atlas manifest lists no pages")
    for page in pages:
        for axis in ("width", "height"):
            extent = page.get(axis)
            if not isinstance(extent, int) or extent <= 0:
                raise AtlasContractError(
                    f"Atlas page {page.get('index')} has no {axis}"
                )
            if extent & (extent - 1):
                raise AtlasContractError(
                    f"Atlas page {page.get('index')} {axis} {extent} is not a "
                    "power of two"
                )
            if extent > PAGE_SIZE:
                raise AtlasContractError(
                    f"Atlas page {page.get('index')} {axis} {extent} exceeds "
                    f"the {PAGE_SIZE} maximum"
                )

    occupied: dict[int, list[tuple[str, int, int, int, int]]] = {}
    for name, entry in entries.items():
        page = entry["page"]
        if not 0 <= page < len(pages):
            raise AtlasContractError(f"{name} references page {page}")
        page_width = pages[page]["width"]
        page_height = pages[page]["height"]
        x, y = entry["x"], entry["y"]
        width, height = entry["w"], entry["h"]
        if x < 0 or y < 0:
            raise AtlasContractError(f"{name} starts outside page {page}")
        # 페이지 가장자리에는 거터가 필요 없다. 너머에 이웃이 없고 샘플러가 클램프하기 때문이다. 거터는 옆 항목을 위한 것일 뿐이다.
        if x + width > page_width or y + height > page_height:
            raise AtlasContractError(f"{name} overruns page {page}")
        occupied.setdefault(page, []).append((name, x, y, width, height))

        # UV는 항목이 실제로 앉은 페이지를 기준으로 정규화한다. 페이지마다 크기가 같지 않다.
        scale = entry["uv_scale"]
        bias = entry["uv_bias"]
        expected = (width / page_width, height / page_height)
        if abs(scale[0] - expected[0]) > 1e-9 or abs(scale[1] - expected[1]) > 1e-9:
            raise AtlasContractError(f"{name} UV scale disagrees with its rect")
        if abs(bias[0] - x / page_width) > 1e-9 \
                or abs(bias[1] - y / page_height) > 1e-9:
            raise AtlasContractError(f"{name} UV bias disagrees with its rect")

    for page, rects in occupied.items():
        for first in range(len(rects)):
            name_a, ax, ay, aw, ah = rects[first]
            for second in range(first + 1, len(rects)):
                name_b, bx, by, bw, bh = rects[second]
                # 거터끼리도 겹치면 안 된다. 한 항목의 번짐이 다른 항목의 픽셀 안에 떨어지면 안 된다.
                if (ax - GUTTER < bx + bw + GUTTER
                        and bx - GUTTER < ax + aw + GUTTER
                        and ay - GUTTER < by + bh + GUTTER
                        and by - GUTTER < ay + ah + GUTTER):
                    raise AtlasContractError(
                        f"{name_a} and {name_b} overlap on page {page}"
                    )


def atlas_uv_transform(manifest: dict, stem: str):
    """(scale_u, scale_v, bias_u, bias_v) for one texture, or None."""
    entry = (manifest.get("entries") or {}).get(stem)
    if entry is None:
        return None
    scale = entry["uv_scale"]
    bias = entry["uv_bias"]
    return (scale[0], scale[1], bias[0], bias[1])
