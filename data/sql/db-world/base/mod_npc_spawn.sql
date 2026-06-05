-- mod-npc-spawn: table that drives the .npc<helper> temp-summon commands.
-- Edit rows then `.npcspawn reload` (live) to retarget/enable/disable existing
-- commands. Adding a new command name needs a worldserver restart.
CREATE TABLE IF NOT EXISTS `mod_npc_spawn` (
  `command`         VARCHAR(32)      NOT NULL,
  `npc_entry`       INT UNSIGNED     NOT NULL,
  `despawn_seconds` INT UNSIGNED     NOT NULL DEFAULT 300,
  `security`        TINYINT UNSIGNED NOT NULL DEFAULT 2,
  `enabled`         TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `comment`         VARCHAR(128)     NOT NULL DEFAULT '',
  PRIMARY KEY (`command`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT IGNORE INTO `mod_npc_spawn`
  (`command`, `npc_entry`, `despawn_seconds`, `security`, `comment`) VALUES
  ('npcbuff',     601016, 300, 2, 'Buffmaster Hasselhoof (buffer)'),
  ('npcarena',    999991, 300, 2, 'Arena Battlemaster 1v1'),
  ('npcemblem',   100000, 300, 2, 'Emblem Transfer'),
  ('npcreset',    300000, 300, 2, 'Instance Reset'),
  ('npcbeast',    601026, 300, 2, 'Beastmaster'),
  ('npcfreepro',  199999, 300, 2, 'Free Professions'),
  ('npcvweapon',  900000, 300, 2, 'Weapon Visual'),
  ('npcallmount', 601014, 300, 2, 'All Mounts'),
  ('npcenchant',  601015, 300, 2, 'Enchanter'),
  ('npclottery',  601020, 300, 2, 'Gambler'),
  ('npctalent',    55009, 300, 2, 'Talent Template'),
  ('npcracial',    98888, 300, 2, 'Racial Trait Swap'),
  ('npcbank',     290011, 300, 2, 'Reagent Bank'),
  ('npcservice',   55002, 300, 2, 'Services');
