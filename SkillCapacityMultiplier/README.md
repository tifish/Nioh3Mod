# SkillCapacityMultiplier (Nioh 3 Plugin)

A lightweight DLL plugin for **Nioh 3** (`NIOH3-Plugin-Loader`) that scales **Common / Samurai / Ninja** skill capacity limits at runtime without modifying save files or game archives.

基于 `NIOH3-Plugin-Loader` 的轻量级 DLL 插件，在运行时按倍率动态放大神社「管理技能」中的 **共通 / 武士 / 忍者** 技能容量上限，不修改存档与游戏原包。

## Features

- **Configurable Multiplier**: Default `1.5x`; supports any decimal value (`0.1` ~ `100.0`) globally or per category (`Common`, `Samurai`, `Ninja`).
- **Full Coverage**: Hooks all 4 capacity calculation sites via unique AOB signatures (Skill Management UI, equip/unequip validation, status screen, preset preview, auto-equip).
- **Hot Reload**: Edit `SkillCapacityMultiplier.ini` while the game is running and reopen the Skill Management menu to apply changes immediately.
- **Save-Safe**: Only adjusts runtime return values; uninstalling restores vanilla capacity.

## Requirements

- `NIOH3-Plugin-Loader` (`dinput8.dll` + `plugins/` directory in `<Nioh3>\`)

## Installation & Uninstall

- **Vortex**: Install `SkillCapacityMultiplier-1.0.0.zip` directly (auto-detected as a `Plugin Mod`).
- **Manual**: Extract `plugins/SkillCapacityMultiplier.dll` and `plugins/SkillCapacityMultiplier.ini` into `<Nioh3>\plugins\`.
- **Uninstall**: Delete both files from `<Nioh3>\plugins\`.

## Configuration (`SkillCapacityMultiplier.ini`)

| Option | Default | Description |
| --- | --- | --- |
| `Multiplier` | `1.5` | Global skill capacity multiplier (`0.1` ~ `100.0`) / 全局倍率 |
| `CommonMultiplier` | `0.0` | Common skill override (`<= 0` uses `Multiplier`) / 共通技能单独倍率 |
| `SamuraiMultiplier` | `0.0` | Samurai skill override (`<= 0` uses `Multiplier`) / 武士技能单独倍率 |
| `NinjaMultiplier` | `0.0` | Ninja skill override (`<= 0` uses `Multiplier`) / 忍者技能单独倍率 |
| `Rounding` | `floor` | Rounding mode: `floor` / `round` / `ceil` |
| `MultiplyPassiveBonus` | `0` | `0`: multiply base + collected capacity then add `+3` passive; `1`: multiply `+3` passive too |
| `HotReload` | `1` | Watch `.ini` for changes at runtime (`1`=on, `0`=off) |
| `EnableLog` | `1` | Write diagnostics to `<Nioh3>\logs\SkillCapacityMultiplier.log` |

## Build from Source

Requires Visual Studio / MSVC x64 Build Tools and Python 3.

```powershell
# Build DLL and package output/SkillCapacityMultiplier-1.0.0.zip
python SkillCapacityMultiplier/build.py

# Build and install directly into <Nioh3>\plugins\
python SkillCapacityMultiplier/build.py --game-dir "<Nioh3>" --install
```

## Verification

Launch the game and inspect `<Nioh3>\logs\SkillCapacityMultiplier.log`:

```text
[OK] Hooked GetCapMax_WithBonus at RVA 0x...
[OK] Hooked PresetUI_Site1 at RVA 0x...
[OK] Hooked PresetUI_Site2 at RVA 0x...
[OK] Hooked AutoEquip_Site at RVA 0x...
SkillCapacityMultiplier initialized successfully.
```

## Credits

- `NIOH3-Plugin-Loader` by kassent.

## License

[MIT](../LICENSE)
