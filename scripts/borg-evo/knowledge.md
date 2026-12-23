# LDLBorg Evolution Knowledge Base

A lab notebook shared between the evolution loop and the meta reviewer. The scripts
append outcomes automatically; the reviewer appends distilled insights. The most
recent entries are fed back into every prompt so the lineage does not repeat
failed experiments. Humans may edit or prune this file at any time.

## Ground truth (seeded by hand)
- Reward = engine score, `total_points()` = `max_exp + 100 * max_depth`. A run's
  reward is the sum of score gained by every character played during the run
  (`run_reward` in summary.json); deaths respawn a new character in the same savefile.
- Under the Tk build, borg.prf flag lines (`borg_worships_*`, `borg_plays_risky`,
  `borg_scums_uniques`, ...) were ignored before Dec 2026; they are now honoured in
  automated runs only. Earlier "kept" prf flag tweaks therefore had no real effect.
- Previous loops invented non-existent parameters (`retreat_hp_pct`,
  `max_monster_hp_pct`, `src/borg_cth.c` for ldl293). Only edit text that exists.
- Restoring backups with Copy-Item preserved old timestamps, so ninja skipped
  rebuilding and stale objects linked against reverted code. Restores now touch files.
- Single short runs are very noisy; only paired A/B trials from the same snapshot
  are trustworthy, and even those need repeated wins before strong conclusions.

## Outcomes (auto-appended)
- [insight 2026-12-22] New directive X01 proposed: Enhanced Target Selection for Mages
- [insight 2026-12-22] Enhancing item valuation strategies, especially for Mages, is crucial for higher scores.
- [insight 2026-12-23] Enhancing item valuation strategies is crucial for late-scaling classes like Mages.
- [insight 2026-12-23] Target selection strategies focusing on high-depth and high-killing monsters are beneficial.
- [insight 2026-12-23] Built-in directives (D01-D11) should not be neglected in favor of endless borg.prf or birth-rule tweaks.
- [insight 2026-12-23] Stabilizing and improving existing directives is essential before introducing new ones.
- [insight 2026-12-23] Compile errors and issues with built-in directives need to be addressed to ensure smooth operation.
- [insight 2026-12-23] Short runs favor melee classes early on, while casters scale better at deeper levels.
- [insight 2026-12-23] Consistent target selection focusing on high-depth and high-killing monsters is beneficial.
- [insight 2026-12-23] Enhancing item valuation strategies is crucial for both melee and caster classes, especially for late-scaling classes like Mages.
- [insight 2026-12-23] Consistent target selection is crucial for sustained high performance.
- [insight 2026-12-23] Enhancing item valuation strategies, especially for late-scaling classes like Mages, is crucial for higher scores.
- [2026-12-22 12:03] D02 KEPT (candidate 332 vs champion 270 (needs > +32); files src/borg4.c): Implement a probabilistic danger model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number.
- [2026-12-22 12:19] D06 KEPT (candidate 668 vs champion 337 (needs > +40); files borg.prf): Enhance item valuation by prioritizing gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-22 12:42] D06 REVERTED (candidate 397 vs champion 451 (needs > +54)): Enhance item valuation by slightly adjusting the weight of gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-22 13:07] D06 KEPT (candidate 793 vs champion 529 (needs > +64); files borg.prf): Enhance item valuation by slightly adjusting the weight of gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-22 13:20] D09 REVERTED (candidate 887 vs champion 882 (needs > +106)): Enhance the borg's ability to detect and break out of tight oscillation loops by increasing the sensitivity and frequency of the loop detection mechanism.
- [2026-12-22 13:38] D09 KEPT (candidate 210 vs champion 184 (needs > +22); files src/borg6.c): Enhance loop detection sensitivity by increasing the frequency of oscillation checks and adjusting the threshold for breaking oscillation loops.
- [2026-12-22 14:16] D03 KEPT (candidate 639 vs champion 495 (needs > +59); files src/borg6.c): Implement an expected-value based decision-making system for fight/flee/heal choices to improve the borg's performance.
- [2026-12-22 14:36] D02 REVERTED (candidate 453 vs champion 2,015 (needs > +242)): Implement a probabilistic danger model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number. This should reduce pointless retreats and surprise deaths.
- [2026-12-22 14:45] D06 REVERTED (candidate 441 vs champion 456 (needs > +55)): Enhance item valuation by adjusting the weight of gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-22 15:13] BIRTH rules changed by reviewer: STATW Mage     1.6  5.6  0.0  2.7  2.9  0.0 ; STATW Priest   1.6  0.0  4.2  1.1  2.1  0.0 ; STATW Rogue    2.1  2.1  0.0  3.1  2.1  0.0 ; STATW Ranger   2.1  2.1  0.0  3.1  2.1  0.0 ; STATW Paladin  3.1  0.0  2.1  2.1  3.1  0.0
- [2026-12-22 15:57] D08 KEPT (candidate 376 vs champion 247 (needs > +30); files borg-birth.txt): Adjusting the birth rules to better reflect the strengths of each class and race, particularly for casters like Mages and Priests, will lead to higher engine scores.
- [2026-12-22 16:06] D08 REVERTED (candidate 213 vs champion 238 (needs > +29)): Adjusting the birth rules to better reflect the strengths of each class and race, particularly for casters like Mages and Priests, will lead to higher engine scores.
- [2026-12-22 16:36] D06 REVERTED (candidate 217 vs champion 197 (needs > +24)): Adjusting the item valuation formula to prioritize gear that increases depth and kills, while also considering the player's current level and depth, should raise the engine score per run.
- [2026-12-22 16:58] D09 REVERTED (candidate 280 vs champion 354 (needs > +42)): Enhance loop detection sensitivity by increasing the frequency of oscillation checks and adjusting the threshold for breaking oscillation loops.
- [2026-12-22 17:29] D11 COMPILE-FAIL: Enhance the borg's early-game survival strategy by prioritizing food consumption and avoiding early fights, particularly for fragile classes like Rangers. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:2898:46: error: 'BI_CHP' undeclared (first use in this function); did you mean 'BI_HP'? | C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:2898:67: error: 'BI_MAXHP' undeclared (first use in this function); did you mean 'BI_MAX'?
- [2026-12-22 18:20] D02 KEPT (candidate 220 vs champion 188 (needs > +23); files src/borg4.c): Introduce a probabilistic danger model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number. This should reduce pointless retreats and surprise deaths.
- [2026-12-22 18:41] D06 KEPT (candidate 370 vs champion 131 (needs > +16); files borg.prf): Enhance item valuation to prioritize gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-22 19:56] D04 REVERTED (candidate 599 vs champion 868 (needs > +104)): Introduce a probabilistic danger model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number. This should reduce pointless retreats and surprise deaths.
- [2026-12-22 20:40] D02 REVERTED (candidate 852 vs champion 815 (needs > +98)): Introduce a probabilistic danger model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number. This should reduce pointless retreats and surprise deaths.
- [2026-12-22 21:24] D11 COMPILE-FAIL: Enhance early-game survival by prioritizing food consumption and avoiding early fights, particularly for fragile classes like Rangers. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:570:39: error: 'i' undeclared here (not in a function) | C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:573:9: error: expected identifier or '(' before 'if'
- [2026-12-22 21:50] D12 COMPILE-FAIL: Enhance the borg's ability to detect and retreat into corridors or doorways when multiple awake enemies are chasing in an open area, to reduce the risk of being surrounded and killed by monster packs. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:2720:35: error: 'ddir_ddd' undeclared (first use in this function); did you mean 'ddy_ddd'?
- [2026-12-23 02:55] D12 REVERTED (candidate 222 vs champion 376 (needs > +45)): Enhance the borg's ability to detect and retreat into corridors or doorways when multiple awake enemies are chasing in an open area, to reduce the risk of being surrounded and killed by monster packs.
- [2026-12-23 03:43] D10 COMPILE-FAIL: Introduce a probabilistic avoidance model that weights each monster by its likelihood of acting before the borg, considering factors like speed, line of sight, and awake/asleep state, and treat the result as a distribution rather than a single pessimistic number. This should reduce pointless retreats and surprise deaths. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg8.c:2759:9: error: redeclaration of 'i' with no linkage
- [2026-12-23 04:09] D07 COMPILE-FAIL: Improve target selection by prioritizing monsters with the best experience-per-risk ratio and using ranged attacks to soften threats when possible. -- repair patch rejected: src/borg6.c: find text not found (copy it verbatim from the FILE CONTEXT)
- [2026-12-23 05:15] D07 COMPILE-FAIL: Improve target selection and ranged combat by prioritizing monsters with the best experience-per-risk ratio and using ranged attacks to soften threats when possible. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:4982:5: error: 'kill' undeclared (first use in this function) | C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:4982:58: error: 'RF3_POISON' undeclared (first use in this function); did you mean 'RBE_POISON'?
- [2026-12-23 06:06] D03 REVERTED (candidate 777 vs champion 806 (needs > +97)): Implement an expected-value based decision-making system for fight/flee/heal choices to improve the borg's performance.
- [2026-12-23 07:48] D02 REVERTED (candidate 717 vs champion 867 (needs > +104)): Adjust the probabilistic danger model to account for the borg's current health and depth, reducing the borg's caution level as it becomes stronger and deeper.
- [2026-12-23 08:49] D09 REVERTED (candidate 566 vs champion 1,523 (needs > +183)): Enhance loop detection sensitivity by slightly increasing the threshold for breaking oscillation loops and adjusting the frequency of oscillation checks.
- [2026-12-23 09:57] D06 REVERTED (candidate 474 vs champion 513 (needs > +62)): Adjust item valuation to prioritize gear that increases depth and kills, while also considering the player's current level and depth.
- [2026-12-23 14:36] D06 REVERTED (candidate crashed / produced engine errors in 1 trial(s)): Adjusting item valuation to prioritize gear that increases depth and kills, while also considering the player's current level and depth, should raise the engine score per run.
- [2026-12-23 15:28] D03 COMPILE-FAIL: Implement an expected-value based decision-making system for fight/flee/heal choices to improve the borg's performance by considering the score at risk versus the progress gained. -- C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:1569:110: error: expected ';' before ')' token | C:/Dev/omnibandtk-redux/variant/AngbandTk/borg/ldl293/src/borg6.c:1569:110: error: expected statement before ')' token
