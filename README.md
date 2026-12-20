# 仁王3 Mod 集合

本仓库包含以下《仁王3》Mod：

- **技能容量倍率插件（SkillCapacityMultiplier）**：基于 `NIOH3-Plugin-Loader` 的 DLL 插件，按倍率动态放大共通/武士/忍者技能容量上限，详见 [SkillCapacityMultiplier/README.md](SkillCapacityMultiplier/README.md)。
- **武士跑步/走路动作替换为忍者动作（SamuraiNinjaMovement）**：见下方说明。

---

## 武士跑步/走路动作替换为忍者动作

利用已安装的 **LooseFileLoader** 插件，将武士风格（收刀/常驻自由移动）的走路、跑步、冲刺动作无缝替换为忍者风格的对应动作（同时覆盖男性与女性角色）。

## 替换映射表

所有动画均直接提取自本机 `package/root.rdb` + `.fdata` 中的 `CP_HUMAN_COMMON` 玩家通用动作库（骨骼 ID 完全兼容，无需修改 `.rdb` 封包）：

| 目标文件（武士 KTID） | 来源动作（忍者 KTID） | 动作说明 | 帧数变化 (60fps) |
| --- | --- | --- | --- |
| `0xAAC58F35.g1a` | `0xB7B6D50E` (`#70010`) | 冲刺跑·基础 (Dash Base) | 33f → 30f |
| `0xA6B0EFF5.g1a` | `0xB3A235CE` (`#70076`) | 冲刺跑·加速 (Dash / Sprint) | 65f → 30f |
| `0x60B4072F.g1a` | `0x6160B2CE` (`#10511`) | 疾风跑/极速冲刺 (Full-Power Run) | 27f → 25f |
| `0xD41573B6.g1a` | `0xE106B98F` (`#70020`) | 普通跑步·男 | 37f → 34f |
| `0x5A9DAEAE.g1a` | `0x678EF487` (`#70820`) | 普通跑步·女 | 37f → 34f |
| `0xFD655837.g1a` | `0x0A569E10` (`#70030`) | 走路·男 | 72f → 72f |
| `0x83ED932F.g1a` | `0x90DED908` (`#70830`) | 走路·女 | 72f → 72f |

## 安装与卸载

- **已安装路径**：`D:\SteamLibrary\steamapps\common\Nioh3\mods\SamuraiNinjaMovement\`
- **打包文件**：`output/SamuraiNinjaMovement_LFL.zip`（可用于 Nioh3ModManager / Vortex 导入）
- **卸载**：直接删除 `D:\SteamLibrary\steamapps\common\Nioh3\mods\SamuraiNinjaMovement\` 文件夹即可，不会改动任何原版游戏档案。

## 重新生成 / 可选扩展

```powershell
# 重新提取并安装（仅走路/跑步/冲刺）
python build_mod.py --install

# 如果也想把武士待机站姿替换成忍者站姿：
python build_mod.py --include-idle --install
```

## 验证是否生效

进入游戏后，查看 `D:\SteamLibrary\steamapps\common\Nioh3\logs\LooseFileLoader.log`，应能看到如下日志（表明 5 个 `.g1a` 动作文件已被正确拦截加载）：

```text
Loaded mod asset successfully: 0xAAC58F35 | ...
Loaded mod asset successfully: 0xD41573B6 | ...
Loaded mod asset successfully: 0x5A9DAEAE | ...
Loaded mod asset successfully: 0xFD655837 | ...
Loaded mod asset successfully: 0x83ED932F | ...
```

## 注意事项

1. **适用范围**：替换的是常驻自由移动（收刀状态下的走路、跑步、冲刺跑，以及非武器锁定前走/前跑）。拔刀战斗架势（上/中/下段持武器移动）仍保留各武器的独立持械动作，避免大太刀/长枪等武士武器出现穿模或手部错位。
2. **关于 NPC**：若部分人形 NPC 共用 `CP_HUMAN_COMMON` 基础走跑动作，他们的收刀走跑也可能同步变为忍者动作（纯视觉效果，不影响判定或存档）。
3. **联机安全**：仅在本地客户端替换动画资源，建议单机或与朋友联机时使用。
