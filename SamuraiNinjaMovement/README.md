# SamuraiNinjaMovement / 武士移动动作替换为忍者动作 (Nioh 3)

- **Nexus Mods**: [Samurai Ninja Movement (#211)](https://www.nexusmods.com/nioh3/mods/211)

Replaces **Samurai Style** sheathed walk, run, dash, and sprint animations with **Ninja Style** animations via **LooseFileLoader** (male & female). Combat stances with drawn weapons remain untouched to prevent weapon clipping.  
通过 **LooseFileLoader** 将武士风格收刀状态下的走路、跑步、冲刺动作替换为忍者动作（同时覆盖男/女角色）。拔刀战斗架势保持原版，避免武器穿模。

## Animation Mapping / 动作替换映射表

Assets are extracted directly from local game archives (`package/root.rdb` + `.fdata`, `CP_HUMAN_COMMON`).  
所有动画均直接提取自本地游戏资源包（`package/root.rdb` + `.fdata` 中的 `CP_HUMAN_COMMON` 动作库）：

| Target File (Samurai KTID) | Source Asset (Ninja KTID) | Action / 动作说明 | Frames (60fps) |
| --- | --- | --- | --- |
| `0xAAC58F35.g1a` | `0xB7B6D50E` (`#70010`) | Dash Base / 冲刺跑·基础 | 33f -> 30f |
| `0xA6B0EFF5.g1a` | `0xB3A235CE` (`#70076`) | Dash / Sprint / 冲刺跑·加速 | 65f -> 30f |
| `0x60B4072F.g1a` | `0x6160B2CE` (`#10511`) | Full-Power Run / 疾风跑 | 27f -> 25f |
| `0xD41573B6.g1a` | `0xE106B98F` (`#70020`) | Run (Male) / 普通跑步·男 | 37f -> 34f |
| `0x5A9DAEAE.g1a` | `0x678EF487` (`#70820`) | Run (Female) / 普通跑步·女 | 37f -> 34f |
| `0xFD655837.g1a` | `0x0A569E10` (`#70030`) | Walk (Male) / 走路·男 | 72f -> 72f |
| `0x83ED932F.g1a` | `0x90DED908` (`#70830`) | Walk (Female) / 走路·女 | 72f -> 72f |
| `0x8175AAB4.g1a` *(Optional)* | `0x8E66F08D` (`#70000`) | Idle (Male) / 待机站姿·男（可选） | 101f -> 101f |
| `0x07FDE5AC.g1a` *(Optional)* | `0x14EF2B85` (`#70800`) | Idle (Female) / 待机站姿·女（可选） | 101f -> 101f |

## Requirements / 前置依赖

- [DLL Plugin Loader (`NIOH3-Plugin-Loader`)](https://www.nexusmods.com/nioh3/mods/49)
- [Loose File Loader](https://www.nexusmods.com/nioh3/mods/90)

## Installation & Uninstall / 安装与卸载

- **Vortex**: Install `SamuraiNinjaMovement-1.0.0.zip` (or `SamuraiNinjaMovement-WithIdle-1.0.0.zip`) directly and deploy.  
  使用 Vortex 直接导入并部署上述压缩包。
- **Manual / 手动安装**: Extract `mods/SamuraiNinjaMovement/` into `<Nioh3>\`.  
  将压缩包内的 `mods/SamuraiNinjaMovement/` 解压至游戏根目录 `<Nioh3>\`。
- **Uninstall / 卸载**: Delete `<Nioh3>\mods\SamuraiNinjaMovement\`. No game archives or save files are modified.  
  删除 `<Nioh3>\mods\SamuraiNinjaMovement\` 即可，不改动原版档案与存档。

## Build from Local Game Files / 从本地游戏提取构建

```powershell
# Build both release archives (Main + Optional WithIdle) into output/
python SamuraiNinjaMovement/build.py --package-all

# Build and install directly into <Nioh3>\mods\SamuraiNinjaMovement\
python SamuraiNinjaMovement/build.py --game-dir "<Nioh3>" --install

# Include Ninja standing idle animations
python SamuraiNinjaMovement/build.py --game-dir "<Nioh3>" --include-idle --install
```

## Verification / 验证生效

Check `<Nioh3>\logs\LooseFileLoader.log` after launching the game for `Loaded mod asset successfully:` entries matching the target KTIDs above.  
进入游戏后查看 `<Nioh3>\logs\LooseFileLoader.log`，确认上述 KTID 均出现 `Loaded mod asset successfully:` 日志。

## Notes / 注意事项

- Human NPCs sharing `CP_HUMAN_COMMON` base locomotion may also use Ninja animations (visual only). / 共用 `CP_HUMAN_COMMON` 动作库的人形 NPC 也可能同步变为忍者移动动作（仅视觉效果）。
- Client-side only; recommended for single-player or co-op with consenting friends. / 仅本地客户端生效，建议单机或与知情好友联机使用。

## Nexus Mods Publishing / Nexus 发布资料

- [BBCode Description](nexus/DESCRIPTION_BBCODE.txt) · [Upload Checklist](nexus/UPLOAD_CHECKLIST.md)

## Credits / 致谢

- [NIOH3-Plugin-Loader](https://www.nexusmods.com/nioh3/mods/49) & [Loose File Loader](https://www.nexusmods.com/nioh3/mods/90) by kassent.

## License / 开源协议

[MIT](../LICENSE)
