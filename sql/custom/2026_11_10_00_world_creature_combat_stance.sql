-- Emerald : posture de combat des PNJ (appliquee a l'engagement, retiree au desengagement)
-- CombatSheathState : 0 = mains vides, 1 = armes de melee en main, 2 = arme a distance (ItemID3) en main, NULL = inchange
-- CombatAura        : aura lancee sur soi en combat, typiquement un remplacement d'animations (aura 312) :
--   245843 Caster Revamp - Mage Ready      (repos/Ready1H/Ready2H -> MagReadySpellCast)
--   245841 Caster Revamp - Warlock Ready
--   245848 Caster Revamp - Druid Ready
--   245849 Caster Revamp - Shaman Ready
--   245853 Caster Revamp - Priest1 Ready / 245854 Priest2 Ready
--   227774 Global - Replace Stand With Ready Bow (repos -> ReadyBow)
CREATE TABLE IF NOT EXISTS `creature_template_combat_stance` (
  `entry` int unsigned NOT NULL,
  `CombatSheathState` tinyint unsigned DEFAULT NULL,
  `CombatAura` int unsigned NOT NULL DEFAULT '0',
  `Comment` varchar(255) DEFAULT NULL,
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DELETE FROM `creature_template_combat_stance` WHERE `entry` IN (64560, 64727, 68609, 68677, 500029, 500000, 500001, 500007, 500008, 64564, 64565, 59596, 64734, 68679, 68763, 68589, 68050, 114995, 68751, 68716, 68714, 67997, 68757, 68760, 68695, 500017, 65507, 59595, 68708, 64733, 65510, 500006, 68687, 500039, 59317);
INSERT INTO `creature_template_combat_stance` (`entry`, `CombatSheathState`, `CombatAura`, `Comment`) VALUES
(64560, NULL, 245843, 'Lady Jaina Proudmoore (Bataille de Theramore) - mage'),
(64727, NULL, 245843, 'Lady Jaina Proudmoore (Ruines de Theramore) - mage'),
(68609, NULL, 245843, 'Lady Jaina Proudmoore (Purge de Dalaran, patrouille) - mage'),
(68677, NULL, 245843, 'Lady Jaina Proudmoore (Purge de Dalaran) - mage'),
(500029, NULL, 245843, 'Lady Jaina Proudmoore - mage'),
(500000, NULL, 245843, 'Archmage Tervosh - mage'),
(500001, NULL, 245843, 'Kinndy Sparkshine - mage'),
(500007, NULL, 245843, 'Tari Cogg - mage'),
(500008, NULL, 245843, 'Amara Leeson - mage'),
(64564, NULL, 245843, 'Rhonin - mage'),
(64565, NULL, 245843, 'Kalecgos (forme humanoide) - mage'),
(59596, NULL, 245843, 'Theramore Arcanist - mage'),
(64734, NULL, 245843, 'Rok''nah Hag - mage givre'),
(68679, NULL, 245843, 'Archmage Aethas Sunreaver - mage'),
(68763, NULL, 245843, 'Archmage Aethas Sunreaver - mage'),
(68589, NULL, 245843, 'Grand Magister Rommath - mage'),
(68050, NULL, 245843, 'Sunreaver Mage - mage'),
(114995, NULL, 245843, 'Silver Covenant Warmage - mage'),
(68751, NULL, 245843, 'Magister Brasael - mage'),
(68716, NULL, 245843, 'Magister Surdiel - mage'),
(68714, NULL, 245843, 'High Arcanist Savor - mage'),
(67997, NULL, 245843, 'Narasi Snowdawn - mage'),
(68757, NULL, 245843, 'Sunreaver Pyromancer - mage'),
(68760, NULL, 245843, 'Sunreaver Summoner - mage'),
(68695, NULL, 245843, 'Sunreaver Citizen (Purge) - mage'),
(500017, NULL, 245843, 'Sunreaver Citizen - mage'),
(65507, NULL, 245841, 'Rok''nah Felcaster - demoniste'),
(59595, NULL, 245853, 'Theramore Faithful - pretre'),
(68708, NULL, 245853, 'Stormwind Cleric - pretre'),
(64733, NULL, 245849, 'Rok''nah Loa-Singer - chaman'),
(65510, NULL, 245849, 'Wave-Caller Gruhta - chaman'),
(500006, 2, 227774, 'Vereesa Windrunner - arc en main'),
(68687, 2, 227774, 'Vereesa Windrunner (Purge de Dalaran) - arc en main'),
(500039, 2, 227774, 'Shandris Feathermoon - arc en main'),
(59317, 2, 227774, 'Theramore Marksman - arc en main');
