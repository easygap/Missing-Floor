"""Answer one question without running a cook: what actually ships?

The cooker does not walk C++. It starts from the directories in
``DirectoriesToAlwaysCook``, the Asset Manager's primary-asset rules and the
maps, then follows the *serialized* references inside those packages. A
texture that only ever appears as a string literal in
``LoadObject<UTexture2D>(nullptr, TEXT("/Game/..."))`` is invisible to it: the
editor finds the asset because the whole project is on disk, and the packaged
build gets a null pointer.

That failure is silent in exactly the wrong way -- the HUD keeps drawing, just
without the picture -- and it only appears in a packaged build, which is the
one build nobody runs while iterating. So it gets a static check instead.

The same walk answers the atlas question. Moving a print texture onto a shared
atlas page is only a saving if the individual texture then stops being cooked,
and it stops being cooked only when the last material that sampled it has been
rebuilt to read the page. Before that rebuild all of them still ship, and the
atlas is pure cost.

The Asset Manager's rules are *parsed*, not pattern-matched. They are the only
per-asset cook rule Unreal offers, so they are the only thing holding an asset
that nothing serialized references -- and a rule Unreal cannot read is a log
line nobody reads and a blank draw in the pak. Every way one can look right
and hold nothing is checked: a field name that is not a field, a CookRule that
is not one of the enum values, a `Package.Object` path whose halves disagree,
an asset that is not in the tree, an AssetBaseClass the named assets are not.
``--explain-rules`` then re-runs reachability with the rules removed and says,
one asset at a time, whether the rule is what keeps it.

``--simulate-rebuild`` answers the atlas half the same way, before the editor
has run. The rebuild changes exactly one edge per material -- the diffuse
sample moves from the texture to the page -- so the simulation makes that edit
to the graph and re-runs reachability. What matters in the output is not that
the textures leave; it is what else does, and what refuses to. A mesh slot
naming a texture directly, a cook rule covering one, a ``T_Photo_`` twin the
material samples instead, a pre-atlas sampler that survived an in-place
update, or a package reachable only through a texture: each is a page paid for
and nothing saved, or a shipping bug the atlas caused.

``--simulate-targeted`` narrows that to the passes that update in place, read
out of the builder's own source, and runs each one both ways. What the pair
proves is not that the retirement works -- no static check can watch Unreal
set a property -- but that it is load-bearing: with it every texture the pass
touches leaves the cook, without it every one stays. A "retired: STAYS" is the
useful failure, because it means something *other* than the pass is holding
the texture.

Two things this deliberately does not do:

* It does not parse Unreal's package format. It scans each package for
  ``/Game/...`` strings, which over-approximates the reference set: some hits
  are property values or thumbnail metadata rather than imports. The bias is
  the safe one. Anything reported as unreachable really is unreachable, and
  the atlas report can only ever under-state the saving.
* It does not know what a cook actually did. It reads the same config the
  cooker reads and follows the same graph, which is enough to catch a
  reference that was never there -- not enough to catch one the cooker
  dropped for its own reasons.

A checkout that did not fetch its LFS content has holes in that graph, and a
hole makes both answers unsound: an asset can look unreachable only because
the package naming it could not be opened. That case skips with a reason
rather than failing or passing.

Run with:
    python Scripts/check_cook_references.py             # report
    python Scripts/check_cook_references.py --check     # exit 1 on findings
    python Scripts/check_cook_references.py --check \\
        --require-atlas-dropped   # after the editor rebuilt the materials
    python Scripts/check_cook_references.py --explain-rules
    python Scripts/check_cook_references.py --simulate-rebuild
    python Scripts/check_cook_references.py --simulate-targeted
    python Scripts/check_cook_references.py --self-test
    python Scripts/check_cook_references.py --json
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import material_passes  # noqa: E402
import texture_atlas_contract  # noqa: E402
import ue_config  # noqa: E402
from texture_atlas_contract import (  # noqa: E402
    ATLAS_EXCLUSIONS,
    ATLAS_TEXTURE_ROOT,
    PRINT_ATLAS_ENTRIES,
    PROJECT_ROOT,
)

PACKAGE_SUFFIXES = (".uasset", ".umap")
CODE_SUFFIXES = (".cpp", ".h")

# `/Game/A/B`와 `/Game/A/B.B`가 둘 다 나온다. 오브젝트 접미사를 떼서 모든 참조를 패키지 경로로 비교한다.
GAME_PATH = re.compile(rb"/Game/[A-Za-z0-9_/]+(?:\.[A-Za-z0-9_]+)?")
GAME_PATH_TEXT = re.compile(r"/Game/[A-Za-z0-9_/]+(?:\.[A-Za-z0-9_]+)?")
# 인접한 문자열 리터럴 둘은 하나의 문자열이다. 소스의 긴 경로는 컬럼 제한 때문에 여러 줄로 쪼개 놓는데, 쓰인 그대로 읽으면 경로 반쪽만 찾는다.
LITERAL_JOIN = re.compile(r'"\s*"')

# `UMaterialInterface* CarbonMaterial = LoadObject<UMaterialInterface>(` — 경로를 로드해 담은 포인터를
# 찾아서, 그 포인터에 null 검사가 있는지 볼 수 있게 한다.
ASSIGNED_LOAD = re.compile(
    r"\*\s*(?P<name>[A-Za-z_]\w*)\s*=\s*(?:\w+::)?"
    r"(?:Load\w*|FindObject\w*|StaticLoad\w*)\s*[<(]",
)
# 이 프로젝트의 컬럼 제한이 만드는 두 줄짜리 호출과, 로드와 폴백 사이의 주석까지 들어올 만큼은 넓다. 뒤에 나오는 상관없는 포인터의 null 검사를 잡을
# 만큼 넓지는 않다.
GUARD_LOOKBEHIND = 400
GUARD_LOOKAHEAD = 700

LFS_POINTER_MAGIC = b"version https://git-lfs"

ALWAYS_COOK_DIRECTORY = re.compile(
    r"^\+?DirectoriesToAlwaysCook\s*=\s*\(Path\s*=\s*\"([^\"]+)\"\)",
    re.MULTILINE,
)
NEVER_COOK_DIRECTORY = re.compile(
    r"^\+?DirectoriesToNeverCook\s*=\s*\(Path\s*=\s*\"([^\"]+)\"\)",
    re.MULTILINE,
)
PRIMARY_ASSET_SETTING = "PrimaryAssetTypesToScan"
DETERMINE_ID_SETTING = "bShouldManagerDetermineTypeAndName"
# 스스로 PrimaryAssetId를 내는 클래스. 나머지(Texture2D 등)는 Asset Manager가 ID를
# 정해 줘야 쿠크가 규칙으로 등록한 ID와 객체의 ID를 맞춰 본다.
NATIVE_PRIMARY_CLASSES = {
    "/Script/Engine.PrimaryDataAsset",
    "/Script/Engine.PrimaryAssetLabel",
    "/Script/Engine.World",
}

# Unreal이 선언한 FPrimaryAssetTypeInfo와 FPrimaryAssetRules의 필드. 규칙에 적힌 필드가 전부 실제로 존재해야 믿을 수
# 있다. Unreal은 매핑하지 못하는 키를 건너뛰고 로그만 남기므로, 철자가 틀린 키는 아무것도 잡지 않는 규칙이 되고 그 사실을 아무도 안 보는 곳에
# 알린다.
PRIMARY_ASSET_TYPE_FIELDS = frozenset({
    "PrimaryAssetType", "AssetBaseClass", "bHasBlueprintClasses",
    "bIsEditorOnly", "Directories", "SpecificAssets", "Rules",
})
PRIMARY_ASSET_RULE_FIELDS = frozenset({
    "Priority", "ChunkId", "bApplyRecursively", "CookRule", "bIsEditorOnly",
})
COOK_RULES = frozenset({
    "Unknown", "NeverCook", "ProductionNeverCook",
    "DevelopmentAlwaysProductionNeverCook", "DevelopmentAlwaysCook",
    "AlwaysCook",
})
# `/Game/Path/Asset.Object`. 점 뒤는 Unreal이 패키지 안의 오브젝트로 해석한다. 최상위 에셋이면 두 쪽이 같은 이름이라서, 다르면
# 아무것도 가리키지 못한다.
SOFT_OBJECT_PATH = re.compile(
    r"^(/Game/[A-Za-z0-9_/]+?/([A-Za-z0-9_]+))\.([A-Za-z0-9_]+)$")

# create_textured_materials.py가 쓰는 위치. 재빌드는 여기서만 참조를 다시 쓴다.
MATERIAL_ROOT = "/Game/Prototype/Materials"


class CookAudit:
    """The cook's reachable set, and everything that disagrees with it."""

    def __init__(self, project_root: str = PROJECT_ROOT):
        self.project_root = project_root
        self.content_dir = os.path.join(project_root, "Content")
        self.source_dir = os.path.join(project_root, "Source")
        self.game_config = os.path.join(project_root, "Config", "DefaultGame.ini")
        self.engine_config = os.path.join(
            project_root, "Config", "DefaultEngine.ini")
        self.atlas_manifest = os.path.join(
            project_root, "Content", "SourceArt", "Atlas", "print_atlas.json")
        self.always_cook: list[str] = []
        self.never_cook: list[str] = []
        self.always_cook_assets: set[str] = set()
        self.primary_asset_rules: list[PrimaryAssetRule] = []
        self.packages: dict[str, str] = {}      # package path -> file path
        self.unreadable: set[str] = set()       # LFS pointers, not fetched
        self.references: dict[str, set[str]] = {}
        self.roots: set[str] = set()
        self.cooked: set[str] = set()
        self.code_paths: dict[str, list[str]] = {}  # package path -> sites
        # 로드 지점 전부가 결과를 null 검사하는 경로. 트리에 없는 경로가 있을 때, 코드가 로드됐다고 가정하면 결함이고 폴백이 있으면 의도된 결정이다. 이걸
        # 구분하지 않으면 둘을 같게 취급해서 진짜 결함이 의도된 것들 사이에 묻힌다.
        self.guarded_code_paths: set[str] = set()


def _package_path(audit: CookAudit, file_path: str) -> str:
    relative = os.path.relpath(file_path, audit.content_dir).replace(os.sep, "/")
    return "/Game/" + os.path.splitext(relative)[0]


def _read_config(path: str) -> str:
    if not os.path.isfile(path):
        return ""
    with open(path, "r", encoding="utf-8-sig") as handle:
        return handle.read()


class PrimaryAssetRule:
    """One parsed `+PrimaryAssetTypesToScan=` line, and what is wrong with it."""

    def __init__(self, line: int, text: str, source: str = ""):
        self.line = line
        self.text = text
        self.source = source
        self.name = "?"
        self.base_class = ""
        self.cook_rule = ""
        self.fields: dict = {}
        self.directories: list[str] = []
        self.assets: list[str] = []          # full `/Game/Pkg.Object` paths
        self.packages: list[str] = []        # just `/Game/Pkg`
        self.problems: list[str] = []

    @property
    def always_cook(self) -> bool:
        return self.cook_rule == "AlwaysCook"


def _validate_rule_fields(rule: PrimaryAssetRule, fields: dict) -> None:
    unknown = sorted(set(fields) - PRIMARY_ASSET_TYPE_FIELDS)
    if unknown:
        rule.problems.append(
            "FPrimaryAssetTypeInfo has no field(s) " + ", ".join(unknown)
            + "; Unreal drops what it cannot map"
        )
    for required in ("PrimaryAssetType", "AssetBaseClass", "Rules"):
        if required not in fields:
            rule.problems.append(f"the rule names no {required}")

    nested = fields.get("Rules")
    if not isinstance(nested, dict):
        rule.problems.append("Rules is not a struct")
        return
    unknown = sorted(set(nested) - PRIMARY_ASSET_RULE_FIELDS)
    if unknown:
        rule.problems.append(
            "FPrimaryAssetRules has no field(s) " + ", ".join(unknown))
    rule.cook_rule = str(nested.get("CookRule", ""))
    if rule.cook_rule not in COOK_RULES:
        rule.problems.append(
            f"CookRule {rule.cook_rule!r} is not an EPrimaryAssetCookRule "
            "value")
    for numeric in ("Priority", "ChunkId"):
        if numeric in nested:
            try:
                ue_config.as_int(nested[numeric])
            except ue_config.ConfigSyntaxError as error:
                rule.problems.append(f"Rules.{numeric}: {error}")
    for flag in ("bApplyRecursively", "bIsEditorOnly"):
        if flag in nested:
            try:
                ue_config.as_bool(nested[flag])
            except ue_config.ConfigSyntaxError as error:
                rule.problems.append(f"Rules.{flag}: {error}")


def _validate_rule_assets(audit: CookAudit, rule: PrimaryAssetRule) -> None:
    """Every named asset resolves, and is of the class the rule scans for.

    The Asset Manager only registers an asset that is a subclass of
    AssetBaseClass. A path that resolves to nothing, or to the wrong class,
    leaves the rule holding nothing at all -- which looks exactly like a rule
    that works until the pak is opened.
    """
    expected_class = rule.base_class.rsplit(".", 1)[-1]
    for path in rule.assets:
        match = SOFT_OBJECT_PATH.match(path)
        if match is None:
            rule.problems.append(f"{path} is not a /Game/Package.Object path")
            continue
        package, asset_name, object_name = match.groups()
        if object_name != asset_name:
            rule.problems.append(
                f"{path} names object {object_name} inside package "
                f"{asset_name}; a top-level asset has one name"
            )
            continue
        file_path = audit.packages.get(package)
        if file_path is None:
            rule.problems.append(f"{path} is not in the tree")
            continue
        if package in audit.unreadable:
            continue  # cannot check the class of a package we cannot open
        if expected_class:
            with open(file_path, "rb") as handle:
                blob = handle.read()
            if expected_class.encode("ascii") not in blob:
                rule.problems.append(
                    f"{path} does not look like a {expected_class}; the rule "
                    "would register nothing for it"
                )


def _read_primary_asset_rules(audit: CookAudit) -> None:
    """Parse the Asset Manager rules instead of pattern-matching them."""
    # UAssetManagerSettings는 config=Game이다. DefaultEngine.ini에 둔 규칙은 여기서는
    # 멀쩡히 읽히지만 언리얼은 읽지 않는다. 0.2.4까지 HUD 텍스처 8개가 그렇게 빠졌다.
    misplaced = _read_config(audit.engine_config)
    for line, body in ue_config.ini_entries(misplaced, PRIMARY_ASSET_SETTING):
        rule = PrimaryAssetRule(line, body, audit.engine_config)
        rule.problems.append(
            "Asset Manager 설정은 Game 설정이라 DefaultEngine.ini의 규칙은 "
            "언리얼이 읽지 않는다. DefaultGame.ini로 옮겨야 한다")
        audit.primary_asset_rules.append(rule)
    text = _read_config(audit.game_config)
    determine = [value for _, value in ue_config.ini_entries(text, DETERMINE_ID_SETTING)]
    determines_ids = bool(determine) and determine[-1].strip().lower() == "true"
    for line, body in ue_config.ini_entries(text, PRIMARY_ASSET_SETTING):
        rule = PrimaryAssetRule(line, body, audit.game_config)
        audit.primary_asset_rules.append(rule)
        try:
            fields = ue_config.parse_struct(body)
        except ue_config.ConfigSyntaxError as error:
            rule.problems.append(f"unparseable: {error}")
            continue

        rule.fields = fields
        rule.name = str(fields.get("PrimaryAssetType", "?"))
        rule.base_class = str(fields.get("AssetBaseClass", ""))
        _validate_rule_fields(rule, fields)
        if rule.base_class.strip('"') not in NATIVE_PRIMARY_CLASSES and not determines_ids:
            rule.problems.append(
                f"{rule.base_class}는 PrimaryAssetId를 스스로 내지 않는다. "
                f"{DETERMINE_ID_SETTING}=True가 없으면 쿠크가 ID 불일치로 멈춘다")

        try:
            for entry in ue_config.as_array(fields.get("Directories")):
                if not isinstance(entry, dict) or "Path" not in entry:
                    rule.problems.append(
                        "Directories takes FDirectoryPath structs, "
                        f"found {entry!r}")
                    continue
                rule.directories.append(str(entry["Path"]).rstrip("/"))
            rule.assets = [
                str(entry)
                for entry in ue_config.as_array(fields.get("SpecificAssets"))
            ]
        except ue_config.ConfigSyntaxError as error:
            rule.problems.append(str(error))
            continue

        _validate_rule_assets(audit, rule)
        rule.packages = [
            path.split(".")[0] for path in rule.assets
            if SOFT_OBJECT_PATH.match(path)
        ]
        if not rule.directories and not rule.packages:
            rule.problems.append("the rule names no directory and no asset")

    # 차분 검사: 프로젝트의 규칙은 한 가지 형태로 쓴다. 필드 집합이 다른 규칙과 다르면 보통 익스포트가 아니라 손으로 친 규칙이고, 그 차이가 실수다.
    shapes = [
        (rule, frozenset(rule.fields)) for rule in audit.primary_asset_rules
    ]
    counts: dict[frozenset, int] = {}
    for _rule, shape in shapes:
        if shape:
            counts[shape] = counts.get(shape, 0) + 1
    if len(counts) > 1:
        common = max(counts, key=lambda shape: counts[shape])
        for rule, shape in shapes:
            if shape and shape != common:
                rule.problems.append(
                    "field set differs from the other rules in this file: "
                    + ", ".join(sorted(shape ^ common))
                )


def _cook_directories(audit: CookAudit) -> None:
    game = _read_config(audit.game_config)
    audit.always_cook = [
        p.rstrip("/") for p in ALWAYS_COOK_DIRECTORY.findall(game)
    ]
    audit.never_cook = [
        p.rstrip("/") for p in NEVER_COOK_DIRECTORY.findall(game)
    ]

    # 에셋 매니저는 프라이머리 에셋을 자기 규칙으로 쿠크한다. 이 규칙은 패키징 설정에 한 번도 나오지 않는 디렉터리와 개별 에셋을 지정한다.
    # SpecificAssets는 Unreal이 제공하는 유일한 에셋 단위 쿠크 규칙이다. 직렬화된 참조가 없고 C++만 경로로 로드하는 에셋은 여기 이름이 있어야
    # 배포되고, 없으면 배포되지 않는다.
    _read_primary_asset_rules(audit)
    for rule in audit.primary_asset_rules:
        if not rule.always_cook:
            continue
        audit.always_cook.extend(rule.directories)
        audit.always_cook_assets.update(rule.packages)

    # 디렉터리당 한 항목, 설정에 나온 순서대로.
    audit.always_cook = list(dict.fromkeys(audit.always_cook))


def _collect_packages(audit: CookAudit) -> None:
    for directory, _subdirs, files in os.walk(audit.content_dir):
        for name in files:
            if not name.endswith(PACKAGE_SUFFIXES):
                continue
            file_path = os.path.join(directory, name)
            package = _package_path(audit, file_path)
            audit.packages[package] = file_path

            with open(file_path, "rb") as handle:
                blob = handle.read()
            if blob.startswith(LFS_POINTER_MAGIC):
                # 트리에는 있지만 바이트가 LFS에 있고 아직 받지 않았다. 여기서 나가는 참조는 읽을 수 없다.
                audit.unreadable.add(package)
                audit.references[package] = set()
                continue

            found = set()
            for match in GAME_PATH.finditer(blob):
                reference = match.group().decode("ascii").split(".")[0]
                if reference != package:
                    found.add(reference)
            audit.references[package] = found


def _is_under(package: str, directory: str) -> bool:
    return package == directory or package.startswith(directory + "/")


def blind_spots(audit: CookAudit) -> set[str]:
    """Cooked packages whose own references could not be read.

    An unfetched LFS pointer is a hole in the graph, and every verdict that
    depends on the graph is unsound while one is inside the cook set: an
    asset can look unreachable only because the package that names it could
    not be opened. Reported, not guessed at.
    """
    return audit.unreadable & audit.cooked


def _seed_roots(audit: CookAudit) -> None:
    for package in audit.packages:
        if any(_is_under(package, d) for d in audit.never_cook):
            continue
        # 맵은 언제나 쿠크 루트다. 쿠크 안 되는 레벨은 게임이 아니다. 나머지는 설정에 이름이 있어야 한다.
        if audit.packages[package].endswith(".umap"):
            audit.roots.add(package)
        elif package in audit.always_cook_assets:
            audit.roots.add(package)
        elif any(_is_under(package, d) for d in audit.always_cook):
            audit.roots.add(package)


def _close(audit: CookAudit) -> None:
    pending = list(audit.roots)
    seen = set(pending)
    while pending:
        package = pending.pop()
        for reference in audit.references.get(package, ()):
            if reference in seen:
                continue
            if reference not in audit.packages:
                continue  # a path into a plugin or an asset not in this tree
            if any(_is_under(reference, d) for d in audit.never_cook):
                continue
            seen.add(reference)
            pending.append(reference)
    audit.cooked = seen


def _is_guarded_load(text: str, end: int) -> bool:
    """Does the code test the pointer this literal was loaded into?

    Reads backwards from the literal for the identifier it was assigned to,
    then forwards for a test on that identifier. Deliberately narrow: only an
    assignment of the form `Type* Name = Load...(` counts, and only the next
    few lines are searched, because a null test far from the load is not the
    fallback this is looking for. Anything it cannot read stays unguarded --
    an unnoticed defect costs more than a noisy line about a real fallback.
    """
    head = text[max(0, end - GUARD_LOOKBEHIND):end]
    # 윈도우 안에서 첫 번째가 아니라 가장 가까운 대입을 쓴다. 한 함수에 로드가 둘이면 둘 다 범위에 들어오는데, 첫 번째를 쓰면 엉뚱한 포인터를 검사하게 된다.
    # 두 번째 로드의 코드가 실제로 뭘 하든 보호되지 않은 것으로 읽힌다.
    assignments = ASSIGNED_LOAD.findall(head)
    if not assignments:
        return False
    name = re.escape(assignments[-1])
    tail = text[end:end + GUARD_LOOKAHEAD]
    return re.search(
        rf"(?:!\s*{name}\b"                     # if (!Mat)
        rf"|\b{name}\s*(?:==|!=)\s*(?:nullptr|NULL)"   # Mat == nullptr
        rf"|\b{name}\s*\?"                      # Mat ? A : B
        rf"|\bif\s*\(\s*{name}\s*\))",          # if (Mat)
        tail,
    ) is not None


def _collect_code_paths(audit: CookAudit) -> None:
    unguarded: set[str] = set()
    guarded: set[str] = set()
    for directory, _subdirs, files in os.walk(audit.source_dir):
        for name in files:
            if not name.endswith(CODE_SUFFIXES):
                continue
            file_path = os.path.join(directory, name)
            with open(file_path, "r", encoding="utf-8", errors="replace") as f:
                text = LITERAL_JOIN.sub("", f.read())
            relative = os.path.relpath(file_path, audit.project_root)
            for match in GAME_PATH_TEXT.finditer(text):
                reference = match.group().split(".")[0].rstrip("/")
                if reference.count("/") < 3:
                    continue  # /Game/Dir alone is a directory, not an asset
                sites = audit.code_paths.setdefault(reference, [])
                if relative not in sites:
                    sites.append(relative)
                target = guarded if _is_guarded_load(text, match.end()) \
                    else unguarded
                target.add(reference)
    # 지점이 전부 보호돼 있어야 보호된 것이다. 보호 안 된 로드가 하나라도 있으면 그건 크래시다.
    audit.guarded_code_paths = guarded - unguarded


def run_audit(project_root: str = PROJECT_ROOT) -> CookAudit:
    audit = CookAudit(project_root)
    # 패키지부터 모은다. 규칙을 검증하려면 규칙이 가리키는 에셋을 찾아야 하고, 그러려면 트리에 뭐가 있는지 알아야 한다.
    _collect_packages(audit)
    _cook_directories(audit)
    _seed_roots(audit)
    _close(audit)
    _collect_code_paths(audit)
    return audit


def code_only_assets(audit: CookAudit) -> list[tuple[str, list[str]]]:
    """Assets that exist, that code loads by path, that no cook root reaches.

    These load in the editor and are null in a packaged build.
    """
    findings = []
    for package, sites in sorted(audit.code_paths.items()):
        if package not in audit.packages:
            continue  # built later by a script, or a typo; a separate problem
        if package in audit.cooked:
            continue
        findings.append((package, sites))
    return findings


def code_load_coverage(audit: CookAudit) -> dict[str, str]:
    """Why each asset that only code loads survives the cook."""
    coverage = {}
    for package in sorted(audit.code_paths):
        if package not in audit.packages or package not in audit.cooked:
            continue
        if package in audit.always_cook_assets:
            coverage[package] = "named by an AlwaysCook primary-asset rule"
    return coverage


def _is_content_directory(audit: CookAudit, package: str) -> bool:
    """`/Game/Prototype/Materials` is a printf prefix, not an asset."""
    relative = package[len("/Game/"):].replace("/", os.sep)
    return os.path.isdir(os.path.join(audit.content_dir, relative))


def missing_code_assets(audit: CookAudit) -> list[tuple[str, list[str]]]:
    """Paths code loads that are not in the tree at all."""
    return [
        (package, sites)
        for package, sites in sorted(audit.code_paths.items())
        if package not in audit.packages
        and not _is_content_directory(audit, package)
    ]


def atlas_status(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict:
    """How many of the contracted print textures the cook still pulls in."""
    still_cooked = {}
    for stem in entries:
        package = f"{ATLAS_TEXTURE_ROOT}/{stem}"
        if package not in audit.packages:
            continue
        if package not in audit.cooked:
            continue
        referrers = sorted(
            other for other in audit.cooked
            if package in audit.references.get(other, ())
        )
        still_cooked[stem] = referrers
    return {
        "contracted": len(entries),
        "still_cooked": still_cooked,
        "dropped": [stem for stem in entries if stem not in still_cooked],
    }


def atlas_entries_loaded_by_code(
    audit: CookAudit, entries=PRINT_ATLAS_ENTRIES
) -> list[tuple[str, list[str]]]:
    """Contracted atlas entries that C++ also loads by package path.

    A canvas draw has no UV transform, so these cannot read a page -- and the
    string load is invisible to the cooker, so nothing would keep the
    individual texture in the build once its material stops sampling it.
    They belong in ATLAS_EXCLUSIONS, not on a page.
    """
    conflicts = []
    for stem in entries:
        sites = audit.code_paths.get(f"{ATLAS_TEXTURE_ROOT}/{stem}")
        if sites:
            conflicts.append((stem, sites))
    return conflicts


def atlas_rule_cover(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict:
    """Which contracted textures a cook rule or directory would hold anyway.

    The whole saving rests on nothing naming these except the materials that
    are about to stop naming them. A rule or an always-cook directory that
    covers one keeps it in the pak after the rebuild, and it is then paying
    for a page it does not use.
    """
    covered = {}
    for stem in entries:
        package = f"{ATLAS_TEXTURE_ROOT}/{stem}"
        reasons = []
        if package in audit.always_cook_assets:
            for rule in audit.primary_asset_rules:
                if package in rule.packages:
                    reasons.append(
                        f"named by the {rule.name} rule "
                        f"({rule.source}:{rule.line})")
        for directory in audit.always_cook:
            if _is_under(package, directory):
                reasons.append(f"inside always-cook directory {directory}")
        if audit.packages.get(package, "").endswith(".umap"):
            reasons.append("is a map, which is always a cook root")
        if reasons:
            covered[stem] = reasons
    return covered


def atlas_photo_shadows(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict:
    """Contracted textures that have a `T_Photo_` twin in the tree.

    create_textured_materials._load_texture prefers the photo capture over the
    procedural texture of the same name. Where one exists the material samples
    it, so a page packed from the procedural source would put different art on
    screen -- and the photo twin, not the contracted one, is what stays cooked.
    """
    shadows = {}
    for stem in entries:
        if not stem.startswith("T_"):
            continue
        twin = f"{ATLAS_TEXTURE_ROOT}/T_Photo_{stem[2:]}"
        if twin in audit.packages:
            shadows[stem] = twin
    return shadows


def photo_twin(stem: str) -> str:
    """The `T_Photo_` name create_textured_materials._load_texture prefers."""
    return f"T_Photo_{stem[2:]}" if stem.startswith("T_") else ""


def resolved_print_texture(audit: CookAudit, stem: str) -> str:
    """The texture package a print material actually samples for this stem.

    _load_texture takes the photo capture over the procedural texture of the
    same name, so where a capture exists the material never names the
    contracted texture at all. Simulating the edge that is not there moves
    nothing, drops nothing, and reports a saving that did not happen -- so
    every step that touches an edge has to resolve the name first.
    """
    twin = photo_twin(stem)
    if twin:
        package = f"{ATLAS_TEXTURE_ROOT}/{twin}"
        if package in audit.packages:
            return package
    return f"{ATLAS_TEXTURE_ROOT}/{stem}"


def replaced_textures(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> set[str]:
    """Every texture package a page stands in for, under either name."""
    replaced = set()
    for stem in entries:
        replaced.add(f"{ATLAS_TEXTURE_ROOT}/{stem}")
        twin = photo_twin(stem)
        if twin:
            replaced.add(f"{ATLAS_TEXTURE_ROOT}/{twin}")
    return replaced


def _capture_pair(package: str) -> str:
    """The other half of a `T_X` / `T_Photo_X` pair, whichever half this is."""
    root, _, name = package.rpartition("/")
    if name.startswith("T_Photo_"):
        return f"{root}/T_{name[len('T_Photo_'):]}"
    if name.startswith("T_"):
        return f"{root}/T_Photo_{name[2:]}"
    return ""


def photo_split_loads(audit: CookAudit) -> list[dict]:
    """Textures where code and the materials picked different halves of a pair.

    _load_texture takes the CC0 capture over the procedural texture of the
    same name, so a surface with a capture is the capture everywhere it is
    drawn through a material. A LoadObject path does no such thing: it names
    one file. When the two disagree, the same surface has two appearances --
    the world shows one and the HUD shows the other -- and nothing fails, so
    the only way to notice is to look.

    Only pairs where both halves exist are reported. A path with no capture
    beside it is just a path.
    """
    findings = []
    for package in sorted(audit.code_paths):
        twin = _capture_pair(package)
        if not twin or twin not in audit.packages:
            continue

        def referrers(candidate):
            return sorted(
                other for other in audit.cooked
                if other != candidate
                and candidate in audit.references.get(other, ())
            )

        mine = referrers(package)
        theirs = referrers(twin)
        if theirs and not mine:
            findings.append({
                "loaded": package,
                "drawn": twin,
                "sites": audit.code_paths[package],
                "drawn_by": theirs,
            })
    return findings


def unused_capture_folders(audit: CookAudit) -> list[dict]:
    """`SourceArt/Photo/<Surface>/` folders whose import nothing draws.

    import_photo_textures.py names the asset after the folder, not after the
    file inside it, so the folder name is the only thing that says what a
    capture is. A folder no material consumes is either a mis-file -- the
    scan inside it is not the surface the name claims -- or art that was
    superseded and never removed. Both cost an import every art build and
    leave a plausible-looking name for the next person to reach for.
    """
    photo_dir = os.path.join(
        audit.project_root, "Content", "SourceArt", "Photo")
    if not os.path.isdir(photo_dir):
        return []
    unused = []
    for surface in sorted(os.listdir(photo_dir)):
        folder = os.path.join(photo_dir, surface)
        if not os.path.isdir(folder):
            continue
        package = f"{ATLAS_TEXTURE_ROOT}/T_Photo_{surface}_D"
        if package not in audit.packages:
            continue  # never imported; nothing to be unused
        drawn = [
            other for other in audit.cooked
            if other != package and package in audit.references.get(other, ())
        ]
        if drawn or audit.code_paths.get(package):
            continue
        # 안에 실제로 뭐가 들었는지 본다. 잘못 분류된 파일이 그대로 드러나도록.
        scans = sorted({
            entry.split("_2K")[0] for entry in os.listdir(folder)
            if "_2K" in entry
        })
        unused.append({
            "surface": surface,
            "package": package,
            "scans": scans,
        })
    return unused


def orphan_capture_pairs(audit: CookAudit) -> list[str]:
    """Halves of a capture pair that nothing references and nothing cooks.

    Not a build problem -- the cook already leaves them out. Reported because
    they are a trap: the next material or path that lands on the unused name
    silently gets the half nobody has looked at in a year.
    """
    orphans = []
    for package in sorted(audit.packages):
        if package in audit.cooked or audit.code_paths.get(package):
            continue
        twin = _capture_pair(package)
        if twin and twin in audit.packages:
            orphans.append(package)
    return orphans


def atlas_stale_samples(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict:
    """Packages that reference an atlas page *and* a texture it replaced.

    A material that reads the page has no use for the individual texture, so
    naming both means the pre-atlas sampler survived the rebuild -- which is
    what the in-place update path does if nothing retires it. The material
    draws from the page and the texture still ships: the page is paid for and
    nothing is saved.

    Both names count. A sampler left holding the photo capture is the same
    defect wearing the name that is easier to miss.
    """
    replaced = replaced_textures(audit, entries)
    page_prefix = f"{ATLAS_TEXTURE_ROOT}/{texture_atlas_contract.ATLAS_PAGE_PREFIX}"
    stale = {}
    for package in sorted(audit.cooked):
        references = audit.references.get(package, set())
        if not any(other.startswith(page_prefix) for other in references):
            continue
        left_over = sorted(references & replaced)
        if left_over:
            stale[package] = left_over
    return stale


def atlas_pages(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict[str, str]:
    """{stem: page package} from the packed layout, or {} if none is packed.

    Layout only: whether the manifest holds the contracted set is
    build_texture_atlas.py --check's question, not this one's.
    """
    manifest = texture_atlas_contract.try_load_manifest(
        audit.atlas_manifest, strict=False)
    if manifest is None:
        return {}
    pages = {}
    for stem in entries:
        entry = (manifest.get("entries") or {}).get(stem)
        if entry is not None:
            pages[stem] = texture_atlas_contract.page_package_path(
                entry["page"])
    return pages


def _replay(audit: CookAudit, pages: dict[str, str]) -> CookAudit:
    """A copy of the graph, with the atlas pages present but nothing rewired.

    The pages do not exist on disk until the editor imports them, so the copy
    has to carry them or nothing can be reachable through one.
    """
    after = CookAudit(audit.project_root)
    after.always_cook = list(audit.always_cook)
    after.never_cook = list(audit.never_cook)
    after.always_cook_assets = set(audit.always_cook_assets)
    after.primary_asset_rules = audit.primary_asset_rules
    after.packages = dict(audit.packages)
    after.unreadable = set(audit.unreadable)
    after.code_paths = audit.code_paths
    after.references = {
        package: set(references)
        for package, references in audit.references.items()
    }
    for page in set(pages.values()):
        after.packages.setdefault(page, "<imported by the atlas stage>")
        after.references.setdefault(page, set())
    return after


def targeted_pre_atlas_graph(audit: CookAudit, materials: dict[str, str],
                             entries=PRINT_ATLAS_ENTRIES) -> CookAudit:
    """이미 반입한 저장소에서도 교체 전 샘플러를 재현해 부분 갱신을 검사한다."""
    before = _replay(audit, atlas_pages(audit, entries))
    for material, stem in materials.items():
        if material in before.references:
            # 공용 페이지를 쓰는 현재 그래프에서는 옛 텍스처가 이미 빠져 있다.
            # 파일까지 정리됐으면 노드도 복원해야 _close가 옛 간선을 따라간다.
            # 복제 그래프에만 넣고, 다른 패키지가 잡은 참조는 보존한다.
            texture = resolved_print_texture(audit, stem)
            before.packages.setdefault(texture, "<pre-atlas texture fixture>")
            before.references.setdefault(texture, set())
            before.references[material].add(texture)
    _seed_roots(before)
    _close(before)
    return before


def simulate_targeted_pass(
    audit: CookAudit,
    materials: dict[str, str],
    retire: bool,
    entries=PRINT_ATLAS_ENTRIES,
    photo_aware: bool = True,
) -> dict:
    """Run one `IG_*_ONLY` in-place pass over a pre-atlas graph.

    ``materials`` maps a material package to the *contracted stem* its spec
    names. Which texture the material really samples is resolved here, because
    _load_texture prefers a photo capture where one exists.

    An in-place pass appends the atlas graph and reconnects the outputs, so
    the material gains an edge to the page either way. ``retire`` is whether
    _retire_pre_atlas_samples() then takes the old edge away, and
    ``photo_aware`` is whether it recognises the capture's name when it does.
    Those are two separate ways to keep a texture in the cook, and the second
    one only shows up on the assets that have a capture -- so it is modelled
    separately rather than folded into the first.
    """
    pages = atlas_pages(audit, entries)
    after = _replay(audit, pages)
    sampled = {}
    for material, stem in materials.items():
        page = pages.get(stem)
        if page is None or material not in after.references:
            continue
        texture = resolved_print_texture(audit, stem)
        after.references[material].add(page)
        if retire:
            contracted = texture.rsplit("/", 1)[-1] == stem
            if contracted or photo_aware:
                after.references[material].discard(texture)
        sampled[stem] = texture

    _seed_roots(after)
    _close(after)
    return {
        "after": after,
        "sampled": sampled,
        "touched": sorted(sampled),
        "kept": sorted(
            texture for texture in sampled.values() if texture in after.cooked),
        "dropped": sorted(
            texture for texture in sampled.values()
            if texture in audit.cooked and texture not in after.cooked),
        "stale": atlas_stale_samples(after, entries),
    }


def simulate_atlas_rebuild(audit: CookAudit, entries=PRINT_ATLAS_ENTRIES) -> dict:
    """Re-run reachability as if the editor had rebuilt the print materials.

    The rebuild changes exactly one thing per material: the diffuse sample
    moves from the individual texture to the atlas page. So the simulation is
    an edit to the graph, not a guess -- for every package that references a
    contracted texture, swap that edge for an edge to the page the manifest
    put it on. Everything else about the material, including the companion
    normal/roughness maps it also samples, is left alone because the rebuild
    leaves it alone.

    The interesting output is not that the textures leave. It is what *else*
    leaves, because a collateral drop is a shipping bug the atlas caused.
    """
    # 배치만 본다. 어느 이름이 어느 페이지에 앉았는지. 계약된 세트가 매니페스트에 들어 있는지는 build_texture_atlas.py --check가 맡는다.
    pages = atlas_pages(audit, entries)
    after = _replay(audit, pages)

    # 인쇄 머티리얼만 다시 만든다. 다른 곳, 즉 메시의 머티리얼 슬롯, 맵, 데이터 에셋에서 오는 엣지는 create_textured_materials.py가
    # 건드리지 않으니 시뮬레이션도 건드리면 안 된다. 그 텍스처는 계속 배포되고 페이지만 공연히 쓰게 된다.
    rewritten = {}
    stragglers = {}
    sampled = {}
    for stem in entries:
        page = pages.get(stem)
        if page is None:
            continue
        # 재빌드가 옮기는 엣지는 실제로 있는 쪽이고, 사진 캡처가 있으면 그쪽이다.
        package = resolved_print_texture(audit, stem)
        sampled[stem] = package
        for referrer, references in after.references.items():
            if package not in references:
                continue
            if _is_under(referrer, MATERIAL_ROOT):
                references.discard(package)
                references.add(page)
                rewritten.setdefault(stem, []).append(referrer)
            else:
                stragglers.setdefault(stem, []).append(referrer)

    _seed_roots(after)
    _close(after)

    dropped = sorted(audit.cooked - after.cooked)
    gained = sorted(after.cooked - audit.cooked)
    # 재빌드가 빼려는 것은 머티리얼이 샘플링하던 텍스처 그 자체이며, 캡처든 아니든 같다. 추상적인 계약 이름이 아니다.
    expected = set(sampled.values())
    return {
        "after": after,
        "pages": sorted(set(pages.values())),
        "rewritten": rewritten,
        "stragglers": stragglers,
        "sampled": sampled,
        "dropped": dropped,
        "gained": gained,
        "atlas_dropped": sorted(expected & set(dropped)),
        "atlas_kept": sorted(
            package for package in expected if package in after.cooked),
        "collateral": sorted(set(dropped) - expected),
    }


def cook_rule_problems(audit: CookAudit) -> list[tuple[PrimaryAssetRule, str]]:
    """Every reason a parsed Asset Manager rule would not do what it says."""
    return [
        (rule, problem)
        for rule in audit.primary_asset_rules
        for problem in rule.problems
    ]


def rule_coverage(audit: CookAudit) -> list[dict]:
    """For each per-asset cook rule, what it actually holds in the build.

    An entry is *load-bearing* when the rule is the only thing cooking it:
    code loads it by path, and no other cooked package references it. That is
    the case the rule exists for, and the one worth proving one asset at a
    time.
    """
    coverage = []
    for rule in audit.primary_asset_rules:
        if not rule.packages:
            continue
        entries = []
        for package in rule.packages:
            others = sorted(
                other for other in audit.cooked
                if other != package
                and package in audit.references.get(other, ())
            )
            entries.append({
                "package": package,
                "cooked": package in audit.cooked,
                "root": package in audit.roots,
                "code_sites": audit.code_paths.get(package, []),
                "other_referrers": others,
                "load_bearing": bool(audit.code_paths.get(package))
                and not others,
            })
        coverage.append({
            "type": rule.name,
            "line": rule.line,
            "cook_rule": rule.cook_rule,
            "base_class": rule.base_class,
            "entries": entries,
        })
    return coverage


def gate(
    audit: CookAudit,
    require_atlas_dropped: bool = False,
    entries=PRINT_ATLAS_ENTRIES,
) -> tuple[int, str]:
    """(exit code, closing line) for --check. Separated so it can be tested."""
    # Unreal이 파싱하지 못하거나 적힌 것과 다르게 파싱할 규칙은 ini와 트리만 보고 걸러 낸다.
    rule_problems = cook_rule_problems(audit)
    if rule_problems:
        return 1, (
            f"FAIL {len(rule_problems)} problem(s) in the Asset Manager cook "
            "rules; they would hold less than they claim"
        )

    # 코드도 경로로 로드하는 아틀라스 항목은 계약과 소스만 보고 찾는다. 그래서 이 판정은 작업 트리가 뭘 받았든 유효하다.
    conflicts = atlas_entries_loaded_by_code(audit, entries)
    if conflicts:
        return 1, (
            f"FAIL {len(conflicts)} atlassed texture(s) are loaded by code; "
            "they belong in ATLAS_EXCLUSIONS"
        )

    # 아래는 전부 참조 그래프에서 읽는다. 그래프에 구멍이 있으면 지적이 구멍 탓일 수도 있고, 지적이 없는 것도 구멍 탓일 수 있어서 어느 게이트도 믿을 수
    # 없다. 조용히 통과시키지 말고 어느 쪽인지 말한다.
    blind = blind_spots(audit)
    if blind:
        return 0, (
            f"SKIP {len(blind)} cooked package(s) not fetched from LFS; "
            "reachability could not be decided. Run git lfs pull."
        )

    code_only = code_only_assets(audit)
    if code_only:
        return 1, (
            f"FAIL {len(code_only)} asset(s) only code reaches; they are "
            "absent from the pak and null at runtime"
        )

    stale = atlas_stale_samples(audit, entries)
    if stale:
        return 1, (
            f"FAIL {len(stale)} material(s) reference both an atlas page and "
            "a texture it replaced; the page is paid for and nothing saved"
        )

    split = photo_split_loads(audit)
    if split:
        return 1, (
            f"FAIL {len(split)} texture(s) are loaded by code from one half of "
            "a capture pair while the materials draw the other"
        )

    still_cooked = atlas_status(audit, entries)["still_cooked"]
    if require_atlas_dropped and still_cooked:
        return 1, (
            f"FAIL {len(still_cooked)} atlassed texture(s) are still cooked; "
            "the print materials were not rebuilt"
        )
    return 0, ""


def _report(audit: CookAudit) -> None:
    print(
        f"COOK REFERENCE AUDIT  packages={len(audit.packages)} "
        f"roots={len(audit.roots)} reachable={len(audit.cooked)} "
        f"unreadable={len(audit.unreadable)}"
    )
    print("  always cook: " + ", ".join(audit.always_cook))
    if audit.never_cook:
        print("  never cook:  " + ", ".join(audit.never_cook))
    blind = blind_spots(audit)
    if blind:
        print(
            f"  {len(blind)} cooked package(s) are unfetched LFS pointers, so "
            "the reference graph has holes and everything below is advisory "
            "only (run git lfs pull)"
        )
    elif audit.unreadable:
        print(
            f"  {len(audit.unreadable)} unfetched LFS pointer(s), none of them "
            "cooked; the reference graph is complete"
        )

    for rule, problem in cook_rule_problems(audit):
        print(f"  [COOK_RULE] {rule.source}:{rule.line} "
              f"{rule.name}: {problem}")

    for rule in rule_coverage(audit):
        held = [e for e in rule["entries"] if e["load_bearing"]]
        redundant = [e for e in rule["entries"] if e["other_referrers"]]
        unused = [
            e for e in rule["entries"]
            if not e["code_sites"] and not e["other_referrers"]
        ]
        print(
            f"  rule {rule['type']} ({rule['cook_rule']}, "
            f"{rule['base_class'].rsplit('.', 1)[-1]}) holds "
            f"{len(rule['entries'])} asset(s): {len(held)} load-bearing, "
            f"{len(redundant)} also referenced elsewhere, {len(unused)} "
            "referenced by nothing"
        )
        for entry in rule["entries"]:
            if not entry["cooked"]:
                print(f"      NOT COOKED {entry['package']}")

    conflicts = atlas_entries_loaded_by_code(audit)
    if conflicts:
        print(f"\n{len(conflicts)} atlas entr(y/ies) are also loaded by code:")
        for stem, sites in conflicts:
            print(f"  [ATLAS_CODE_LOAD] {stem}  <- {', '.join(sites)}")

    split = photo_split_loads(audit)
    if split:
        print(f"\n{len(split)} texture(s) split across a capture pair:")
        for item in split:
            print(f"  [PHOTO_SPLIT] {item['loaded'].rsplit('/', 1)[-1]}")
            print(f"      loaded by {', '.join(item['sites'])}")
            print(f"      but every material draws "
                  f"{item['drawn'].rsplit('/', 1)[-1]} "
                  f"({len(item['drawn_by'])} referrer(s)); the same surface "
                  "has two appearances")

    unused = unused_capture_folders(audit)
    if unused:
        print(f"\n{len(unused)} capture folder(s) nothing draws:")
        for item in unused:
            inside = ", ".join(item["scans"]) or "?"
            print(f"  [UNUSED_CAPTURE] SourceArt/Photo/{item['surface']}/ "
                  f"holds {inside}")
            print(f"      imported as {item['package'].rsplit('/', 1)[-1]} "
                  "every art build; no material samples it")

    orphans = orphan_capture_pairs(audit)
    if orphans:
        captures = [o for o in orphans if "/T_Photo_" in o]
        procedural = [o for o in orphans if "/T_Photo_" not in o]
        print(f"\n{len(orphans)} unused half/halves of a capture pair "
              "(not cooked, not a build problem, but nothing reads them):")
        if procedural:
            print(f"  {len(procedural)} procedural half/halves a capture won: "
                  + ", ".join(o.rsplit("/", 1)[-1] for o in procedural))
        if captures:
            print(f"  {len(captures)} capture half/halves nothing won with: "
                  + ", ".join(o.rsplit("/", 1)[-1] for o in captures))

    findings = code_only_assets(audit)
    if findings:
        print(f"\n{len(findings)} asset(s) reachable only from code:")
        for package, sites in findings:
            print(f"  [CODE_ONLY] {package}")
            print(f"      loaded by {', '.join(sites)}")
            print("      no cooked package references it; null once packaged")

    missing = missing_code_assets(audit)
    if missing:
        unguarded = [(p, s) for p, s in missing
                     if p not in audit.guarded_code_paths]
        guarded = [(p, s) for p, s in missing
                   if p in audit.guarded_code_paths]
        if unguarded:
            print(f"\n{len(unguarded)} path(s) code loads unguarded that are "
                  "not in the tree:")
            for package, sites in unguarded:
                print(f"  [ABSENT] {package}  <- {', '.join(sites)}")
                print("      the load returns null and nothing checks it")
        if guarded:
            print(f"\n{len(guarded)} path(s) code loads that are not in the "
                  "tree, each behind a null check:")
            for package, sites in guarded:
                print(f"  [ABSENT_GUARDED] {package}  <- {', '.join(sites)}")
                print("      falls back at runtime; built by the art pass, "
                      "not committed")

    status = atlas_status(audit)
    kept = len(status["still_cooked"])
    print(
        f"\nprint atlas: {len(status['dropped'])}/{status['contracted']} "
        f"contracted textures are out of the cook, {kept} still in"
    )
    if kept:
        example = sorted(status["still_cooked"])[:3]
        for stem in example:
            referrers = status["still_cooked"][stem] or ["(no referrer found)"]
            print(f"  {stem} <- {', '.join(r.rsplit('/', 1)[-1] for r in referrers)}")
        if kept > len(example):
            print(f"  ... and {kept - len(example)} more")
        print(
            "  expected before the editor rebuild: the committed materials "
            "still sample their own texture."
        )
    print(f"  {len(ATLAS_EXCLUSIONS)} texture(s) deliberately off the atlas")


def command_explain_rules(audit: CookAudit) -> int:
    """Walk every per-asset cook rule entry and say what holds it, and why.

    The counterfactual is the point: for each asset, re-run reachability with
    the rules removed and report whether it survives. An entry that survives
    either way is redundant; one that does not is the rule earning its line.
    """
    without = run_audit(audit.project_root)
    without.always_cook_assets = set()
    without.roots = set()
    without.cooked = set()
    _seed_roots(without)
    _close(without)

    problems = cook_rule_problems(audit)
    print(f"COOK RULES  {audit.game_config}")
    for rule in audit.primary_asset_rules:
        print(
            f"\n  line {rule.line}  {rule.name}  CookRule={rule.cook_rule}  "
            f"AssetBaseClass={rule.base_class}"
        )
        print(f"    parsed fields: {', '.join(sorted(rule.fields))}")
        if rule.directories:
            print(f"    directories:   {', '.join(rule.directories)}")
        for problem in rule.problems:
            print(f"    PROBLEM  {problem}")
        if not rule.packages:
            continue
        print(f"    {len(rule.packages)} named asset(s):")
        for package in rule.packages:
            sites = audit.code_paths.get(package, [])
            held = package in audit.cooked
            survives = package in without.cooked
            if held and not survives:
                verdict = "HELD BY THIS RULE"
            elif held and survives:
                verdict = "cooked anyway (rule redundant here)"
            else:
                verdict = "NOT COOKED"
            loaded = (
                "loaded by " + ", ".join(sites) if sites
                else "not loaded by any code path"
            )
            print(f"      {verdict:34s} {package.rsplit('/', 1)[-1]}")
            print(f"        {loaded}")

    held = sum(
        1 for rule in audit.primary_asset_rules for package in rule.packages
        if package in audit.cooked and package not in without.cooked
    )
    named = sum(len(rule.packages) for rule in audit.primary_asset_rules)
    print(
        f"\n{held}/{named} named asset(s) are in the cook only because of "
        f"these rules; {len(problems)} problem(s) found"
    )
    return 1 if problems else 0


def hud_texture_rule(assets: str, **overrides: str) -> str:
    """A well-formed per-asset AlwaysCook rule, with fields swappable.

    The overrides are what the negative half of the self-test uses: each one
    breaks the rule in a way Unreal reacts to by holding less than the line
    says, without changing anything a regex would notice.
    """
    fields = {
        "PrimaryAssetType": '"T"',
        "AssetBaseClass": '"/Script/Engine.Texture2D"',
        "bHasBlueprintClasses": "False",
        "bIsEditorOnly": "False",
        "Directories": "",
        "SpecificAssets": f"({assets})" if assets else "",
        "Rules": "(Priority=0,ChunkId=-1,bApplyRecursively=False,"
                 "CookRule=AlwaysCook)",
    }
    for key, value in overrides.items():
        fields[key] = value
    body = ",".join(f"{key}={value}" for key, value in fields.items())
    return f"+{PRIMARY_ASSET_SETTING}=({body})"


def command_simulate_rebuild(audit: CookAudit) -> int:
    """Report the whole delta of the material rebuild, and fault the surprises.

    Three ways this can be wrong, all of them checked here rather than
    asserted: something other than a print material references a contracted
    texture, so the rebuild leaves it cooked; a rule or an always-cook
    directory covers one, so it ships regardless; or a texture with a
    `T_Photo_` twin is not actually the one the material samples.
    """
    blind = blind_spots(audit)
    if blind:
        print(
            f"SKIP {len(blind)} cooked package(s) not fetched from LFS. A "
            "texture whose material could not be opened looks unreferenced, "
            "so every entry would report as dropping. Run git lfs pull."
        )
        return 0

    result = simulate_atlas_rebuild(audit)
    covered = atlas_rule_cover(audit)
    shadows = atlas_photo_shadows(audit)
    stale = atlas_stale_samples(audit)
    findings = 0

    print(f"ATLAS REBUILD SIMULATION  {len(PRINT_ATLAS_ENTRIES)} contracted "
          f"textures onto {len(result['pages'])} page(s)")
    if not result["pages"]:
        # 아틀라스는 일부러 선택 사항이다. 매니페스트가 없으면 머티리얼이 자기 텍스처를 그대로 쓰고 빌드도 배포된다.
        print("  SKIP no packed atlas; run Scripts/build_texture_atlas.py")
        return 0

    for stem in PRINT_ATLAS_ENTRIES:
        # 엣지를 실제로 갖고 있는 패키지. 사진 캡처가 있으면 그쪽이다.
        package = result["sampled"].get(
            stem, f"{ATLAS_TEXTURE_ROOT}/{stem}")
        referrers = sorted(
            other for other in audit.cooked
            if package in audit.references.get(other, ())
        )
        stragglers = result["stragglers"].get(stem, [])
        note = ""
        if package in result["atlas_dropped"]:
            verdict = "drops out"
        elif package not in audit.cooked:
            verdict = "already out"
        else:
            verdict = "STAYS IN"
            findings += 1
        if stem in covered:
            note = "; " + "; ".join(covered[stem])
            findings += 1
        if stem in shadows:
            # 시뮬레이션이 처리했지만 여전히 지적 대상이다. 절차 소스로 패킹한 페이지는 캡처가 보여 주던 그림이 아니다.
            note += (f"; sampled through {shadows[stem].rsplit('/', 1)[-1]}, "
                     "so the page holds different art")
            findings += 1
        if stragglers:
            note += "; not a print material: " + ", ".join(
                s.rsplit("/", 1)[-1] for s in stragglers)
            findings += 1
        print(
            f"  {verdict:12s} {stem:32s} "
            f"{len(referrers)} referrer(s){note}"
        )

    print(
        f"\n  {len(result['atlas_dropped'])}/{len(PRINT_ATLAS_ENTRIES)} leave "
        f"the cook, {len(result['atlas_kept'])} stay"
    )
    print(f"  pages enter the cook: {len(result['gained'])} package(s)")
    for package in result["gained"]:
        print(f"      + {package}")
    if result["collateral"]:
        findings += len(result["collateral"])
        print(f"\n  {len(result['collateral'])} package(s) leave that are not "
              "contracted textures -- the rebuild would break these:")
        for package in result["collateral"]:
            print(f"      - {package}")
    else:
        print("  nothing else leaves the cook")

    if stale:
        findings += len(stale)
        print(f"\n  {len(stale)} material(s) already name a page and a texture "
              "it replaced; the pre-atlas sampler survived:")
        for package, left_over in stale.items():
            print(f"      {package.rsplit('/', 1)[-1]} -> "
                  + ", ".join(s.rsplit("/", 1)[-1] for s in left_over))

    if findings:
        print(f"\nFAIL {findings} finding(s): the rebuild would not do what "
              "the atlas contract says")
        return 1
    print("\nPASS every contracted texture leaves the cook on the rebuild, "
          "nothing else does, and no rule or directory holds one back")
    return 0


def exposed_passes(entries=PRINT_ATLAS_ENTRIES) -> list:
    """In-place build passes that touch a material reading the atlas.

    Read out of create_textured_materials.py rather than listed here, so a
    mode added later is caught instead of missed.
    """
    contracted = set(entries)
    exposed = []
    for build_pass in material_passes.material_passes():
        if not (build_pass.update_in_place and build_pass.atlas_aware):
            continue
        textures = {
            material: stem
            for material, stem in material_passes.pass_textures(
                build_pass).items()
            if stem in contracted
        }
        if textures:
            exposed.append((build_pass, textures))
    return exposed


def command_simulate_targeted(audit: CookAudit) -> int:
    """현재 재질에 교체 전 샘플러를 복원해 부분 갱신의 정상·결함 경로를 비교한다.

    옛 텍스처 파일을 정리한 뒤에도 같은 조건을 재현한다. 샘플러를 해제하면
    해당 텍스처가 쿠크에서 빠져야 하고, 해제하지 않으면 남아 있어야 한다.
    """
    blind = blind_spots(audit)
    if blind:
        print(f"SKIP {len(blind)} cooked package(s) not fetched from LFS. "
              "Run git lfs pull.")
        return 0
    if not atlas_pages(audit):
        print("SKIP no packed atlas; run Scripts/build_texture_atlas.py")
        return 0

    exposed = exposed_passes()
    total = sum(len(textures) for _pass, textures in exposed)
    print(f"TARGETED PASS SIMULATION  {len(exposed)} in-place pass(es) reach "
          f"{total} contracted texture(s)")
    findings = 0

    for build_pass, textures in exposed:
        packages = {
            f"{MATERIAL_ROOT}/{material}": stem
            for material, stem in textures.items()
        }
        absent = sorted(m for m in packages if m not in audit.packages)
        live = {m: s for m, s in packages.items() if m in audit.packages}

        # 패스가 끝나는 방식은 둘이 아니라 셋이다. 가운데 열은 계약된 이름만 아는 퇴역 처리다. 사진 캡처가 없는 텍스처에는 충분하지만 캡처가 있는 텍스처에는 아무
        # 효과도 없고, 그게 눈에 안 띄는 실패다.
        before = targeted_pre_atlas_graph(audit, live)
        fixed = simulate_targeted_pass(before, live, retire=True)
        contract_only = simulate_targeted_pass(
            before, live, retire=True, photo_aware=False)
        broken = simulate_targeted_pass(before, live, retire=False)
        print(
            f"\n  {build_pass.name}  "
            f"({os.path.basename(material_passes.BUILDER_SOURCE)}:"
            f"{build_pass.line})  {len(textures)} contracted texture(s)"
        )
        if absent:
            print(f"    {len(absent)} material(s) not built yet: "
                  + ", ".join(a.rsplit('/', 1)[-1] for a in absent))
        for material, stem in sorted(live.items()):
            texture = fixed["sampled"].get(stem)
            if texture is None:
                continue
            sampled_name = texture.rsplit("/", 1)[-1]
            capture = sampled_name != stem
            with_fix = "drops" if texture in fixed["dropped"] else "STAYS"
            name_only = "drops" if texture in contract_only["dropped"] else "stays"
            without = "stays" if texture in broken["kept"] else "DROPS"
            flag = ""
            if with_fix != "drops":
                flag = "  <-- the retirement did not take"
                findings += 1
            elif without != "stays":
                flag = "  <-- nothing for the retirement to do"
            elif capture and name_only == "drops":
                flag = "  <-- a capture retired by its contracted name?"
                findings += 1
            shown = sampled_name if not capture else f"{sampled_name} (capture)"
            print(f"    {shown:34s} retired: {with_fix:5s}  "
                  f"by name only: {name_only:5s}  not retired: {without}{flag}")

        if fixed["stale"]:
            findings += len(fixed["stale"])
            print(f"    {len(fixed['stale'])} material(s) would still name "
                  "both the page and the texture after retirement")
        captures = [s for s, t in fixed["sampled"].items()
                    if t.rsplit("/", 1)[-1] != s]
        if captures:
            missed = len(contract_only["kept"])
            print(f"    {len(captures)} texture(s) are sampled through a photo "
                  f"capture; retiring by contracted name alone would leave "
                  f"{missed} in the cook")
        if not broken["kept"]:
            findings += 1
            print("    NOTHING WOULD BREAK without the retirement -- either "
                  "this pass no longer updates in place, or the simulation "
                  "has stopped modelling it")
        else:
            print(f"    without the retirement {len(broken['kept'])} of "
                  f"{len(live)} texture(s) stay in the cook, and "
                  f"{len(broken['stale'])} material(s) name both")

    if findings:
        print(f"\nFAIL {findings} finding(s)")
        return 1
    print(f"\nPASS all {total} texture(s) leave the cook when a targeted pass "
          "retires the pre-atlas sampler, and stay when it does not")
    return 0


def _fixture(root: str, rule: str | None, atlas_material_reads: str,
             determine_ids: bool = True) -> str:
    """A small project: a map, a mesh, a print material and three textures.

    ``rule`` is the Asset Manager line to write, or None for a config with no
    per-asset rule at all. ``atlas_material_reads`` is the package the print
    material samples, which is what changes when the editor rebuilds it to
    read an atlas page.
    """
    os.makedirs(os.path.join(root, "Config"), exist_ok=True)
    with open(os.path.join(root, "Config", "DefaultGame.ini"), "w") as handle:
        handle.write(
            "[/Script/UnrealEd.ProjectPackagingSettings]\n"
            "+DirectoriesToAlwaysCook=(Path=\"/Game/Prototype/Materials\")\n"
            "\n[/Script/Engine.AssetManagerSettings]\n"
        )
        if rule:
            handle.write(rule + "\n")
            if determine_ids:
                handle.write(f"{DETERMINE_ID_SETTING}=True\n")

    def package(relative: str, body: str) -> None:
        path = os.path.join(root, "Content", *relative.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as handle:
            handle.write(body.encode("ascii"))

    # 맵은 디렉터리 규칙으로 이름이 지정되지 않는 유일한 루트라서, 맵이 시드로 잡힌다는 것을 증명하는 참조 하나를 들고 있다.
    package("Maps/Level.umap", "/Game/Meshes/SM_Placed")
    package("Meshes/SM_Placed.uasset", "StaticMesh")
    package("Prototype/Materials/M_Print.uasset", atlas_material_reads)
    # 실제 텍스처 패키지는 익스포트 테이블에 클래스 이름을 갖는다. 그래서 규칙의 AssetBaseClass를 대조할 수 있다.
    package("Prototype/Textures/T_Print_D.uasset", "Texture2D")
    package("Prototype/Textures/T_PrintAtlas0_D.uasset", "Texture2D")
    package("Prototype/Textures/T_HudFrame_D.uasset", "Texture2D")

    # 항목 하나짜리 매니페스트. 재빌드 시뮬레이션이 계약된 텍스처를 옮길 페이지를 갖게 한다. 지오메트리만 본다. 구성원 검사는 패커가 한다.
    atlas = os.path.join(root, "Content", "SourceArt", "Atlas")
    os.makedirs(atlas, exist_ok=True)
    with open(os.path.join(atlas, "print_atlas.json"), "w") as handle:
        json.dump({
            "version": texture_atlas_contract.MANIFEST_VERSION,
            "page_size": texture_atlas_contract.PAGE_SIZE,
            "gutter": texture_atlas_contract.GUTTER,
            "pages": [{"index": 0, "width": 256, "height": 256}],
            "entries": {
                "T_Print_D": {
                    "page": 0, "x": 0, "y": 0, "w": 128, "h": 128,
                    "uv_scale": [0.5, 0.5], "uv_bias": [0.0, 0.0],
                },
            },
        }, handle)

    # 캡처 폴더 둘. 하나는 머티리얼이 그리는 임포트이고, 다른 하나는 폴더 이름과 내용이 맞지 않으며 아무것도 그리지 않는다.
    for surface, scan in (("HudFrame", "Metal032"), ("Wallpaper", "Plaster003")):
        folder = os.path.join(root, "Content", "SourceArt", "Photo", surface)
        os.makedirs(folder, exist_ok=True)
        for role in ("_Color.jpg", "_NormalDX.jpg"):
            with open(os.path.join(folder, f"{scan}_2K-JPG{role}"), "wb") as h:
                h.write(b"jpeg")
    # 잘못 분류된 쪽도 임포트되어 있다. 아트 빌드가 찾은 폴더를 전부 임포트하는 방식이라 그렇고, 그래서 비용이 생긴다.
    package("Prototype/Textures/T_Photo_Wallpaper_D.uasset", "Texture2D")

    source = os.path.join(root, "Source", "Player")
    os.makedirs(source, exist_ok=True)
    with open(os.path.join(source, "HUD.cpp"), "w") as handle:
        # IGListenerEntity.cpp가 컬럼 제한을 넘는 경로를 쓰는 식으로 경로 중간에서 리터럴 둘로 쪼갠다. 쓰인 그대로 읽으면 디렉터리 하나와 상관없는
        # 낱말이다. 에셋이 아니다.
        handle.write(
            'X = LoadObject<UTexture2D>(nullptr,\n'
            '    TEXT("/Game/Prototype/Textures/"\n'
            '        "T_HudFrame_D.T_HudFrame_D"));\n'
        )
    # 트리에 없는 패키지를 로드하는 코드 둘. 하나는 폴백이 있고 하나는 없다. 둘의 차이는 null 검사뿐이고, 리포트가 가르는 기준이 바로 그것이다.
    #
    # 보호 안 된 로드를 일부러 먼저 둔다. 두 대입이 하나의 lookbehind 윈도우 안에 있어서, 가장 가까운 대입이 아니라 첫 대입을 쓰는 분류기는
    # `Fallback` 로드에 대해 `Assumed`를 검사하고 보호된 쪽을 보호 안 됨으로 판정한다. 반대 순서로 쓰면 우연히 둘 다 맞아서 순서를 실제로
    # 검증하지 못한다.
    with open(os.path.join(source, "Absent.cpp"), "w") as handle:
        handle.write(
            'UMaterialInterface* Assumed = LoadObject<UMaterialInterface>(\n'
            '    nullptr, TEXT("/Game/Prototype/Materials/M_Gone.M_Gone"));\n'
            'UMaterialInterface* Fallback = LoadObject<UMaterialInterface>(\n'
            '    nullptr, TEXT("/Game/Prototype/Materials/M_Late.M_Late"));\n'
            'if (!Fallback)\n'
            '{\n'
            '    Fallback = KnownMaterial;\n'
            '}\n'
            'Assumed->SetScalarParameterValue(TEXT("X"), 1.0f);\n'
        )
    # 같은 없는 경로를 두 번째로 보호해서 로드한다. 신중한 호출 하나가 있다고 부주의한 호출이 안전해지지는 않으므로 이쪽은 계속 보호 안 됨으로 남아야 한다.
    with open(os.path.join(source, "AbsentAgain.cpp"), "w") as handle:
        handle.write(
            'UMaterialInterface* Careful = LoadObject<UMaterialInterface>(\n'
            '    nullptr, TEXT("/Game/Prototype/Materials/M_Gone.M_Gone"));\n'
            'if (!Careful)\n'
            '{\n'
            '    return;\n'
            '}\n'
        )
    # 로드 결과가 검사할 포인터 없이 바로 호출에 들어간다. 이것에 대해서는 증명할 수 있는 게 없고, 증명할 수 없으면 보호 안 됨으로 봐야 한다. 반대로 하면
    # 스캔이 읽지 못하는 로드가 전부 조용히 안심시킨다.
    with open(os.path.join(source, "AbsentInline.cpp"), "w") as handle:
        handle.write(
            'Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(\n'
            '    nullptr, TEXT("/Game/Prototype/Materials/M_Bare.M_Bare")));\n'
        )
    return root


def command_self_test() -> int:
    """Exercise both verdicts on a synthetic project.

    The gate that matters here -- ``--require-atlas-dropped`` -- cannot pass
    in this repository until an editor has rebuilt the print materials, so
    without this it would ship never having been seen to pass at all.
    """
    import contextlib
    import io
    import tempfile

    entries = ("T_Print_D",)
    hud = "/Game/Prototype/Textures/T_HudFrame_D"
    good_rule = hud_texture_rule(f'"{hud}.T_HudFrame_D"')
    with tempfile.TemporaryDirectory() as tmp:
        # 1. 재빌드 전: 머티리얼이 자기 텍스처를 샘플링하고, HUD 프레임을 이름으로 부르는 건 코드뿐이다.
        before = _fixture(
            os.path.join(tmp, "before"), None,
            "/Game/Prototype/Textures/T_Print_D")
        audit = run_audit(before)
        assert "/Game/Meshes/SM_Placed" in audit.cooked, \
            "a mesh the map places is not cooked; maps are not seeded as roots"
        assert [p for p, _ in code_only_assets(audit)] == [hud], \
            "a code-only asset was not reported"
        assert atlas_status(audit, entries)["still_cooked"], \
            "an atlassed texture its material still samples looks dropped"
        assert not atlas_entries_loaded_by_code(audit, entries), \
            "a texture code does not load was reported as a code load"

        # 2. 재빌드 후: 머티리얼이 페이지를 읽고 설정이 프레임을 지정한다. 지적 둘이 사라지고 텍스처가 쿠크에서 빠진다.
        after = _fixture(
            os.path.join(tmp, "after"), good_rule,
            "/Game/Prototype/Textures/T_PrintAtlas0_D")
        audit = run_audit(after)
        assert not cook_rule_problems(audit), \
            f"a well-formed rule was faulted: {cook_rule_problems(audit)}"
        assert not code_only_assets(audit), \
            "an asset named by SpecificAssets is still reported unreachable"
        assert not atlas_status(audit, entries)["still_cooked"], \
            "a texture nothing references any more still looks cooked"
        assert hud in audit.cooked, "the SpecificAssets rule was not parsed"
        # 이 규칙은 장식이 아니라 그 텍스처를 받치고 있다. 에셋 단위 규칙을 빼면 그 텍스처는 곧바로 쿠크에서 빠진다.
        holding = [
            entry for rule in rule_coverage(audit)
            for entry in rule["entries"] if entry["load_bearing"]
        ]
        assert [entry["package"] for entry in holding] == [hud], \
            "the rule was not reported as the only thing cooking the texture"

        # 2a. 트리에 없는 경로는 코드가 결과를 역참조하면 결함이고 폴백이 있으면 결정이다. 픽스처의 로드 둘은 null 검사만 다르니, 둘을 똑같이 분류한다면
        # 코드가 아니라 리터럴을 읽고 있는 것이다.
        absent = dict(missing_code_assets(audit))
        late = "/Game/Prototype/Materials/M_Late"
        gone = "/Game/Prototype/Materials/M_Gone"
        bare = "/Game/Prototype/Materials/M_Bare"
        assert set(absent) == {late, gone, bare}, \
            f"the absent code loads were not all found: {sorted(absent)}"
        assert late in audit.guarded_code_paths, \
            "a load with a null check and a fallback was called unguarded"
        assert gone not in audit.guarded_code_paths, \
            "a load nothing checks was called guarded"
        assert bare not in audit.guarded_code_paths, \
            "a load with no pointer to test was called guarded"
        assert len(absent[gone]) == 2, \
            f"a path loaded from two files listed one site: {absent[gone]}"
        # 리포트는 사람들이 읽는 유일한 화면이다. 감사가 계산하고 출력하지 않은 지적은 지적이 없는 것과 같다.
        printed = io.StringIO()
        with contextlib.redirect_stdout(printed):
            _report(audit)
        rendered = printed.getvalue()
        for marker in ("[ABSENT] " + gone, "[ABSENT_GUARDED] " + late):
            assert marker in rendered, \
                f"the report did not surface {marker}"
        # 둘 다 게이트 실패는 아니다. 없는 경로는 쿠크가 아니라 아트 패스의 일이다. 나중에 게이트를 바꾸려면 일부러 바꿔야 하도록 단언해 둔다.
        assert gate(audit, entries=entries)[0] == 0, \
            "an absent code load failed the gate"

        # 2b. 규칙이 맞아 보이는데 아무것도 잡지 못하는 모든 경우. 각각 `CookRule=AlwaysCook`과 따옴표 친 /Game 경로를 찾는 정규식은
        # 통과하는데, 그래서 정규식이 아니라 파싱을 한다.
        tampered = {
            "unparseable": good_rule[:-1],
            "unknown field": hud_texture_rule(
                f'"{hud}.T_HudFrame_D"').replace(
                    "SpecificAssets=", "SpecficAssets="),
            "misspelled cook rule": hud_texture_rule(
                f'"{hud}.T_HudFrame_D"',
                Rules="(Priority=0,ChunkId=-1,CookRule=AlwaysCok)"),
            "object name mismatch": hud_texture_rule(f'"{hud}.T_HudFrame"'),
            "asset not in the tree": hud_texture_rule(
                '"/Game/Prototype/Textures/T_Absent_D.T_Absent_D"'),
            "wrong AssetBaseClass": hud_texture_rule(
                f'"{hud}.T_HudFrame_D"',
                AssetBaseClass='"/Script/Engine.StaticMesh"'),
            "holds nothing": hud_texture_rule(""),
            "non-integer priority": hud_texture_rule(
                f'"{hud}.T_HudFrame_D"',
                Rules="(Priority=high,ChunkId=-1,CookRule=AlwaysCook)"),
            "directories not structs": hud_texture_rule(
                f'"{hud}.T_HudFrame_D"',
                Directories='("/Game/UI")'),
        }
        for name, rule_text in tampered.items():
            root = _fixture(
                os.path.join(tmp, "bad_" + name.replace(" ", "_")), rule_text,
                "/Game/Prototype/Textures/T_PrintAtlas0_D")
            audit = run_audit(root)
            assert cook_rule_problems(audit), \
                f"a rule broken by {name} was accepted"
            code, message = gate(audit, entries=entries)
            assert code == 1 and message.startswith("FAIL"), \
                f"a rule broken by {name} did not fail the gate"

        # Texture2D 규칙은 Asset Manager가 ID를 정하게 해야 쿠크가 멈추지 않는다.
        no_ids = _fixture(
            os.path.join(tmp, "bad_no_determine"), good_rule,
            "/Game/Prototype/Textures/T_PrintAtlas0_D", determine_ids=False)
        audit = run_audit(no_ids)
        assert cook_rule_problems(audit), \
            f"a Texture2D rule without {DETERMINE_ID_SETTING} was accepted"

        # 멀쩡한 규칙도 DefaultEngine.ini에 두면 언리얼은 읽지 않는다(config=Game).
        # 0.2.4까지 HUD 텍스처 8개가 이렇게 빠졌다.
        misplaced = _fixture(
            os.path.join(tmp, "bad_engine_config"), None,
            "/Game/Prototype/Textures/T_PrintAtlas0_D")
        with open(os.path.join(misplaced, "Config", "DefaultEngine.ini"), "w") as handle:
            handle.write("[/Script/Engine.AssetManagerSettings]\n" + good_rule + "\n")
        audit = run_audit(misplaced)
        assert cook_rule_problems(audit), \
            "a rule left in DefaultEngine.ini was accepted"
        code, message = gate(audit, entries=entries)
        assert code == 1 and message.startswith("FAIL"), \
            "a rule left in DefaultEngine.ini did not fail the gate"

        # 2c. 재빌드 시뮬레이션, 순방향. 에디터를 돌리기 전에는 머티리얼이 자기 텍스처를 샘플링한다. 그 엣지 하나를 페이지로 옮기면 그 텍스처만 쿠크에서 빠지고
        # 다른 건 영향이 없다.
        before_root = os.path.join(tmp, "before")
        audit = run_audit(before_root)
        result = simulate_atlas_rebuild(audit, entries)
        print_texture = f"{ATLAS_TEXTURE_ROOT}/T_Print_D"
        page = f"{ATLAS_TEXTURE_ROOT}/T_PrintAtlas0_D"
        assert result["pages"] == [page], \
            f"the manifest's page was not resolved: {result['pages']}"
        assert result["atlas_dropped"] == [print_texture], \
            f"the contracted texture did not leave the cook: {result}"
        assert not result["atlas_kept"] and not result["collateral"], \
            f"the rebuild moved more than the one edge: {result}"
        assert result["gained"] == [page], \
            f"the page did not enter the cook: {result['gained']}"

        # 2d. 재빌드가 아무것도 절약하지 못하거나 무언가를 깨뜨리는 모든 경우. 실제로 있는 모양들이다. 메시 슬롯이 텍스처를 직접 지정, 쿠크 규칙이 텍스처를
        # 덮음, 머티리얼이 실제로 샘플링하는 사진 쌍둥이, 제자리 갱신 뒤에 살아남은 아틀라스 이전 샘플러, 그 텍스처를 통해서만 닿는 패키지.
        def tamper(name, files=None, engine=None):
            root = _fixture(
                os.path.join(tmp, "sim_" + name), engine or good_rule,
                f"{ATLAS_TEXTURE_ROOT}/T_Print_D")
            for relative, body in (files or {}).items():
                path = os.path.join(root, "Content", *relative.split("/"))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as handle:
                    handle.write(body.encode("ascii"))
            return run_audit(root)

        audit = tamper("mesh_referrer", {
            "Meshes/SM_Placed.uasset": f"StaticMesh {print_texture}"})
        result = simulate_atlas_rebuild(audit, entries)
        assert result["stragglers"].get("T_Print_D") == ["/Game/Meshes/SM_Placed"], \
            "a referrer the rebuild does not touch was not reported"
        assert result["atlas_kept"] == [print_texture], \
            "a texture a mesh also names was reported as leaving the cook"

        audit = tamper("rule_cover", engine=hud_texture_rule(
            f'"{hud}.T_HudFrame_D","{print_texture}.T_Print_D"'))
        assert atlas_rule_cover(audit, entries), \
            "a cook rule covering a contracted texture was not reported"

        audit = tamper("photo_twin", {
            f"Prototype/Textures/T_Photo_Print_D.uasset": "Texture2D"})
        assert atlas_photo_shadows(audit, entries) == {
            "T_Print_D": f"{ATLAS_TEXTURE_ROOT}/T_Photo_Print_D"}, \
            "a photo twin the material would sample instead was not reported"

        audit = tamper("stale_sample", {
            "Prototype/Materials/M_Print.uasset": f"{page} {print_texture}"})
        assert atlas_stale_samples(audit, entries), \
            "a material naming both a page and its old texture was accepted"
        code, message = gate(audit, entries=entries)
        assert code == 1 and message.startswith("FAIL"), \
            "a surviving pre-atlas sampler did not fail the gate"

        audit = tamper("collateral", {
            "Prototype/Textures/T_Print_D.uasset":
                "Texture2D /Game/Meshes/SM_Orphan",
            "Meshes/SM_Orphan.uasset": "StaticMesh"})
        result = simulate_atlas_rebuild(audit, entries)
        assert result["collateral"] == ["/Game/Meshes/SM_Orphan"], \
            f"a package the rebuild orphans was not reported: {result}"

        # 2e. 아틀라스 이전 그래프에 대한 제자리 부분 패스. 이 저장소가 실제로 놓인 순서다. 패스는 페이지를 덧붙이고 옛 샘플러를 남기므로, 그것을 퇴역시키느냐가
        # 아틀라스가 뭔가 절약하느냐 페이지 하나를 공짜로 쓰느냐를 가른다.
        audit = run_audit(before_root)
        material = f"{MATERIAL_ROOT}/M_Print"
        live = {material: "T_Print_D"}
        fixed = simulate_targeted_pass(audit, live, retire=True, entries=entries)
        broken = simulate_targeted_pass(audit, live, retire=False,
                                        entries=entries)
        assert fixed["dropped"] == [print_texture] and not fixed["kept"], \
            f"retiring the sampler did not take the texture out: {fixed}"
        assert not fixed["stale"], \
            "a retired material still names the page and the texture"
        assert broken["kept"] == [print_texture] and not broken["dropped"], \
            f"the un-retired sampler let the texture go anyway: {broken}"
        assert broken["stale"], \
            "a surviving pre-atlas sampler was not seen naming both"
        assert page in broken["after"].cooked, \
            "the page did not enter the cook on a targeted pass"

        # 이미 반입한 그래프에서도 같은 결함을 재현해야 한다.
        migrated = targeted_pre_atlas_graph(fixed["after"], live, entries)
        migrated_fixed = simulate_targeted_pass(migrated, live, True, entries)
        migrated_broken = simulate_targeted_pass(migrated, live, False, entries)
        assert migrated_fixed["dropped"] == [print_texture]
        assert migrated_broken["kept"] == [print_texture]
        assert not migrated_fixed["stale"] and migrated_broken["stale"]

        # 옛 파일을 지운 저장소에서도 노드와 간선을 함께 되돌려 결함을 재현한다.
        cleaned = _replay(fixed["after"], {})
        cleaned.packages.pop(print_texture)
        cleaned.references.pop(print_texture)
        _seed_roots(cleaned)
        _close(cleaned)
        restored = targeted_pre_atlas_graph(cleaned, live, entries)
        cleaned_fixed = simulate_targeted_pass(restored, live, True, entries)
        cleaned_broken = simulate_targeted_pass(restored, live, False, entries)
        assert print_texture not in cleaned.packages and print_texture not in cleaned.references, \
            "재현용 텍스처가 실제 감사 그래프에 추가됐다"
        assert print_texture in restored.cooked, \
            "삭제된 텍스처의 교체 전 샘플러를 재현하지 못했다"
        assert cleaned_fixed["dropped"] == [print_texture] and not cleaned_fixed["kept"], \
            "옛 파일을 지운 뒤 정상 샘플러 해제를 오판했다"
        assert cleaned_broken["kept"] == [print_texture] and cleaned_broken["stale"], \
            "옛 파일을 지운 뒤 샘플러 해제 누락을 놓쳤다"
        assert gate(cleaned_broken["after"], entries=entries)[0] == 1, \
            "삭제된 옛 텍스처를 되살린 샘플러가 검사를 통과했다"

        # 재질 밖의 참조는 그대로 남아야 한다. 파일 부재를 성공으로 간주하면 안 된다.
        held_elsewhere = _replay(cleaned, {})
        held_elsewhere.references["/Game/Meshes/SM_Placed"].add(print_texture)
        held_before = targeted_pre_atlas_graph(held_elsewhere, live, entries)
        held_fixed = simulate_targeted_pass(held_before, live, True, entries)
        assert held_fixed["kept"] == [print_texture] and not held_fixed["dropped"], \
            "다른 패키지가 잡은 옛 텍스처 참조를 재현 과정에서 없앴다"

        # 2e-bis. 같은 패스를 사진 캡처가 있는 텍스처에 돌린다. 머티리얼이 계약된 텍스처 이름을 전혀 부르지 않고 캡처를 부르므로, 계약된 이름만 아는 퇴역은
        # 아무 일도 하지 않고 절약도 조용히 일어나지 않는다. 하필 누군가 일부러 촬영해 둔 에셋에서만 그렇다.
        twin = f"{ATLAS_TEXTURE_ROOT}/T_Photo_Print_D"
        captured = _fixture(
            os.path.join(tmp, "photo_pass"), good_rule, twin)
        with open(os.path.join(
                captured, "Content", "Prototype", "Textures",
                "T_Photo_Print_D.uasset"), "wb") as handle:
            handle.write(b"Texture2D")
        audit = run_audit(captured)
        assert resolved_print_texture(audit, "T_Print_D") == twin, \
            "the capture was not resolved as the texture the material samples"
        live = {material: "T_Print_D"}
        photo_fixed = simulate_targeted_pass(
            audit, live, retire=True, entries=entries)
        name_only = simulate_targeted_pass(
            audit, live, retire=True, entries=entries, photo_aware=False)
        not_retired = simulate_targeted_pass(
            audit, live, retire=False, entries=entries)
        assert photo_fixed["dropped"] == [twin] and not photo_fixed["stale"], \
            f"a photo-aware retirement did not take the capture out: {photo_fixed}"
        assert name_only["kept"] == [twin] and name_only["stale"], \
            ("retiring by the contracted name alone dropped a capture it "
             f"cannot name: {name_only}")
        assert not_retired["kept"] == [twin] and not_retired["stale"], \
            f"the un-retired capture left the cook anyway: {not_retired}"
        # 리포트 계층도 이것을 그림자로 본다. 절차 소스로 패킹한 페이지는 역시 잘못된 그림이다.
        assert atlas_photo_shadows(audit, entries) == {"T_Print_D": twin}, \
            "the capture was not reported as shadowing the contracted texture"

        # 2g. 코드와 머티리얼 사이에 갈라진 캡처 쌍. 실패하는 건 없다. 두 쪽 다 실제 텍스처이고 로드도 되는데, 표면이 월드에서와 HUD가 그릴 때 두 가지
        # 모습을 갖게 된다.
        split = tamper("photo_split", {
            f"Prototype/Textures/T_Photo_HudFrame_D.uasset": "Texture2D",
            "Prototype/Materials/M_Frame.uasset":
                f"{ATLAS_TEXTURE_ROOT}/T_Photo_HudFrame_D",
        })
        findings = photo_split_loads(split)
        assert len(findings) == 1 and findings[0]["loaded"] == hud, \
            f"a capture pair split across code and materials was missed: {findings}"
        assert findings[0]["drawn"].endswith("T_Photo_HudFrame_D"), \
            "the half the materials actually draw was misidentified"
        code, message = gate(split, entries=entries)
        assert code == 1 and message.startswith("FAIL"), \
            "a split capture pair did not fail the gate"

        # 두 쪽이 일치하는 같은 쌍은 지적이 아니고, 옆에 캡처가 없는 경로는 그냥 경로다.
        agreed = tamper("photo_agreed", {
            f"Prototype/Textures/T_Photo_HudFrame_D.uasset": "Texture2D",
            "Prototype/Materials/M_Frame.uasset": hud,
        })
        assert not photo_split_loads(agreed), \
            "a capture pair both sides agree on was reported as split"
        assert not photo_split_loads(run_audit(before_root)), \
            "a path with no capture twin was reported as split"

        # 안 쓰는 쪽은 보고하지만 살펴볼 거리로만 한다. 일치하는 픽스처에서는 양쪽 모두 절차 텍스처를 그려서, 아무도 읽지 않는 건 캡처 쪽이다.
        orphans = orphan_capture_pairs(agreed)
        assert f"{ATLAS_TEXTURE_ROOT}/T_Photo_HudFrame_D" in orphans, \
            "a half nothing references was not reported as unused"
        assert hud not in orphans, \
            "a half both sides draw was called unused"

        # 2h. 임포트를 아무것도 그리지 않는 캡처 폴더. 스캔이 무엇인지 알려 주는 건 폴더 이름뿐이라서, 잘못 분류된 폴더도 샘플링하는 게 없어질 때까지는 실재하는
        # 표면처럼 보인다.
        folders = unused_capture_folders(split)
        by_surface = {item["surface"]: item for item in folders}
        assert "Wallpaper" in by_surface, \
            "a capture folder no material draws was not reported"
        assert by_surface["Wallpaper"]["scans"] == ["Plaster003"], \
            ("the report does not say what is inside the folder: "
             f"{by_surface['Wallpaper']}")
        assert "HudFrame" not in by_surface, \
            "a capture folder a material draws was called unused"

        # 2f. 패스 목록은 빌더에서 읽어 낸다. 의존하는 형태가 그대로 있어야 한다. 읽지 못하는 것은 조용히 짧아진 목록이 아니라 예외다.
        parsed = material_passes.material_passes()
        assert any(p.env is None for p in parsed), "the full pass went missing"
        assert any(p.update_in_place and p.atlas_aware for p in parsed), \
            "no in-place atlas-aware pass was found; the parse has drifted"
        for build_pass in parsed:
            assert build_pass.materials, \
                f"{build_pass.name} parsed to no materials at all"

        # 3. 아틀라스 계약이 막으려는 충돌: 코드도 경로로 로드하는 텍스처가 페이지에 올라가 있다.
        audit = run_audit(after)
        conflicts = atlas_entries_loaded_by_code(audit, ("T_HudFrame_D",))
        assert conflicts and conflicts[0][0] == "T_HudFrame_D", \
            "an atlassed texture loaded by code was not reported"

        # 4. LFS를 받지 않은 체크아웃. 머티리얼이 포인터라서 그 텍스처가 참조되지 않은 것처럼 보인다. 이건 지적이 아니라 그래프의 구멍이고, 게이트는 실패하지
        # 말고 그렇다고 말해야 한다.
        blinded = _fixture(
            os.path.join(tmp, "blinded"), good_rule,
            "/Game/Prototype/Textures/T_Print_D")
        material = os.path.join(
            blinded, "Content", "Prototype", "Materials", "M_Print.uasset")
        with open(material, "wb") as handle:
            # LFS_POINTER_MAGIC에서 만들지 않고 직접 적는다. 상수가 깨지면 픽스처가 같이 움직이지 말고 탐지가 깨져야 하기 때문이다.
            handle.write(
                b"version https://git-lfs.github.com/spec/v1\n"
                b"oid sha256:0000000000000000000000000000000000000000"
                b"000000000000000000000000\nsize 1\n"
            )
        audit = run_audit(blinded)
        assert blind_spots(audit) == {"/Game/Prototype/Materials/M_Print"}, \
            "an unfetched cooked package was not reported as a blind spot"
        assert not atlas_status(audit, entries)["still_cooked"], \
            "the fixture no longer exercises the hole"
        code, message = gate(audit, require_atlas_dropped=True, entries=entries)
        assert code == 0 and message and message.startswith("SKIP"), \
            f"a hole in the graph was treated as a verdict: {code} {message}"

    print(
        f"PASS cook reference self-test: code-only detection, SpecificAssets "
        f"coverage and load-bearing, atlas drop before and after the material "
        f"rebuild, 5 ways the rebuild can save nothing or break something, "
        f"a targeted in-place pass three ways (retired, retired by contracted "
        f"name only against a photo capture, not retired), "
        f"a capture pair split between code and the materials, a capture "
        f"folder whose import nothing draws, "
        f"an absent path told apart from an absent path with a fallback "
        f"(nearest pointer, every site, no pointer at all), "
        f"the code-load conflict, the unfetched-LFS hole, and "
        f"{len(tampered) + 2} ways a cook rule can look right and hold nothing "
        f"(two of them a rule left in DefaultEngine.ini and a Texture2D rule "
        f"without {DETERMINE_ID_SETTING})"
    )
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="exit 1 when any finding is reported")
    parser.add_argument("--json", action="store_true",
                        help="machine-readable")
    parser.add_argument(
        "--require-atlas-dropped", action="store_true",
        help="also fail while a contracted atlas texture is still cooked; "
             "for use after the editor has rebuilt the print materials")
    parser.add_argument("--self-test", action="store_true",
                        help="run the audit against a synthetic project")
    parser.add_argument(
        "--explain-rules", action="store_true",
        help="walk the Asset Manager cook rules asset by asset and report, "
             "for each, whether the rule is what keeps it in the cook")
    parser.add_argument(
        "--simulate-rebuild", action="store_true",
        help="re-run reachability as if the editor had rebuilt the print "
             "materials, and report the whole delta of that rebuild")
    parser.add_argument(
        "--simulate-targeted", action="store_true",
        help="run each in-place IG_*_ONLY pass over the pre-atlas graph, with "
             "and without retiring the sampler it replaced")
    arguments = parser.parse_args(argv)

    if arguments.self_test:
        return command_self_test()

    audit = run_audit()
    if arguments.explain_rules:
        return command_explain_rules(audit)
    if arguments.simulate_rebuild:
        return command_simulate_rebuild(audit)
    if arguments.simulate_targeted:
        return command_simulate_targeted(audit)
    conflicts = atlas_entries_loaded_by_code(audit)
    code_only = code_only_assets(audit)
    status = atlas_status(audit)

    if arguments.json:
        print(json.dumps({
            "packages": len(audit.packages),
            "roots": sorted(audit.roots),
            "cooked": len(audit.cooked),
            "unreadable": sorted(audit.unreadable),
            "atlas_code_load": {s: sites for s, sites in conflicts},
            "code_only": {p: sites for p, sites in code_only},
            "absent": {
                p: {
                    "sites": sites,
                    "guarded": p in audit.guarded_code_paths,
                }
                for p, sites in missing_code_assets(audit)
            },
            "atlas": status,
            "cook_rules": rule_coverage(audit),
            "cook_rule_problems": [
                {"line": rule.line, "type": rule.name, "problem": problem}
                for rule, problem in cook_rule_problems(audit)
            ],
        }, indent=2))
    else:
        _report(audit)

    if not arguments.check:
        return 0

    code, message = gate(audit, arguments.require_atlas_dropped)
    if message:
        print("\n" + message)
    return code


if __name__ == "__main__":
    sys.exit(main())
