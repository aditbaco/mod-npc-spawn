# mod-npc-spawn

A small [AzerothCore](https://www.azerothcore.org) module that adds GM
convenience commands to **temporarily** summon helper NPCs at your location.

The summoned NPC is a `TempSummon` — it auto-despawns after a configurable time
and is **never written to the `creature` table** (unlike `.npc add`, which
creates a permanent spawn).

## Features

- One command per helper NPC, e.g. `.npcbuff`, `.npcenchant`, `.npcbank` …
- **Fully table-driven**: the command word, NPC entry, despawn time, required
  security level and an enable flag all live in the `mod_npc_spawn` world-DB
  table. No recompile needed to retarget a command.
- Live reload of mappings with `.npcspawn reload` (no restart for entry/despawn/
  enable changes; only adding a brand-new command *name* needs a restart).
- `.npcspawn list` prints every registered command and its target entry.

## Installation

1. Drop `mod-npc-spawn` into your `modules/` directory.
2. Recompile AzerothCore (`MODULES=static`).
3. Copy `conf/mod_npc_spawn.conf.dist` → `mod_npc_spawn.conf` (optional; only the
   master `NpcSpawn.Enable` toggle lives there).
4. Start the worldserver. The `mod_npc_spawn` table and its default rows are
   created automatically by the DB updater.

## Configuration

Everything except the master enable switch is configured in the **`mod_npc_spawn`**
world-DB table:

| column | meaning |
|--------|---------|
| `command` | command word, e.g. `npcbuff` → typed in-game as `.npcbuff` |
| `npc_entry` | `creature_template` entry to temp-summon |
| `despawn_seconds` | seconds before the temp NPC auto-despawns |
| `security` | minimum security level (0=Player, 1=Moderator, 2=GameMaster, 3=Administrator) |
| `enabled` | 1/0 toggle |
| `comment` | free-text label |

After editing rows, run `.npcspawn reload` in-game to apply changes to existing
commands. Adding a new `command` name requires a worldserver restart so the new
command can register.

> **Note on entries:** the default rows reference helper NPCs from common
> AzerothCore modules (buffer, enchanter, beastmaster, etc.). Adjust `npc_entry`
> to match the entries on *your* server.

## Commands

Each command temp-summons the helper NPC from the corresponding module. The
default entries assume these modules are installed on your server — install the
ones you want and adjust `npc_entry` to match your entries.

| Command | Helper | Source module |
|---------|--------|---------------|
| `.npcbuff` | Buffer | [azerothcore/mod-npc-buffer](https://github.com/azerothcore/mod-npc-buffer) |
| `.npcarena` | Arena Battlemaster 1v1 | [azerothcore/mod-1v1-arena](https://github.com/azerothcore/mod-1v1-arena) |
| `.npcemblem` | Emblem Transfer | [azerothcore/mod-emblem-transfer](https://github.com/azerothcore/mod-emblem-transfer) |
| `.npcreset` | Instance Reset | [azerothcore/mod-instance-reset](https://github.com/azerothcore/mod-instance-reset) |
| `.npcbeast` | Beastmaster | [azerothcore/mod-npc-beastmaster](https://github.com/azerothcore/mod-npc-beastmaster) |
| `.npcfreepro` | Free Professions | [azerothcore/mod-npc-free-professions](https://github.com/azerothcore/mod-npc-free-professions) |
| `.npcvweapon` | Weapon Visual | [azerothcore/mod-weapon-visual](https://github.com/azerothcore/mod-weapon-visual) |
| `.npcallmount` | All Mounts | [azerothcore/mod-npc-all-mounts](https://github.com/azerothcore/mod-npc-all-mounts) |
| `.npcenchant` | Enchanter | [azerothcore/mod-npc-enchanter](https://github.com/azerothcore/mod-npc-enchanter) |
| `.npclottery` | Gambler | [azerothcore/mod-npc-gambler](https://github.com/azerothcore/mod-npc-gambler) |
| `.npctalent` | Talent Template | [azerothcore/mod-npc-talent-template](https://github.com/azerothcore/mod-npc-talent-template) |
| `.npcracial` | Racial Trait Swap | [azerothcore/mod-racial-trait-swap](https://github.com/azerothcore/mod-racial-trait-swap) |
| `.npcbank` | Reagent Bank | [ZhengPeiRu21/mod-reagent-bank](https://github.com/ZhengPeiRu21/mod-reagent-bank) |
| `.npcservice` | Services | [azerothcore/mod-npc-services](https://github.com/azerothcore/mod-npc-services) |
| `.npcspawn reload` | Reload table mappings (admin) | — |
| `.npcspawn list` | List registered commands (admin) | — |

> The helper modules above are independent projects by their respective authors;
> mod-npc-spawn only summons their NPCs and does not bundle or modify them.

## License

Released under the [GNU AGPL v3](LICENSE) license, consistent with AzerothCore.
