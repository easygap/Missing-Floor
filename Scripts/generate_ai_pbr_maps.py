"""Generate conservative PBR companion maps from the approved AI material scans.

This is an offline source-art step.  It deliberately keeps the generated bitmap as
BaseColor and derives only low-amplitude surface information from it; hero geometry,
silhouette, collision, and shadows remain the responsibility of the 3D mesh.
"""

from __future__ import annotations

import argparse
import math
from dataclasses import dataclass
from pathlib import Path

from PIL import Image, ImageFilter, ImageOps, ImageStat


@dataclass(frozen=True)
class SurfaceSpec:
    stem: str
    roughness: float
    roughness_min: float
    roughness_max: float
    normal_strength: float
    rough_detail: float = 0.22
    ao_depth: float = 1.35
    wetness: float = 0.0


SURFACES = (
    # ImageGen은 고르게 조명된 BaseColor 스캔만 제공한다. 보수적인 짝 맵 덕분에 엠보스 종이가 움직이는 실용 조명 아래에서 읽히고, 작은 꽃무늬가
    # 반짝이는 지오메트리가 되지 않는다.
    SurfaceSpec(
        "T_ApartmentWallpaperV2", 0.86, 0.72, 0.94, 0.32,
        rough_detail=0.12, ao_depth=0.62),
    # 외벽 시멘트 렌더링은 일부러 무광이다. 생성된 스캔은 색만 담당하고, 이 보수적인 기복 덕분에 빗자국이 깊은 홈이 되지 않으며 움직이는 골목 실용 조명
    # 아래에서도 안정적이다.
    SurfaceSpec(
        "T_KoreanVillaStucco", 0.88, 0.76, 0.96, 0.44,
        rough_detail=0.10, ao_depth=0.66),
    # 무코팅 크라프트지는 확산 반사가 강하다. 상자가 조각처럼 보이지 않는
    # 범위에서 손전등에 세로 골과 섬유 결이 드러나도록 조정한다.
    SurfaceSpec(
        "T_MovingBoxCardboard", 0.87, 0.74, 0.95, 0.34,
        rough_detail=0.12, ao_depth=0.54),
    # 깨끗한·축축한·접힌·낡은 종이가 중립적인 섬유 반응 하나를 공유한다. 컬러 맵은 개별 얼룩과 구김을 유지하고, 이 짝 세트는 서브밀리미터 섬유 기복, 거칠기
    # 변화, 얕은 오클루전만 준다. 높이 소스에 글자를 넣지 않는 게 실행 중에 그리는 한글 감열 영수증에 중요하다.
    SurfaceSpec(
        "T_PaperClean_V2", 0.84, 0.72, 0.93, 0.24,
        rough_detail=0.10, ao_depth=0.48),
    SurfaceSpec("T_AlleyCatTabby", 0.83, 0.68, 0.94, 0.34, rough_detail=0.14),
    SurfaceSpec("T_P3CabinetPaintedSteel", 0.64, 0.48, 0.78, 0.58, wetness=0.42),
    SurfaceSpec("T_CarrierBagFilm", 0.29, 0.18, 0.46, 0.24, rough_detail=0.12),
    # 마른 석고는 5층 셸과 위층 사람 메시가 공유한다. 아주 확산적으로 유지한다. 손전등이 N/A로 가루와 균열을 드러내야지 몸을 광택 돌로 만들면 안 된다.
    SurfaceSpec(
        "T_MissingFloorDryPlaster", 0.91, 0.78, 0.97, 0.62,
        rough_detail=0.10, ao_depth=0.86),
    # 위층 사람 정면 카드도 붙여 놓은 언릿 사진이 아니라 조명을 받는 표면이다. 보수적인 기복으로 손전등이 잠옷 주름과 석고 결을 잡되, 초상에 완전한 기하학적
    # 깊이가 있는 척하지는 않는다.
    SurfaceSpec(
        "T_SpriteListenerFront", 0.86, 0.72, 0.96, 0.38,
        rough_detail=0.12, ao_depth=0.58),
    # 이동 동작 네 단계는 절제된 같은 반응을 공유한다. 파라미터를 똑같이 두어, 실행 중에 프레임이 넘어갈 때 거칠기나 노멀 강도가 눈에 띄게 깜빡이지 않게
    # 한다.
    SurfaceSpec(
        "T_SpriteListenerCrawl0", 0.86, 0.72, 0.96, 0.38,
        rough_detail=0.12, ao_depth=0.58),
    SurfaceSpec(
        "T_SpriteListenerCrawl1", 0.86, 0.72, 0.96, 0.38,
        rough_detail=0.12, ao_depth=0.58),
    SurfaceSpec(
        "T_SpriteListenerCrawl2", 0.86, 0.72, 0.96, 0.38,
        rough_detail=0.12, ao_depth=0.58),
    SurfaceSpec(
        "T_SpriteListenerCrawl3", 0.86, 0.72, 0.96, 0.38,
        rough_detail=0.12, ao_depth=0.58),
    SurfaceSpec(
        "T_SpriteFinalCavity", 0.90, 0.76, 0.97, 0.42,
        rough_detail=0.10, ao_depth=0.72),
    SurfaceSpec(
        "T_SpriteMokFinalUpper", 0.84, 0.68, 0.94, 0.36,
        rough_detail=0.10, ao_depth=0.54),
    # 도장한 강철 계단 디딤판. 다이아몬드 무늬는 실제 3 mm 기복이지만 여기 메시는 어느 것도 그걸 가질 수 없다. 계단이 스케일한 상자이기 때문이고, 그래서
    # 노멀만이 그것이 존재할 유일한 자리다.
    #
    # v2가 v1을 대체하면서 강도를 0.88에서 0.62로 낮췄다. 후퇴가 아니다. 0.88은 stddev 3.5인 스캔을 떠받치고 있었고 v2는 19.6으로
    # 오니, 같은 설정이면 이제 판이 골판지처럼 엠보스된다. 0.62는 비슷한 대비를 가진 마른 석고와 같다.
    #
    # 거칠기는 일부러 콘크리트 계열보다 낮게 둔다. 강철 위의 알키드 도장도 유전체라서 metallic은 0이지만, 흙손질한 콘크리트와는 다르게 손전등을 받는다.
    # 그 차이가 핵심이다. README 규칙 2는 플레이어에게 얼마나 시끄러운지로 바닥을 고르라고 하는데, 지금까지는 금속 계단과 콘크리트 복도가 같은 그림이었다.
    SurfaceSpec(
        "T_MissingFloorSteelStair", 0.68, 0.52, 0.86, 0.62,
        rough_detail=0.14, ao_depth=0.90),
    # 403호 욕실 벽은 유약 타일이라 번들거리고, 줄눈만 거칠게 파인다. 바닥은 미끄럼
    # 방지 타일이라 무광이다. 손전등에 벽과 바닥이 다르게 비쳐야 한다.
    SurfaceSpec(
        "T_BathroomWallTile", 0.14, 0.06, 0.62, 0.30,
        rough_detail=0.30, ao_depth=0.70),
    SurfaceSpec(
        "T_BathroomFloorTile", 0.74, 0.60, 0.88, 0.40,
        rough_detail=0.12, ao_depth=0.80),
    # 옥상 우레탄 방수막. 두껍고 고무 같은 코팅: 확산적이지만 콘크리트만큼 죽어 있지는 않고, 롤러 이음은 파낸 기복이 아니라 부드러운 두께 변화라 노멀을
    # 완만하게 둔다.
    SurfaceSpec(
        "T_RooftopWaterproofing", 0.82, 0.70, 0.92, 0.45,
        rough_detail=0.14, ao_depth=0.70),
    # 문짝 분체 도장. 여기서는 평평한 게 맞다. 오렌지 필은 서브밀리미터 굴곡이고, 기복을 더 주면 관리된 문이 부식된 문처럼 보인다. metallic은 0으로
    # 둔다. 빛이 닿는 건 도료다.
    # rough_detail은 이렇게 평평한 표면치고 높은데, 높아야 한다. 0.10일 때 거칠기 맵이 사실상 상수로 나와 아트 계약에서 걸렸다. 거칠기가 균일한
    # 문은 움직이는 손전등 아래에서 플라스틱처럼 보이고, 그것은 ASSET_STYLE이 아예 금지한다. 사실로도 틀리다.
    # 분체 도장은 오렌지 필 골에 먼지가 쌓이고 손이 닿는 곳은 닳아서 광택이 난다. 색이 같아도 광택은 실제로 달라진다.
    SurfaceSpec(
        "T_UnitDoorPaintedSteel", 0.74, 0.62, 0.86, 0.30,
        rough_detail=0.26, ao_depth=0.50),
    # 덧댄 것과 관리실 안쪽 방의 은폐 재료(2026-10-13). 계란판 방음재는 봉우리와 골이
    # 실제로 깊어서 노멀을 세게 두고 골에 먼지가 앉는다. 방수막은 아스팔트라 반쯤
    # 번들거리고 주름만 얕게 솟는다. 아연도금 철골은 반짝이는 결정 무늬와 긁힌 자리가
    # 거칠기로 갈린다. 금속성은 재질 쪽에서 준다.
    SurfaceSpec(
        "T_LiningFoam", 0.90, 0.80, 0.97, 0.85,
        rough_detail=0.10, ao_depth=1.60),
    SurfaceSpec(
        "T_LiningMembrane", 0.52, 0.38, 0.72, 0.38,
        rough_detail=0.24, ao_depth=0.70),
    SurfaceSpec(
        "T_LiningSteel", 0.42, 0.28, 0.66, 0.22,
        rough_detail=0.30, ao_depth=0.45),
    # 관리실 안쪽 방(2026-10-13). 도장 철판은 반쯤 번들거리고 녹 자리만 거칠다. PP 마대와
    # 캔버스·담요는 무광이고 짜임이 얕게 솟는다. 합판은 손때 자리가 조금 매끈하다.
    SurfaceSpec(
        "T_CabinetPaintGrey", 0.48, 0.34, 0.72, 0.20,
        rough_detail=0.28, ao_depth=0.40),
    SurfaceSpec(
        "T_WovenSack", 0.80, 0.68, 0.92, 0.55,
        rough_detail=0.12, ao_depth=0.90),
    SurfaceSpec(
        "T_BlanketFloral", 0.92, 0.84, 0.98, 0.30,
        rough_detail=0.08, ao_depth=0.55),
    SurfaceSpec(
        "T_CotCanvas", 0.86, 0.74, 0.95, 0.35,
        rough_detail=0.10, ao_depth=0.60),
    SurfaceSpec(
        "T_WorkbenchPlywood", 0.70, 0.55, 0.84, 0.28,
        rough_detail=0.22, ao_depth=0.55),
)


def _clamp(value: float, low: float = 0.0, high: float = 1.0) -> float:
    return min(high, max(low, value))


def _save_l(path: Path, values: bytearray, size: tuple[int, int]) -> None:
    Image.frombytes("L", size, bytes(values)).save(path, optimize=True)


def _generate(spec: SurfaceSpec, source_root: Path, force: bool) -> list[Path]:
    base_path = source_root / f"{spec.stem}_D.png"
    if not base_path.exists():
        raise FileNotFoundError(f"BaseColor source is missing: {base_path}")

    outputs = {
        "N": source_root / f"{spec.stem}_N.png",
        "R": source_root / f"{spec.stem}_R.png",
        "A": source_root / f"{spec.stem}_A.png",
    }
    if spec.wetness > 0.0:
        outputs["W"] = source_root / f"{spec.stem}_W.png"

    if not force and all(path.exists() and path.stat().st_mtime >= base_path.stat().st_mtime for path in outputs.values()):
        print(f"[PBR] up-to-date: {spec.stem}")
        return list(outputs.values())

    base = Image.open(base_path).convert("RGB")
    gray = base.convert("L")
    width, height = gray.size
    pixels = gray.tobytes()
    local_blur = gray.filter(ImageFilter.GaussianBlur(radius=3.0)).tobytes()
    broad_blur = gray.filter(ImageFilter.GaussianBlur(radius=18.0)).tobytes()
    mean_luma = ImageStat.Stat(gray).mean[0]

    normal = bytearray(width * height * 3)
    roughness = bytearray(width * height)
    occlusion = bytearray(width * height)
    wetness = bytearray(width * height) if spec.wetness > 0.0 else None

    for y in range(height):
        y_up = (y - 1) % height
        y_down = (y + 1) % height
        row = y * width
        up_row = y_up * width
        down_row = y_down * width
        for x in range(width):
            x_left = (x - 1) % width
            x_right = (x + 1) % width
            index = row + x
            value = pixels[index]

            dx = (pixels[row + x_right] - pixels[row + x_left]) / 255.0
            dy = (pixels[down_row + x] - pixels[up_row + x]) / 255.0
            nx = -dx * spec.normal_strength
            ny = -dy * spec.normal_strength
            inv_length = 1.0 / math.sqrt(nx * nx + ny * ny + 1.0)
            n_index = index * 3
            normal[n_index] = round((nx * inv_length * 0.5 + 0.5) * 255.0)
            normal[n_index + 1] = round((ny * inv_length * 0.5 + 0.5) * 255.0)
            normal[n_index + 2] = round((inv_length * 0.5 + 0.5) * 255.0)

            local_delta = (local_blur[index] - value) / 255.0
            micro_detail = abs(local_delta)
            tonal_bias = (127.5 - value) / 255.0
            rough = spec.roughness + micro_detail * spec.rough_detail + tonal_bias * 0.08
            roughness[index] = round(_clamp(rough, spec.roughness_min, spec.roughness_max) * 255.0)

            cavity = max(0.0, local_delta)
            ao = _clamp(1.0 - cavity * spec.ao_depth, 0.58, 1.0)
            occlusion[index] = round(ao * 255.0)

            if wetness is not None:
                # 젖음은 일부러 저주파로 둔다. 가는 직조/녹 알갱이는 N/R에 속하고, 반짝이는 젖은 점이 되면 안 된다.
                local_value = local_blur[index]
                broad_cavity = max(0.0, (broad_blur[index] - local_value) / 72.0)
                low_tone = max(0.0, (mean_luma - local_value) / 255.0)
                wet = _clamp(broad_cavity * 0.82 + low_tone * 0.38 - 0.035)
                wetness[index] = round(wet * 255.0)

    Image.frombytes("RGB", (width, height), bytes(normal)).save(outputs["N"], optimize=True)
    _save_l(outputs["R"], roughness, (width, height))
    _save_l(outputs["A"], occlusion, (width, height))
    if wetness is not None:
        wet_image = Image.frombytes("L", (width, height), bytes(wetness)).filter(ImageFilter.GaussianBlur(radius=8.0))
        wet_image = ImageOps.autocontrast(wet_image, cutoff=(4.0, 1.0))
        wet_image = wet_image.point(lambda value: round(value * spec.wetness))
        wet_image.save(outputs["W"], optimize=True)

    print(f"[PBR] generated: {spec.stem} ({width}x{height}, maps={','.join(outputs)})")
    return list(outputs.values())


def main() -> int:
    parser = argparse.ArgumentParser(description="Build PBR companion maps for AI material scans")
    parser.add_argument("--source-root", type=Path, default=Path(__file__).resolve().parents[1] / "Content" / "SourceArt")
    parser.add_argument("--only", action="append", default=[], help="Surface stem to generate (repeatable)")
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()

    selected = [spec for spec in SURFACES if not args.only or spec.stem in args.only]
    unknown = sorted(set(args.only) - {spec.stem for spec in SURFACES})
    if unknown:
        parser.error(f"Unknown surface stem(s): {', '.join(unknown)}")

    generated: list[Path] = []
    for spec in selected:
        generated.extend(_generate(spec, args.source_root.resolve(), args.force))
    print(f"[PBR] ready: surfaces={len(selected)}, maps={len(generated)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
