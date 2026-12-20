# Nexus Mods Upload Checklist — SkillCapacityMultiplier

## Page Metadata / 页面基础信息

- **Mod Name**: `Skill Capacity Multiplier`
- **Category**: `Gameplay` (or `Cheats and God items`)
- **Version**: `1.0.0`
- **Language**: `English` (bilingual EN/ZH content in description)
- **Summary** *(<= 250 chars)*:
  > Runtime DLL plugin that scales Common, Samurai, and Ninja skill capacity limits by a configurable multiplier (1.5x default) with hot-reload INI support. No save edits. / 技能容量倍率插件（默认1.5倍，支持热重载，不改存档）。
- **Detailed Description**: Copy from [DESCRIPTION_BBCODE.txt](DESCRIPTION_BBCODE.txt)

## Requirements / 前置依赖

- **Nexus Requirement**: `DLL Plugin Loader` (`https://www.nexusmods.com/nioh3/mods/49`) — Notes: `Required to load SkillCapacityMultiplier.dll`

## Files / 上传文件

- **Main File**: `output/SkillCapacityMultiplier-1.0.0.zip`
  - **File Name**: `Skill Capacity Multiplier`
  - **Version**: `1.0.0`
  - **File Description**:
    > Main plugin package (Vortex & manual ready). Includes SkillCapacityMultiplier.dll, configurable INI (1.5x default, hot-reload enabled), README, and MIT License. / 主插件包（支持 Vortex 与手动安装，默认 1.5 倍率并开启热重载）。
- **Changelog (`1.0.0`)**:
  - Initial release for Nioh 3 v3.0.2.0.
  - Supports global and per-category (Common / Samurai / Ninja) multipliers, rounding modes (`floor`/`round`/`ceil`), passive bonus toggle, and runtime INI hot-reload.

## Permissions & Credits / 权限与致谢

- **License / Permissions**: Open-source MIT (`https://github.com/tifish/Nioh3Mod`) — allow re-use with credit.
- **Credits**: `kassent` for `NIOH3-Plugin-Loader`.

## Pre-Upload Verification & Media / 上传前验证与配图

- [ ] Launch game and verify capacity changes in Shrine -> Manage Skills (e.g. `27/27/26` -> `40/40/39` at `1.5x floor`).
- [ ] Equip skills exceeding vanilla cap, quit to title, reload save, and confirm equipped skills persist cleanly.
- [ ] Confirm `<Nioh3>\logs\SkillCapacityMultiplier.log` shows 4 `[OK]` hooks.
- [ ] Test INI hot-reload in-game.
- [ ] Capture screenshots (16:9, e.g. 1920x1080):
  1. Main banner / Before vs After skill capacity comparison (`27/27/26` -> `40/40/39`).
  2. Equipped skills exceeding vanilla capacity.
  3. `SkillCapacityMultiplier.ini` configuration preview.
