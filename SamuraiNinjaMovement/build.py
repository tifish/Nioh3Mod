#!/usr/bin/env python3
"""
Nioh 3 Mod Builder: Replace Samurai Walk / Run / Sprint animations with Ninja animations.

Extracts the Ninja locomotion G2A assets directly from the local Steam Nioh 3 RDB/FDATA
packages and writes LooseFileLoader override files (.g1a) targeting the corresponding
Samurai locomotion KTIDs.
"""

import argparse
import hashlib
import json
import os
import shutil
import struct
import sys
import zipfile
import zlib

MOD_NAME = "SamuraiNinjaMovement"
MOD_DISPLAY_NAME = "Samurai Ninja Movement"
MOD_VERSION = "1.0.0"
MOD_AUTHOR = "Tinyfish"
GITHUB_URL = "https://github.com/tifish/Nioh3Mod"
PICTURE_URL = "https://raw.githubusercontent.com/tifish/Nioh3Mod/main/SamuraiNinjaMovement/nexus/screenshot_sprint.png"
VORTEX_CATEGORY_ID = "2"  # Miscellaneous (Nioh 3 Nexus/Vortex category ID)


def build_vortex_override_instructions(include_idle: bool) -> str:
    variant = "With Standing Idle" if include_idle else "Movement Only"
    display = f"{MOD_DISPLAY_NAME} ({variant})" if include_idle else MOD_DISPLAY_NAME
    instructions = [
        {"type": "attribute", "key": "customFileName", "value": display},
        {"type": "attribute", "key": "modName", "value": MOD_DISPLAY_NAME},
        {"type": "attribute", "key": "version", "value": MOD_VERSION},
        {"type": "attribute", "key": "modVersion", "value": MOD_VERSION},
        {"type": "attribute", "key": "variant", "value": variant},
        {"type": "attribute", "key": "category", "value": VORTEX_CATEGORY_ID},
        {"type": "attribute", "key": "source", "value": "website"},
        {"type": "attribute", "key": "url", "value": GITHUB_URL},
        {"type": "attribute", "key": "homepage", "value": GITHUB_URL},
        {"type": "attribute", "key": "pictureUrl", "value": PICTURE_URL},
        {"type": "attribute", "key": "author", "value": MOD_AUTHOR},
        {"type": "attribute", "key": "uploader", "value": MOD_AUTHOR},
        {
            "type": "attribute",
            "key": "shortDescription",
            "value": (
                "Replaces Samurai sheathed walk/run/dash/sprint animations with Ninja animations "
                "(LooseFileLoader). / 将武士收刀移动动作替换为忍者动作。"
            ),
        },
        {
            "type": "attribute",
            "key": "description",
            "value": (
                f"Samurai Ninja Movement ({variant}) for Nioh 3 via LooseFileLoader.\n"
                "通过 LooseFileLoader 将武士收刀走路、跑步、冲刺动作替换为忍者动作。\n"
                f"Source: {GITHUB_URL}"
            ),
        },
    ]
    return json.dumps(instructions, ensure_ascii=False, indent=2) + "\n"


def build_readme_text(include_idle: bool) -> str:
    variant_en = "With Standing Idle" if include_idle else "Movement Only (Walk / Run / Dash / Sprint)"
    variant_zh = "含待机站姿版" if include_idle else "仅移动动作版（走路 / 跑步 / 冲刺）"
    return (
        f"SamuraiNinjaMovement v{MOD_VERSION} ({variant_en} / {variant_zh})\n"
        f"Source / 源码: {GITHUB_URL}\n"
        "\n"
        "[English]\n"
        "Replaces Samurai sheathed locomotion animations with Ninja animations via LooseFileLoader.\n"
        "Requirements: DLL Plugin Loader (Nexus #49) + Loose File Loader (Nexus #90).\n"
        "Install (Vortex): Install this archive directly and deploy.\n"
        "Install (Manual): Extract the 'mods' folder into your Nioh 3 game directory.\n"
        "Uninstall: Remove <Nioh3>\\mods\\SamuraiNinjaMovement\\.\n"
        "\n"
        "[简体中文]\n"
        "通过 LooseFileLoader 将武士收刀状态下的移动动作替换为忍者动作。\n"
        "前置依赖：DLL Plugin Loader（Nexus #49）+ Loose File Loader（Nexus #90）。\n"
        "安装（Vortex）：直接导入本压缩包并部署即可。\n"
        "安装（手动）：将压缩包内的 mods 文件夹解压至《仁王3》游戏根目录。\n"
        "卸载：删除 <Nioh3>\\mods\\SamuraiNinjaMovement\\ 即可。\n"
    )


def detect_default_game_dir() -> str:
    env_dir = os.environ.get("NIOH3_DIR")
    if env_dir:
        return env_dir
    candidates = [
        r"C:\Program Files (x86)\Steam\steamapps\common\Nioh3",
        r"D:\SteamLibrary\steamapps\common\Nioh3",
        r"E:\SteamLibrary\steamapps\common\Nioh3",
    ]
    for path in candidates:
        if os.path.isdir(path):
            return path
    return candidates[0]

# Mapping: (target_samurai_ktid, source_ninja_ktid, description, category)
LOCOMOTION_SWAPS = [
    (0xAAC58F35, 0xB7B6D50E, "冲刺跑·基础 (Dash Base, #00010 <- #70010)", "move"),
    (0xA6B0EFF5, 0xB3A235CE, "冲刺跑·加速 (Dash/Sprint, #00076 <- #70076)", "move"),
    (0x60B4072F, 0x6160B2CE, "疾风跑/极速冲刺 (Full-Power Run, #10510 <- #10511)", "move"),
    (0xD41573B6, 0xE106B98F, "普通跑步·男 (Run Male, #00020 <- #70020)", "move"),
    (0x5A9DAEAE, 0x678EF487, "普通跑步·女 (Run Female, #00820 <- #70820)", "move"),
    (0xFD655837, 0x0A569E10, "走路·男 (Walk Male, #00030 <- #70030)", "move"),
    (0x83ED932F, 0x90DED908, "走路·女 (Walk Female, #00830 <- #70830)", "move"),
]

IDLE_SWAPS = [
    (0x8175AAB4, 0x8E66F08D, "待机站姿·男 (Idle Male, #00000 <- #70000)", "idle"),
    (0x07FDE5AC, 0x14EF2B85, "待机站姿·女 (Idle Female, #00800 <- #70800)", "idle"),
]


class RDBReader:
    def __init__(self, pkg_dir: str):
        self.pkg_dir = pkg_dir
        self.rdx = {}
        self.entries = {}
        self._load_rdx(os.path.join(pkg_dir, "root.rdx"))
        self._load_rdb(os.path.join(pkg_dir, "root.rdb"))

    def _load_rdx(self, path: str) -> None:
        with open(path, "rb") as f:
            data = f.read()
        for off in range(0, len(data), 8):
            idx, _unk, fhash = struct.unpack_from("<HHI", data, off)
            self.rdx[idx] = fhash

    def _load_rdb(self, path: str) -> None:
        with open(path, "rb") as f:
            magic, hdr_size, _unk, count, _dir_ktid, _p = struct.unpack("<8sIIII8s", f.read(32))
            if magic != b"_DRK0000":
                raise ValueError(f"Unexpected RDB magic: {magic!r}")
            f.seek(hdr_size)
            for _ in range(count):
                emagic, esize, strsize, fsize, _etype, ktid, typeid, flags = struct.unpack(
                    "<8sQQQIIII", f.read(48)
                )
                rest = f.read(esize - 48)
                pad = (4 - (f.tell() % 4)) % 4
                if pad:
                    f.seek(pad, 1)
                loc = rest[-strsize:] if strsize > 0 else b""
                self.entries[ktid] = (typeid, fsize, flags, loc)

    @staticmethod
    def _parse_loc(loc: bytes):
        if len(loc) == 13:
            _b0, _b1, off, csize, fidx, _b12 = struct.unpack("<BBIIHB", loc)
            return off, csize, fidx
        if len(loc) == 17:
            _b0, _b1, hi, lo, csize, fidx, _b16 = struct.unpack("<BBIIIHB", loc)
            return ((hi & 0x7FFFFFFF) << 32) | lo, csize, fidx
        raise ValueError(f"Unsupported RDB location length: {len(loc)}")

    def extract_asset(self, ktid: int) -> bytes:
        if ktid not in self.entries:
            raise KeyError(f"KTID 0x{ktid:08X} not found in root.rdb")
        typeid, _fsize, _flags, loc = self.entries[ktid]
        off, csize, fidx = self._parse_loc(loc)
        fhash = self.rdx[fidx]
        fdata_path = os.path.join(self.pkg_dir, f"0x{fhash:08x}.fdata")
        with open(fdata_path, "rb") as fp:
            fp.seek(off)
            raw = fp.read(csize)
        if raw[:8] != b"IDRK0000":
            raise ValueError(f"Expected IDRK0000 at 0x{off:x} in {fdata_path}")
        _em, esize, pay_size, dfsize, _et, dktid, _dt, dflags = struct.unpack_from(
            "<8sQQQIIII", raw, 0
        )
        if dktid != ktid:
            raise ValueError(f"KTID mismatch: expected 0x{ktid:08X}, got 0x{dktid:08X}")
        data_start = esize - pay_size
        if dflags & 0x100000:
            out = bytearray()
            pos = data_start
            while len(out) < dfsize and pos + 4 <= len(raw):
                cz = struct.unpack_from("<I", raw, pos)[0]
                pos += 4
                if cz == 0 or pos + cz > len(raw):
                    break
                out.extend(zlib.decompress(raw[pos : pos + cz]))
                pos += cz
            if len(out) != dfsize:
                raise ValueError(
                    f"Decompressed size mismatch for 0x{ktid:08X}: {len(out)} != {dfsize}"
                )
            return bytes(out)
        return raw[data_start : data_start + dfsize]


def check_g2a(data: bytes, ktid: int):
    if data[:4] != b"_A2G":
        raise ValueError(f"Asset 0x{ktid:08X} is not a G2A animation (magic={data[:8]!r})")
    fsize, fps, tinfo = struct.unpack_from("<IfI", data, 8)
    frames = tinfo & 0xFFFF
    bones = tinfo >> 20
    return fsize, fps, frames, bones


def check_mod_conflicts(mods_dir: str, target_ktids: set[int], own_folder: str) -> list[str]:
    conflicts = []
    if not os.path.isdir(mods_dir):
        return conflicts
    for root, _dirs, files in os.walk(mods_dir):
        if os.path.abspath(root).startswith(os.path.abspath(own_folder)):
            continue
        for fname in files:
            stem = os.path.splitext(fname)[0]
            if stem.lower().startswith("0x"):
                try:
                    val = int(stem, 16)
                    if val in target_ktids:
                        conflicts.append(os.path.join(root, fname))
                except ValueError:
                    pass
    return conflicts


def main() -> int:
    mod_dir = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.dirname(mod_dir)

    parser = argparse.ArgumentParser(description="Build Nioh 3 Samurai->Ninja movement mod")
    parser.add_argument(
        "--game-dir",
        default=detect_default_game_dir(),
        help="Path to Nioh3 Steam directory (or set NIOH3_DIR)",
    )
    parser.add_argument(
        "--out-dir",
        default=os.path.join(repo_root, "output"),
        help="Output directory for generated mod files and zip",
    )
    parser.add_argument(
        "--include-idle",
        action="store_true",
        help="Also replace Samurai standing idle animations with Ninja idle animations",
    )
    parser.add_argument(
        "--package-all",
        action="store_true",
        help="Build both release archives (Main + Optional WithIdle) in output/",
    )
    parser.add_argument(
        "--install",
        action="store_true",
        help="Copy built mod directly into <game-dir>/mods/SamuraiNinjaMovement/",
    )
    parser.add_argument(
        "--for-nexus",
        action="store_true",
        help="Omit vortex_override_instructions.json so Nexus Mods API manages metadata/updates",
    )
    args = parser.parse_args()

    pkg_dir = os.path.join(args.game_dir, "package")
    if not os.path.isfile(os.path.join(pkg_dir, "root.rdb")):
        print(f"[ERROR] root.rdb not found in {pkg_dir}", file=sys.stderr)
        return 1

    license_path = os.path.join(repo_root, "LICENSE")

    print(f"Reading RDB index from: {pkg_dir}")
    rdb = RDBReader(pkg_dir)

    def build_variant(include_idle: bool, install_this: bool) -> None:
        swaps = list(LOCOMOTION_SWAPS)
        if include_idle:
            swaps.extend(IDLE_SWAPS)

        folder_name = f"{MOD_NAME}_WithIdle" if include_idle and args.package_all else MOD_NAME
        mod_out_dir = os.path.join(args.out_dir, folder_name)
        if os.path.isdir(mod_out_dir):
            shutil.rmtree(mod_out_dir)
        os.makedirs(mod_out_dir, exist_ok=True)

        written = []
        for target_ktid, src_ktid, desc, _cat in swaps:
            src_bytes = rdb.extract_asset(src_ktid)
            tgt_bytes = rdb.extract_asset(target_ktid)
            _, fps_s, fr_s, b_s = check_g2a(src_bytes, src_ktid)
            _, fps_t, fr_t, b_t = check_g2a(tgt_bytes, target_ktid)

            out_name = f"0x{target_ktid:08X}.g1a"
            out_path = os.path.join(mod_out_dir, out_name)
            with open(out_path, "wb") as f:
                f.write(src_bytes)

            md5 = hashlib.md5(src_bytes).hexdigest()[:10]
            print(
                f"  [OK] {out_name} <- 0x{src_ktid:08X} | {desc} | "
                f"orig({fr_t}f,{b_t}b) -> ninja({fr_s}f,{b_s}b, {len(src_bytes)}B, md5={md5})"
            )
            written.append((out_name, out_path))

        readme_txt = build_readme_text(include_idle)
        suffix = "-WithIdle" if include_idle else ""
        nexus_suffix = "-Nexus" if args.for_nexus else ""
        # Release zip for Vortex / manual extract (mods/<MOD_NAME>/*.g1a)
        release_zip = os.path.join(args.out_dir, f"{MOD_NAME}{suffix}-{MOD_VERSION}{nexus_suffix}.zip")
        with zipfile.ZipFile(release_zip, "w", zipfile.ZIP_DEFLATED) as zf:
            for out_name, out_path in written:
                zf.write(out_path, arcname=os.path.join("mods", MOD_NAME, out_name))
            zf.writestr("README.txt", readme_txt)
            if os.path.isfile(license_path):
                zf.write(license_path, arcname="LICENSE.txt")
            if not args.for_nexus:
                zf.writestr(
                    "vortex_override_instructions.json",
                    build_vortex_override_instructions(include_idle),
                )
        print(f"Packaged Nexus/Vortex zip: {release_zip}")

        # LooseFileLoader-ready zip archive (for Nioh3ModManager)
        lfl_zip = os.path.join(args.out_dir, f"{MOD_NAME}{suffix}_LFL.zip")
        with zipfile.ZipFile(lfl_zip, "w", zipfile.ZIP_DEFLATED) as zf:
            for out_name, out_path in written:
                zf.write(out_path, arcname=os.path.join(MOD_NAME, out_name))
        print(f"Packaged LFL zip: {lfl_zip}")

        if install_this:
            mods_dir = os.path.join(args.game_dir, "mods")
            install_dir = os.path.join(mods_dir, MOD_NAME)
            conflicts = check_mod_conflicts(mods_dir, {t for t, _, _, _ in swaps}, install_dir)
            if conflicts:
                print("[WARN] Conflicting files found in mods/:")
                for c in conflicts:
                    print("  ", c)
            if os.path.isdir(install_dir):
                shutil.rmtree(install_dir)
            shutil.copytree(mod_out_dir, install_dir)
            print(f"Installed mod to: {install_dir}")

    if args.package_all:
        print("\n--- Building Main Package (Movement Only) ---")
        build_variant(include_idle=False, install_this=args.install and not args.include_idle)
        print("\n--- Building Optional Package (With Standing Idle) ---")
        build_variant(include_idle=True, install_this=args.install and args.include_idle)
    else:
        build_variant(include_idle=args.include_idle, install_this=args.install)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
