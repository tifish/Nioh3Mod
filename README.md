# Nioh 3 Mods / 仁王3 Mod 集合

Open-source mods for **Nioh 3** (Steam / PC, tested on `v3.0.2.0`).  
适用于《仁王3》（Steam / PC，已在 `v3.0.2.0` 验证）的开源 Mod 集合。

## Included Mods / 包含项目

| Mod | Type / 类型 | Summary / 简介 | Docs & Build / 文档与构建 |
| --- | --- | --- | --- |
| **SkillCapacityMultiplier** | DLL Plugin | Runtime skill capacity multiplier (`1.5x` default) with INI hot-reload / 运行时技能容量倍率插件（默认 `1.5` 倍，支持热重载） | [README](SkillCapacityMultiplier/README.md) · `python SkillCapacityMultiplier/build.py` |
| **SamuraiNinjaMovement** | Animation (`.g1a`) | Replaces Samurai sheathed locomotion with Ninja animations (optional standing idle) / 武士收刀移动动作替换为忍者动作（附可选待机站姿） | [README](SamuraiNinjaMovement/README.md) · `python SamuraiNinjaMovement/build.py --package-all` |

## Repository Structure / 目录结构

```text
Nioh3Mod/
├─ LICENSE
├─ README.md
├─ SamuraiNinjaMovement/
│  ├─ build.py          # Extract .g1a from game RDB & package archives
│  ├─ README.md
│  └─ nexus/            # Bilingual Nexus Mods description & upload checklist
└─ SkillCapacityMultiplier/
   ├─ src/              # C++20 DLL plugin source
   ├─ build.py          # Build DLL via MSVC & package release zip
   ├─ SkillCapacityMultiplier.ini
   ├─ README.md
   └─ nexus/            # Bilingual Nexus Mods description & upload checklist
```

## License / 开源协议

[MIT](LICENSE)
