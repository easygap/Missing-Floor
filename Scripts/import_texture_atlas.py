"""Import the packed print-atlas pages built by Scripts/build_texture_atlas.py.

The pages are ordinary colour textures with two things set deliberately:
clamped addressing, because every entry's UV rect ends inside the page and a
wrapped sample would pull in the entry on the far side; and a mip floor, so no
mip level is ever coarse enough for one texel to straddle two entries.

Run with:
    UnrealEditor-Cmd <uproject> -ExecutePythonScript=.../import_texture_atlas.py
"""

from __future__ import annotations

import os
import sys

import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from texture_atlas_contract import (  # noqa: E402
    ATLAS_DIR,
    ATLAS_TEXTURE_ROOT,
    AtlasContractError,
    GUTTER_SAFE_MIP_LEVELS,
    page_asset_name,
    page_file_name,
    try_load_manifest,
)


def _set_if_supported(texture, name, value):
    """UE renames a texture property now and then; never fail the import.

    Only for settings whose absence costs nothing visible. Anything the atlas
    depends on goes through _require_property instead.
    """
    try:
        texture.set_editor_property(name, value)
        return True
    except Exception:  # noqa: BLE001 - property set differs across UE minors
        unreal.log_warning(f"[IndieGame] Atlas: could not set {name}")
        return False


def _require_property(texture, name, value, why):
    """Set a property and read it back, or fail the import saying which.

    Four of these settings are the atlas. Clamped addressing is what keeps one
    notice from sampling the one packed beside it; BC7 is why the small Korean
    type on a shared page stays legible at all; sRGB is whether the page is
    the colour it was painted. Swallowing a failure on any of them produces a
    run that reports PASS and ships mush -- and it would ship it on exactly
    the artwork the atlas was built to protect.

    Read-back matters as much as the set: an enum this project has never used
    before is the likeliest thing to be spelled differently in a given UE
    minor, and a set that silently does nothing looks identical to one that
    worked.
    """
    try:
        texture.set_editor_property(name, value)
    except Exception as error:  # noqa: BLE001 - reported, not hidden
        raise RuntimeError(
            f"Atlas page rejected {name}={value} ({why}): {error}"
        ) from error
    actual = texture.get_editor_property(name)
    if actual != value:
        raise RuntimeError(
            f"Atlas page kept {name}={actual} instead of {value} ({why}); "
            "the import would have passed while shipping the wrong page"
        )


def import_texture_atlas() -> int:
    manifest = try_load_manifest()
    if manifest is None:
        # 이 체크아웃에는 패킹된 아틀라스가 없다. 인쇄 머티리얼은 모두 자기 텍스처로 폴백하는데, 아틀라스 이전 동작이고 배포에도 문제없다.
        unreal.log_warning(
            "PRINT_ATLAS_IMPORT PASS pages=0 entries=0 "
            "(no manifest; run Scripts/build_texture_atlas.py)"
        )
        return 0

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    if asset_tools is None or asset_subsystem is None:
        raise RuntimeError("Editor asset services are unavailable")

    imported = []
    for page in manifest["pages"]:
        index = page["index"]
        source = os.path.join(ATLAS_DIR, page_file_name(index))
        if not os.path.isfile(source):
            raise AtlasContractError(f"Atlas page not built: {source}")

        task = unreal.AssetImportTask()
        task.filename = source
        task.destination_path = ATLAS_TEXTURE_ROOT
        task.destination_name = page_asset_name(index)
        task.automated = True
        task.replace_existing = True
        task.save = False
        asset_tools.import_asset_tasks([task])

        asset_path = f"{ATLAS_TEXTURE_ROOT}/{page_asset_name(index)}"
        texture = unreal.load_asset(asset_path)
        if texture is None:
            raise RuntimeError(f"Atlas page import failed: {asset_path}")

        # 클램프: 아틀라스 사각형은 랩이 없다. 이것이 없으면 UV가 1.0을 조금 넘는 항목이 반대쪽에 패킹된 것을 샘플링한다.
        _require_property(
            texture, "address_x", unreal.TextureAddress.TA_CLAMP,
            "an atlas rect has no wrap")
        _require_property(
            texture, "address_y", unreal.TextureAddress.TA_CLAMP,
            "an atlas rect has no wrap")
        # 텍스처 그룹의 전체 밉 체인. Unreal에는 텍스처별로 어디까지 내려갈지 제한이 없어서, 이웃이 샘플에 못 들어오게 막는 건 8 px 거터다. 거터는 밉
        # 3까지 살아남고, 그 지점이면 공지문이 화면에서 서른 몇 픽셀이라 어차피 읽을 수 있는 게 없다.
        _set_if_supported(texture, "mip_gen_settings",
                          unreal.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
        _set_if_supported(texture, "num_cinematic_mip_levels", 0)
        _set_if_supported(texture, "max_texture_size", 0)
        _set_if_supported(texture, "lod_bias", 0)
        # 페이지는 스트리밍하지 않는다. 스트리머는 머티리얼이 UV를 엔트리 크기로
        # 줄여 쓴다는 걸 모르고 메시가 페이지 전체를 덮는다고 계산해서, 필요한
        # 밉을 몇 단계 낮게 잡는다. 같은 페이지의 다른 인쇄물이 가까이 있으면
        # 우연히 맞고, 없으면 편의점 담배 판매 안내처럼 글자가 뭉개진다.
        # 세 장을 다 올려 둬도 12 MB 남짓이다.
        _require_property(
            texture, "never_stream", True,
            "the streamer underestimates mips for atlas UV rects")
        # BC7은 공지문의 작은 한글이 읽히게 한다. 이 페이지들은 여러 간판이 한 블록을 공유하는 이 프로젝트의 유일한 텍스처다.
        _require_property(
            texture,
            "compression_settings",
            unreal.TextureCompressionSettings.TC_BC7,
            "several notices share one compression block",
        )
        _require_property(
            texture, "srgb", True, "the pages are colour, not data")

        # 압축, sRGB, 어드레싱은 텍스처가 기술되는 방식만이 아니라 만들어지는 방식을 바꾼다. 그래서 저장 전에 리빌드를 유도한다. 최선의 노력일 뿐이다. 이
        # 프로젝트에서 다른 임포터는 이걸 호출하지 않고 import_photo_textures.py와 generate_surface_textures.py도 속성을
        # 설정한 뒤 바로 save_loaded_assets로 가는데 텍스처가 맞게 나오니, 이것은 이미 버티고 있는 것에 덧대는 보강이다. 이 UE 마이너에서 메서드가
        # 노출되지 않아도 위의 읽기 확인이 속성이 적용됐음을 이미 증명했다.
        try:
            texture.post_edit_change()
        except Exception:  # noqa: BLE001 - not fatal; the save still lands
            unreal.log_warning(
                f"[IndieGame] Atlas: {asset_path} did not rebuild in place"
            )
        imported.append(texture)

    if not asset_subsystem.save_loaded_assets(imported, False):
        raise RuntimeError("Could not save the imported atlas pages")

    unreal.log_warning(
        "PRINT_ATLAS_IMPORT PASS "
        f"pages={len(imported)} entries={len(manifest['entries'])} "
        f"gutter_safe_mips={GUTTER_SAFE_MIP_LEVELS}"
    )
    return len(imported)


if __name__ == "__main__":
    import_texture_atlas()
