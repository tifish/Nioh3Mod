# 仁王3 Mod：技能容量倍率（SkillCapacityMultiplier）

基于 `NIOH3-Plugin-Loader`（`dinput8.dll`）的轻量级 DLL 插件，在运行时按设定倍率动态放大神社「管理技能」中的 **共通 / 武士 / 忍者** 技能容量上限，不修改存档与游戏原包。

## 功能特点

- **自由配置倍率**：默认 `1.5` 倍，支持任意小数倍率（如 `1.25`、`1.5`、`2.0`、`3.0`）及三类技能单独倍率。
- **全场景一致**：覆盖技能装备/卸下判定、技能列表可装备状态、神社管理技能顶栏、角色状态页、配置套装预览及自动装备判定。
- **热重载配置**：默认开启 `HotReload=1`，游戏运行中直接编辑 `.ini` 后重新打开技能管理菜单即刻刷新。
- **存档安全**：不写入游戏存档内的基础容量与收集数；卸载后直接恢复原版数值。

## 安装与卸载

- **依赖**：已安装 `NIOH3-Plugin-Loader`（游戏根目录存在 `dinput8.dll` 与 `plugins/`）。
- **安装路径**：
  - `D:\SteamLibrary\steamapps\common\Nioh3\plugins\SkillCapacityMultiplier.dll`
  - `D:\SteamLibrary\steamapps\common\Nioh3\plugins\SkillCapacityMultiplier.ini`
- **卸载**：删除上述两个文件即可。

## 配置说明（`SkillCapacityMultiplier.ini`）

| 选项 | 默认值 | 说明 |
| --- | --- | --- |
| `Multiplier` | `1.5` | 全局技能容量倍率（范围 `0.1` ~ `100.0`） |
| `CommonMultiplier` | `0.0` | 共通技能单独倍率（`<= 0` 时使用全局倍率） |
| `SamuraiMultiplier` | `0.0` | 武士技能单独倍率（`<= 0` 时使用全局倍率） |
| `NinjaMultiplier` | `0.0` | 忍者技能单独倍率（`<= 0` 时使用全局倍率） |
| `Rounding` | `floor` | 取整方式：`floor`（向下）、`round`（四舍五入）、`ceil`（向上） |
| `MultiplyPassiveBonus` | `0` | `0` 仅放大基础+收集容量再叠加 `+3` 被动；`1` 连同 `+3` 被动一起放大 |
| `HotReload` | `1` | 运行中自动检测 `.ini` 修改并重载 |
| `EnableLog` | `1` | 输出日志到 `logs\SkillCapacityMultiplier.log` |

## 重新编译与安装

```powershell
python SkillCapacityMultiplier/build.py --install
```

## 验证生效

启动游戏后检查 `D:\SteamLibrary\steamapps\common\Nioh3\logs\SkillCapacityMultiplier.log`，看到如下日志即表示 4 处 Hook 全部生效：

```text
[OK] Hooked GetCapMax_WithBonus at RVA 0x...
[OK] Hooked PresetUI_Site1 at RVA 0x...
[OK] Hooked PresetUI_Site2 at RVA 0x...
[OK] Hooked AutoEquip_Site at RVA 0x...
SkillCapacityMultiplier initialized successfully.
```
