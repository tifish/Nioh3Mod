# Nioh 3 Mods

Open-source mods for **Nioh 3** (Steam / PC, tested on `v3.0.2.0`).

- **SkillCapacityMultiplier** — Runtime DLL plugin that scales Common / Samurai / Ninja skill capacity caps by a configurable multiplier (`1.5x` by default) with hot-reload INI support. See [SkillCapacityMultiplier/README.md](SkillCapacityMultiplier/README.md).
- **SamuraiNinjaMovement** — Replaces Samurai sheathed walk, run, dash, and sprint animations with Ninja animations using LooseFileLoader.

---

## SamuraiNinjaMovement

### Overview

Extracts Ninja locomotion `.g1a` (G2A) assets directly from the local game archives (`package/root.rdb` + `.fdata`, `CP_HUMAN_COMMON`) and overrides the corresponding Samurai locomotion KTIDs via **LooseFileLoader** (both male and female characters). Combat stances with drawn weapons stay untouched to prevent weapon clipping.

### Animation Mapping

| Target File (Samurai KTID) | Source Asset (Ninja KTID) | Action | Frames (60fps) |
| --- | --- | --- | --- |
| `0xAAC58F35.g1a` | `0xB7B6D50E` (`#70010`) | Dash Base / 冲刺跑·基础 | 33f -> 30f |
| `0xA6B0EFF5.g1a` | `0xB3A235CE` (`#70076`) | Dash / Sprint / 冲刺跑·加速 | 65f -> 30f |
| `0x60B4072F.g1a` | `0x6160B2CE` (`#10511`) | Full-Power Run / 疾风跑 | 27f -> 25f |
| `0xD41573B6.g1a` | `0xE106B98F` (`#70020`) | Run (Male) / 普通跑步·男 | 37f -> 34f |
| `0x5A9DAEAE.g1a` | `0x678EF487` (`#70820`) | Run (Female) / 普通跑步·女 | 37f -> 34f |
| `0xFD655837.g1a` | `0x0A569E10` (`#70030`) | Walk (Male) / 走路·男 | 72f -> 72f |
| `0x83ED932F.g1a` | `0x90DED908` (`#70830`) | Walk (Female) / 走路·女 | 72f -> 72f |

### Requirements

- `NIOH3-Plugin-Loader` (`dinput8.dll`)
- `LooseFileLoader`

### Build & Install

```powershell
# Extract from local game files, package zips, and install to <Nioh3>\mods\SamuraiNinjaMovement\
python build_mod.py --game-dir "<Nioh3>" --install

# Optional: also replace Samurai standing idle animations with Ninja idle
python build_mod.py --game-dir "<Nioh3>" --include-idle --install
```

Generated archives in `output/`:
- `SamuraiNinjaMovement_Vortex.zip` (`mods/SamuraiNinjaMovement/*.g1a`) — ready for Vortex or manual extraction to `<Nioh3>\`.
- `SamuraiNinjaMovement_LFL.zip` (`SamuraiNinjaMovement/*.g1a`) — ready for Nioh3ModManager.

### Verify & Uninstall

- **Verify**: Check `<Nioh3>\logs\LooseFileLoader.log` for `Loaded mod asset successfully:` entries matching the KTIDs above.
- **Uninstall**: Remove `<Nioh3>\mods\SamuraiNinjaMovement\` (no original game files or saves are modified).

### Notes

- Human NPCs sharing `CP_HUMAN_COMMON` base locomotion may also display Ninja movement animations (visual only).
- Client-side only; recommended for single-player or co-op with consenting friends.

## License

[MIT](LICENSE)
