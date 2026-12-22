# SkillCapacityMultiplier / 技能容量倍率插件 (Nioh 3)

- **Nexus Mods**: [Skill Capacity Multiplier (#210)](https://www.nexusmods.com/nioh3/mods/210)

A lightweight DLL plugin for **Nioh 3** (`NIOH3-Plugin-Loader`) that scales **Common / Samurai / Ninja** skill capacity limits at runtime without modifying save files or game archives.  
基于 `NIOH3-Plugin-Loader` 的《仁王3》轻量级 DLL 插件，在运行时按倍率动态放大神社「管理技能」中的 **共通 / 武士 / 忍者** 技能容量上限，不修改存档与游戏原包。

## Features / 功能特点

- **Configurable Multiplier / 自由配置倍率**: Default `2.0x`; supports any decimal value (`0.1` ~ `100.0`) globally or per category (`Common`, `Samurai`, `Ninja`).  
  默认 `2.0` 倍，支持全局或分别设置共通 / 武士 / 忍者倍率（范围 `0.1` ~ `100.0`）。
- **Full Coverage / 全场景一致**: Hooks all 4 capacity calculation sites via unique AOB signatures (Skill Management UI, equip/unequip validation, status screen, preset preview, auto-equip).  
  通过唯一特征码（AOB）Hook 全部 4 处容量上限读取点，覆盖管理技能顶栏、装备校验、角色状态页、配置套装预览及自动装备判定。
- **Hot Reload / 热重载配置**: Edit `SkillCapacityMultiplier.ini` while the game is running and reopen the Skill Management menu to apply immediately.  
  默认开启 `HotReload=1`，游戏运行中修改 `.ini` 后重新打开技能管理菜单即刻刷新。
- **Save-Safe / 存档安全**: Runtime return-value override only; uninstalling restores vanilla capacity cleanly.  
  仅调整运行时返回值，不改写存档中的基础值与收集数，卸载即恢复原版。

## Requirements / 前置依赖

- [DLL Plugin Loader (`NIOH3-Plugin-Loader`)](https://www.nexusmods.com/nioh3/mods/49) (`dinput8.dll` + `plugins/` in `<Nioh3>\`)

## Installation & Uninstall / 安装与卸载

- **Vortex**: Install `SkillCapacityMultiplier-1.0.0.zip` directly (auto-detected as a `Plugin Mod`) and deploy.  
  在 Vortex 中直接导入 `SkillCapacityMultiplier-1.0.0.zip`（自动识别为 `Plugin Mod`）并部署。
- **Manual / 手动安装**: Extract `plugins/SkillCapacityMultiplier.dll` and `plugins/SkillCapacityMultiplier.ini` into `<Nioh3>\plugins\`.  
  将 `plugins/SkillCapacityMultiplier.dll` 与 `plugins/SkillCapacityMultiplier.ini` 解压至 `<Nioh3>\plugins\`。
- **Uninstall / 卸载**: Delete both files from `<Nioh3>\plugins\`.  
  删除 `<Nioh3>\plugins\` 下的这两个文件即可。

## Configuration / 配置说明 (`SkillCapacityMultiplier.ini`)

| Option | Default | Description / 说明 |
| --- | --- | --- |
| `Multiplier` | `2.0` | Global skill capacity multiplier (`0.1` ~ `100.0`) / 全局技能容量倍率 |
| `CommonMultiplier` | `0.0` | Common skill override (`<= 0` uses `Multiplier`) / 共通技能单独倍率 |
| `SamuraiMultiplier` | `0.0` | Samurai skill override (`<= 0` uses `Multiplier`) / 武士技能单独倍率 |
| `NinjaMultiplier` | `0.0` | Ninja skill override (`<= 0` uses `Multiplier`) / 忍者技能单独倍率 |
| `Rounding` | `floor` | Rounding mode: `floor` (向下) / `round` (四舍五入) / `ceil` (向上) |
| `MultiplyPassiveBonus` | `0` | `0`: multiply base + collected capacity then add `+3` passive / 仅放大基础与收集容量再加 `+3` 被动；`1`: multiply `+3` passive too / 连同 `+3` 被动一起放大 |
| `HotReload` | `1` | Watch `.ini` for changes at runtime (`1`=on, `0`=off) / 运行中热重载 |
| `EnableLog` | `1` | Write diagnostics to `<Nioh3>\logs\SkillCapacityMultiplier.log` / 输出运行日志 |

## Build from Source / 从源码编译

Requires Visual Studio / MSVC x64 Build Tools and Python 3.  
需要安装 Visual Studio（MSVC x64 构建工具）与 Python 3。

```powershell
# Build DLL and package output/SkillCapacityMultiplier-1.0.0.zip
python SkillCapacityMultiplier/build.py

# Build and install directly into <Nioh3>\plugins\
python SkillCapacityMultiplier/build.py --game-dir "<Nioh3>" --install
```

## Verification / 验证生效

Launch the game and inspect `<Nioh3>\logs\SkillCapacityMultiplier.log`:  
启动游戏后检查 `<Nioh3>\logs\SkillCapacityMultiplier.log`，看到以下日志即表示 4 处 Hook 全部生效：

```text
[OK] Hooked GetCapMax_WithBonus at RVA 0x...
[OK] Hooked PresetUI_Site1 at RVA 0x...
[OK] Hooked PresetUI_Site2 at RVA 0x...
[OK] Hooked AutoEquip_Site at RVA 0x...
SkillCapacityMultiplier initialized successfully.
```

## Nexus Mods Publishing / Nexus 发布资料

- [BBCode Description](nexus/DESCRIPTION_BBCODE.txt) · [Upload Checklist](nexus/UPLOAD_CHECKLIST.md)

## Credits / 致谢

- [NIOH3-Plugin-Loader](https://www.nexusmods.com/nioh3/mods/49) by kassent.

## License / 开源协议

[MIT](../LICENSE)
