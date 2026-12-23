# LDLBorg Evolution Directives

These directives steer the local-LLM evolution loop (`scripts/borg-meta.ps1` →
`scripts/borg-evolve.ps1`). Each inner iteration picks ONE active directive
(weighted, rotating, biased by the meta reviewer) and asks the model for a change
that serves it. Every change is judged by the **game engine's own score**
(`total_points()` = `max_exp + 100 * max_depth`), measured as score gained per run
in a paired A/B trial against the current champion from the same savefile snapshot.

Edit freely: add directives, change weights, set `status: paused`. The parser reads
`## Dxx: Title` headers and the `- key: value` lines beneath them; everything else
is passed to the model as the directive's brief.

Valid scopes: `prf` (borg.prf), `c` (src/borg*.c|h), `both`, `birth` (borg-birth.txt).
`anchors` are C functions whose full bodies are extracted as editing context.

---

## D01: Depth progression and dive policy
- scope: both
- weight: 5
- status: active
- anchors: borg_prepared, borg_prepared_aux, borg_flow_stair_more, borg_leave_level
- brief: Score is max_exp + 100*max_depth, so depth is half the reward signal. The
  live character has historically sat many levels shallower than its max depth with
  a high clevel. Find what blocks descending (requirement checks in borg_prepared*,
  stair-taking logic in borg_leave_level, prf REQ lines) and relax gates that are
  over-conservative for the character's actual power. Prefer conditions based on
  measured power (HP, resists, speed, escapes) over fixed clevel tables.

## D02: Probabilistic danger model
- scope: c
- weight: 4
- status: active
- anchors: borg_danger, borg_danger_aux, borg_danger_aux1
- brief: The classic borg sums worst-case damage from every monster linearly. Explore
  a model closer to expected damage plus a tail-risk term: weight each monster by the
  probability it actually acts before the borg (speed/energy), by line of sight, and
  by awake/asleep state, and treat the result as a distribution rather than a single
  pessimistic number. The goal is fewer pointless retreats AND fewer surprise deaths.

## D03: Expected-value fight / flee / heal arbitration
- scope: c
- weight: 4
- status: active
- anchors: borg_caution, borg_escape, borg_heal, borg_recover
- brief: Decisions are currently threshold cascades written by humans. Reframe them as
  comparing expected value: P(death) * (score at risk + future earning) versus the
  experience/progress gained by staying. Small, testable steps: e.g. make an escape
  threshold depend on remaining escapes and on how much the character stands to lose.

## D04: Cross-generation memory
- scope: c
- weight: 3
- status: active
- anchors: borg_log_death, borg_danger, borg_init_9
- brief: Characters now respawn in place, so the lineage can learn across lives. Ideas:
  persist a small table (in the borg data directory) of which monster races killed
  previous characters and at what clevel/depth, and inflate perceived danger of those
  races for low-level successors; or remember levels/feelings that were deadly. Keep
  file formats tiny and robust to absence/corruption.

## D05: Score per game turn (time efficiency)
- scope: both
- weight: 3
- status: active
- anchors: borg_check_rest, borg_think_store, borg_flow_shop_visit, borg_think_dungeon
- brief: Runs are wall-clock limited, so score per unit time matters. Look for wasted
  turns: over-resting, redundant town trips, shopping loops, exploring cleared areas,
  unique scumming. Remove waste without raising risk.

## D06: Equipment and item valuation (borg.prf)
- scope: prf
- weight: 3
- status: active
- anchors:
- brief: borg.prf POWER_/REQ_/FORMULA/CND lines decide what gear the borg values and
  what it requires before diving. In automated runs the borg_worships_* and
  borg_plays_risky flags in borg.prf are now honoured (they were silently ignored under
  Tk before). Tune these toward items and properties that convert into depth and kills.

## D07: Target selection and ranged combat
- scope: c
- weight: 2
- status: active
- anchors: borg_attack, borg_launch_bolt, borg_flow_kill
- brief: Improve which monster to fight and how: prefer kills with the best
  experience-per-risk, use missiles/spells to soften approaching threats, avoid melee
  with monsters that have dangerous touch effects when a ranged option exists.

## D08: Birth rules (race / class / point-buy)
- scope: birth
- weight: 2
- status: active
- anchors:
- brief: On death the borg rolls a new character with the point-buy optimiser in
  borg9.c, scored on FINAL stats (after race/class bonuses) plus the real blows table.
  Refine STATW / BLOW / MIN / GOLD rules in borg-birth.txt using the race/class score
  table from the lineage ledger. Do NOT edit the AUTO-COMBO block (the bandit owns it).

## D09: Loop and stall elimination
- scope: c
- weight: 2
- status: active
- anchors: borg_flow_old, borg_flow_spastic, borg_think_dungeon
- brief: Repeated identical decisions waste the clock. Detect oscillation (same goal or
  position revisited many times) and break it with a different goal, stair use, or
  teleport. Prefer generic state-repetition detection over special cases.

## D10: Open innovation
- scope: both
- weight: 2
- status: active
- anchors: borg_think_dungeon, borg_think
- brief: Propose an idea a human borg author would not have tried, as long as it is
  small, compiles, and is measurable by engine score. Explain the hypothesis clearly so
  the knowledge base can record whether it worked.

## D11: Early-game survival (town & clvl 1-10)
- scope: c
- weight: 5
- status: active
- anchors: borg_caution, borg_escape, borg_leave_level, borg_eat_food_any
- brief: Over 60% of freshly respawned characters die at clvl 1 to town monsters
  (Battle scarred veteran, Mean looking mercenary, Squint eyed rogue) or starvation
  before ever reaching depth 2. Make fragile level-1 characters (especially Mages,
  Priests, Rogues, Rangers) avoid hostile townies, descend to depth 1 quickly once
  outfitted, eat food before starving, and flee lethal early fights so late-scaling
  classes survive long enough to reach mid/deep dungeon.

## D12: Tactical chokepoint and corridor retreat against packs
- scope: c
- weight: 4
- status: active
- anchors: borg_happy_grid_bold, borg_caution, borg_danger, borg_surrounded
- brief: High-scoring characters (like Verawyr at depth 8) often die to monster packs
  (orcs, hounds, ants) in open rooms. Improve pack-vs-chokepoint tactics: (1) account
  for pack size / multiple attackers in borg_danger rather than only averaging one
  monster's threat, and (2) when multiple awake enemies are chasing in an open area,
  proactively retreat into a corridor or doorway (borg_happy_grid_bold) to funnel them
  1-on-1 instead of fighting surrounded in the open.

## D13: Innate racial, class, and special powers
- scope: c
- weight: 2
- status: active
- anchors: borg_attack, borg_heal, borg_escape, borg_think_dungeon
- brief: Use empirically discovered racial, class, and variant-specific powers listed
  in the EMPIRICALLY PROBED POWERS table (from powers.md) via borg_use_power(name, dir)
  when available. Prefer powers whose observed behavior (healing, ranged damage, buffs,
  escapes) matches the tactical situation while avoiding powers observed to cause
  self-damage or death. Skip if no innate powers have been observed for this variant.


