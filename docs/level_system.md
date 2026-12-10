# Soul and checkpoint upgrades

- Soul is both the displayed EXP resource and upgrade currency. Levels do not increase automatically.
- Start at level 1 with 0 Soul. Each purchase increases one stat rank and the player level by one.
- Regular enemies outside the cave give 20 Soul; rooms 5 through 9 (zero-based indices) give 30.
- Slime King gives 300 Soul. Flesh Coffin's separately configurable boss reward defaults to 300.
- Each defeated enemy pays once. Room revisits preserve claimed rewards. Enemies respawned in unfinished rooms after player death can be defeated for rewards again.
- Soul and stat ranks survive checkpoint respawns. A new run resets them. This does not add disk saves.

## Controls

Press Space near a checkpoint to restore health/potions, set the respawn point, and open upgrades.
The game simulation pauses while this menu is open. W/S selects a stat, J purchases one rank, Space closes.
Held keys do not repeatedly buy upgrades. Menu inputs do not also slash, shoot, or use potions.

## Costs and bonuses

Cost = ceil(100 * 1.2 ^ total_upgrades): 100, 120, 144, 173, 208, 249, ...
The cost is shared across all four stats. Unspent Soul carries over after a purchase.
The HUD shows only the available Soul count. Upgrade cost is shown in the checkpoint menu.

Every bonus uses the initial value captured by Player_Init, rather than multiplying the previous upgraded value:

| Stat | Per rank |
| --- | --- |
| STR | +4% initial melee damage (also affects charged attacks) |
| DEX | +5% initial arrow damage (including derived fire/explosion/reflection damage) |
| HP | +3% initial maximum HP |
| STA | +4% initial maximum stamina, +1% initial stamina regeneration, +1% bow charge regeneration speed |

Integer HP/damage values are rounded to the nearest integer after calculating from the base.
HP base 100 with 3 HP ranks gives 109. Existing starting stats in player.h are preserved.
Bow cooldown = initial cooldown / (1 + 0.01 * STA rank). Existing recharge progress is preserved when upgrading.
Upgrading at the checkpoint fills the new HP and stamina capacity.

## Files to tune

- src/player/player.h: existing starting HP, melee/arrow damage, stamina, regeneration and bow cooldown.
- src/player/progression_config.h: rewards, initial cost, cost multiplier and stat percentages.
- src/player/progression.h: calculations and purchases.
- src/combat/soul_rewards.h: room classification and once-per-enemy rewards.
- src/ui/level_ui.h: simple replaceable menu and Soul counter.

## Validation

Compile tests/progression_test.c with src/core/game_core.c and the project's SDL3 include/library flags.
It covers cost stacking, insufficient Soul, base-100 HP, all stat bonuses, recharge progress,
actual stamina regeneration, enemy rewards, repeat claims, menu controls and checkpoint respawn persistence.
