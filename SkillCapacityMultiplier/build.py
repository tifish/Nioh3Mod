#!/usr/bin/env python3
"""
Build and optionally install the Nioh 3 SkillCapacityMultiplier DLL plugin.
Uses the locally installed MSVC x64 toolchain (Visual Studio BuildTools).
"""

import argparse
import glob
import json
import os
import shutil
import subprocess
import sys
import zipfile

PLUGIN_NAME = "SkillCapacityMultiplier"
PLUGIN_DISPLAY_NAME = "Skill Capacity Multiplier"
PLUGIN_VERSION = "1.0.0"
PLUGIN_AUTHOR = "Tinyfish"
GITHUB_URL = "https://github.com/tifish/Nioh3Mod"
PICTURE_URL = "https://raw.githubusercontent.com/tifish/Nioh3Mod/main/SkillCapacityMultiplier/nexus/screenshot_skills.png"
VORTEX_CATEGORY_ID = "2"  # Miscellaneous (Nioh 3 Nexus/Vortex category ID)


def build_vortex_override_instructions() -> str:
    instructions = [
        {"type": "attribute", "key": "customFileName", "value": PLUGIN_DISPLAY_NAME},
        {"type": "attribute", "key": "modName", "value": PLUGIN_DISPLAY_NAME},
        {"type": "attribute", "key": "version", "value": PLUGIN_VERSION},
        {"type": "attribute", "key": "modVersion", "value": PLUGIN_VERSION},
        {"type": "attribute", "key": "category", "value": VORTEX_CATEGORY_ID},
        {"type": "attribute", "key": "source", "value": "website"},
        {"type": "attribute", "key": "url", "value": GITHUB_URL},
        {"type": "attribute", "key": "homepage", "value": GITHUB_URL},
        {"type": "attribute", "key": "pictureUrl", "value": PICTURE_URL},
        {"type": "attribute", "key": "author", "value": PLUGIN_AUTHOR},
        {"type": "attribute", "key": "uploader", "value": PLUGIN_AUTHOR},
        {
            "type": "attribute",
            "key": "shortDescription",
            "value": (
                "Runtime DLL plugin that scales Common / Samurai / Ninja skill capacity "
                "limits (2.0x default, hot-reload INI). / 技能容量倍率插件（默认2.0倍，支持热重载）。"
            ),
        },
        {
            "type": "attribute",
            "key": "description",
            "value": (
                "Runtime DLL plugin for Nioh 3 (NIOH3-Plugin-Loader) scaling Common / Samurai / Ninja "
                "skill capacity limits with hot-reload INI support and zero save edits.\n"
                "基于 NIOH3-Plugin-Loader 的《仁王3》技能容量倍率插件（默认 2.0 倍，支持热重载）。\n"
                f"Source: {GITHUB_URL}"
            ),
        },
    ]
    return json.dumps(instructions, ensure_ascii=False, indent=2) + "\n"


def build_readme_text() -> str:
    return (
        f"SkillCapacityMultiplier v{PLUGIN_VERSION}\n"
        f"Source / 源码: {GITHUB_URL}\n"
        "\n"
        "[English]\n"
        "Scales Common / Samurai / Ninja skill capacity limits at runtime (2.0x by default).\n"
        "Requirements: DLL Plugin Loader (Nexus #49).\n"
        "Install (Vortex): Install this archive directly and deploy.\n"
        "Install (Manual): Extract plugins\\SkillCapacityMultiplier.dll and .ini into <Nioh3>\\plugins\\.\n"
        "Config: Edit plugins\\SkillCapacityMultiplier.ini (hot-reload supported).\n"
        "Log: <Nioh3>\\logs\\SkillCapacityMultiplier.log\n"
        "Uninstall: Delete both files from <Nioh3>\\plugins\\.\n"
        "\n"
        "[简体中文]\n"
        "在运行时按倍率动态放大共通 / 武士 / 忍者技能容量上限（默认 2.0 倍）。\n"
        "前置依赖：DLL Plugin Loader（Nexus #49）。\n"
        "安装（Vortex）：直接导入本压缩包并部署即可。\n"
        "安装（手动）：将 plugins\\SkillCapacityMultiplier.dll 与 .ini 解压至 <Nioh3>\\plugins\\。\n"
        "配置：编辑 plugins\\SkillCapacityMultiplier.ini（支持游戏运行中热重载）。\n"
        "日志：<Nioh3>\\logs\\SkillCapacityMultiplier.log\n"
        "卸载：删除 <Nioh3>\\plugins\\ 下的上述两个文件即可。\n"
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


def find_vcvars64() -> str:
    patterns = [
        r"C:\Program Files\Microsoft Visual Studio\*\*\VC\Auxiliary\Build\vcvars64.bat",
        r"C:\Program Files (x86)\Microsoft Visual Studio\*\*\VC\Auxiliary\Build\vcvars64.bat",
    ]
    found = []
    for pat in patterns:
        found.extend(glob.glob(pat))
    if not found:
        raise FileNotFoundError("Could not find vcvars64.bat in Visual Studio installation.")
    found.sort(reverse=True)
    return found[0]


def load_msvc_env(vcvars: str) -> dict[str, str]:
    out = subprocess.check_output(
        f'call "{vcvars}" >nul && set',
        shell=True,
        text=True,
        encoding="mbcs",
        errors="replace",
    )
    env = {}
    for line in out.splitlines():
        if "=" in line:
            k, v = line.split("=", 1)
            env[k] = v
    return env


def main() -> int:
    parser = argparse.ArgumentParser(description="Build Nioh 3 SkillCapacityMultiplier plugin")
    parser.add_argument(
        "--game-dir",
        default=detect_default_game_dir(),
        help="Nioh 3 game root directory (or set NIOH3_DIR)",
    )
    parser.add_argument("--install", action="store_true", help="Copy built DLL/INI into <game-dir>/plugins/")
    parser.add_argument("--overwrite-ini", action="store_true", help="Overwrite existing INI when installing")
    parser.add_argument(
        "--for-nexus",
        action="store_true",
        help="Omit vortex_override_instructions.json so Nexus Mods API manages metadata/updates",
    )
    args = parser.parse_args()

    mod_dir = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.dirname(mod_dir)
    src_cpp = os.path.join(mod_dir, "src", "dllmain.cpp")
    ini_src = os.path.join(mod_dir, f"{PLUGIN_NAME}.ini")
    build_dir = os.path.join(mod_dir, "build")
    out_root = os.path.join(repo_root, "output")
    os.makedirs(build_dir, exist_ok=True)
    os.makedirs(out_root, exist_ok=True)

    dll_out = os.path.join(build_dir, f"{PLUGIN_NAME}.dll")
    vcvars = find_vcvars64()
    print(f"Using MSVC environment: {vcvars}")
    msvc_env = load_msvc_env(vcvars)
    msvc_path = msvc_env.get("Path") or msvc_env.get("PATH") or ""
    cl_exe = shutil.which("cl.exe", path=msvc_path)
    if not cl_exe:
        raise FileNotFoundError("cl.exe not found in MSVC PATH after running vcvars64.bat")

    cl_args = [
        cl_exe,
        "/nologo",
        "/utf-8",
        "/D_CRT_SECURE_NO_WARNINGS",
        "/O2",
        "/MT",
        "/std:c++20",
        "/EHsc",
        "/W4",
        "/LD",
        f"/Fo{build_dir}\\",
        f"/Fe{dll_out}",
        src_cpp,
        "/link",
        "/OPT:REF",
        "/OPT:ICF",
    ]
    res = subprocess.run(cl_args, cwd=mod_dir, env=msvc_env)
    if res.returncode != 0:
        print("[ERROR] Compilation failed.", file=sys.stderr)
        return res.returncode

    if not os.path.isfile(dll_out):
        print(f"[ERROR] Output DLL missing: {dll_out}", file=sys.stderr)
        return 1

    print(f"[OK] Built: {dll_out} ({os.path.getsize(dll_out)} bytes)")

    # Package zip (plugins/ layout + bilingual README.txt & LICENSE.txt + Vortex metadata)
    zip_suffix = "-Nexus" if args.for_nexus else ""
    zip_path = os.path.join(out_root, f"{PLUGIN_NAME}-{PLUGIN_VERSION}{zip_suffix}.zip")
    license_path = os.path.join(repo_root, "LICENSE")
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.write(dll_out, arcname=os.path.join("plugins", f"{PLUGIN_NAME}.dll"))
        zf.write(ini_src, arcname=os.path.join("plugins", f"{PLUGIN_NAME}.ini"))
        zf.writestr("README.txt", build_readme_text())
        if os.path.isfile(license_path):
            zf.write(license_path, arcname="LICENSE.txt")
        if not args.for_nexus:
            zf.writestr("vortex_override_instructions.json", build_vortex_override_instructions())
    print(f"[OK] Packaged zip: {zip_path}")

    if args.install:
        plugins_dir = os.path.join(args.game_dir, "plugins")
        os.makedirs(plugins_dir, exist_ok=True)
        dst_dll = os.path.join(plugins_dir, f"{PLUGIN_NAME}.dll")
        dst_ini = os.path.join(plugins_dir, f"{PLUGIN_NAME}.ini")
        shutil.copy2(dll_out, dst_dll)
        print(f"[OK] Installed DLL: {dst_dll}")
        if args.overwrite_ini or not os.path.exists(dst_ini):
            shutil.copy2(ini_src, dst_ini)
            print(f"[OK] Installed INI: {dst_ini}")
        else:
            print(f"[INFO] Kept existing INI: {dst_ini} (use --overwrite-ini to replace)")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
