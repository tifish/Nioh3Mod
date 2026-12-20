# Nexus Mods Upload Checklist — SkillCapacityMultiplier

## Page Metadata / 页面基础信息

- **Mod Name**: `Skill Capacity Multiplier`
- **Category**: `Miscellaneous` *(current Nioh 3 Nexus category `2`; use `Gameplay` if added later)*
- **Version**: `1.0.0`
- **Language**: `English` (bilingual EN/ZH content in description)
- **Summary** *(<= 250 chars)*:
  > Runtime DLL plugin that scales Common, Samurai, and Ninja skill capacity limits by a configurable multiplier (2.0x default) with hot-reload INI support. No save edits. / 技能容量倍率插件（默认2.0倍，支持热重载，不改存档）。
- **Detailed Description**: Copy from [DESCRIPTION_BBCODE.txt](DESCRIPTION_BBCODE.txt)

## Requirements / 前置依赖

- **Nexus Requirement**: `DLL Plugin Loader` (`https://www.nexusmods.com/nioh3/mods/49`) — Notes: `Required to load SkillCapacityMultiplier.dll`

## Files / 上传文件

- **Main File**: `output/SkillCapacityMultiplier-1.0.0-Nexus.zip` *(build with `python SkillCapacityMultiplier/build.py --for-nexus` so Nexus API manages `source: nexus` & update checks; local/GitHub package `SkillCapacityMultiplier-1.0.0.zip` embeds `vortex_override_instructions.json`)*
  - **File Name**: `Skill Capacity Multiplier`
  - **Version**: `1.0.0`
  - **File Description**:
    > Main plugin package (Vortex & manual ready). Includes SkillCapacityMultiplier.dll, configurable INI (2.0x default, hot-reload enabled), README, and MIT License. / 主插件包（支持 Vortex 与手动安装，默认 2.0 倍率并开启热重载）。
- **Changelog (`1.0.0`)**:
  - Initial release for Nioh 3 v3.0.2.0.
  - Supports global and per-category (Common / Samurai / Ninja) multipliers, rounding modes (`floor`/`round`/`ceil`), passive bonus toggle, and runtime INI hot-reload.

## Permissions & Credits / 权限与致谢

- **License / Permissions**: Open-source MIT (`https://github.com/tifish/Nioh3Mod`) — allow re-use with credit.
- **Credits**: `kassent` for `NIOH3-Plugin-Loader`.

## Pre-Upload Verification & Media / 上传前验证与配图

- [x] Launch game and verify plugin initializes cleanly and capacity scales as configured.
- [x] Ready 16:9 in-game screenshot: [screenshot_skills.png](screenshot_skills.png) (`1024×576`).
- [ ] Optional: capture an extra screenshot showing the scaled capacity numbers bar (e.g. `54/54/52` at `2.0x`) and `SkillCapacityMultiplier.ini`.
