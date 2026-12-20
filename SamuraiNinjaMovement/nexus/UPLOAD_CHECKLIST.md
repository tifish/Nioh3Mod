# Nexus Mods Upload Checklist — SamuraiNinjaMovement

## Page Metadata / 页面基础信息

- **Mod Name**: `Samurai Ninja Movement`
- **Category**: `Miscellaneous` *(current Nioh 3 Nexus category `2`; use `Animation` if added later)*
- **Version**: `1.0.0`
- **Language**: `English` (bilingual EN/ZH content in description)
- **Summary** *(<= 250 chars)*:
  > Replaces Samurai sheathed walk, run, dash, and sprint animations with Ninja animations (male & female) via LooseFileLoader. Optional standing idle variant included. / 将武士收刀走路/跑步/冲刺替换为忍者动作（附可选待机站姿版）。
- **Detailed Description**: Copy from [DESCRIPTION_BBCODE.txt](DESCRIPTION_BBCODE.txt)

## Requirements / 前置依赖

- **Nexus Requirement 1**: `DLL Plugin Loader` (`https://www.nexusmods.com/nioh3/mods/49`) — Notes: `Required for Loose File Loader`
- **Nexus Requirement 2**: `Loose File Loader` (`https://www.nexusmods.com/nioh3/mods/90`) — Notes: `Required to load .g1a animation overrides`

## Files / 上传文件

1. **Main File**: `output/SamuraiNinjaMovement-1.0.0-Nexus.zip` *(build with `python SamuraiNinjaMovement/build.py --package-all --for-nexus` so Nexus API manages `source: nexus` & update checks; local/GitHub packages embed `vortex_override_instructions.json`)*
   - **File Name**: `Samurai Ninja Movement (Movement Only)`
   - **Version**: `1.0.0`
   - **File Description**:
     > Replaces Samurai sheathed walk, run, dash, and sprint with Ninja animations (male & female). Vortex & manual install ready. / 仅替换武士收刀走路、跑步、冲刺动作（男女全覆盖，支持 Vortex 与手动安装）。
2. **Optional File**: `output/SamuraiNinjaMovement-WithIdle-1.0.0-Nexus.zip`
   - **File Name**: `Samurai Ninja Movement (With Standing Idle)`
   - **Version**: `1.0.0`
   - **File Description**:
     > Standalone variant that also replaces Samurai standing idle animations with Ninja idle animations. Install this INSTEAD of the Main File. / 独立版本，在移动动作基础上额外替换男女待机站姿（与主文件二选一）。

- **Changelog (`1.0.0`)**:
  - Initial release for Nioh 3 v3.0.2.0.
  - Added Main (locomotion only) and Optional (locomotion + standing idle) Vortex-ready archives.

## Permissions & Credits / 权限与致谢

- **Asset Notice**: Uses vanilla Nioh 3 Ninja animation assets swapped onto Samurai KTIDs within the same game (compliant with Nexus Mods guidelines).
- **Credits**: `kassent` for `NIOH3-Plugin-Loader` and `LooseFileLoader`.

## Pre-Upload Verification & Media / 上传前验证与配图

- [x] Verify `<Nioh3>\logs\LooseFileLoader.log` lists `Loaded mod asset successfully:` for the replaced KTIDs.
- [x] Ready 16:9 in-game main screenshot: [screenshot_sprint.png](screenshot_sprint.png) (`1024×576`).
- [ ] Optional: record a short 5–10s comparison video / GIF (YouTube or Bilibili link embedded on Nexus page).
