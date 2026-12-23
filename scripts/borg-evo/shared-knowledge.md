# Cross-Variant Borg Evolution Shared Knowledge

Variant-agnostic strategic principles distilled from winning evolution runs across
all OmnibandTk variants. Read-only inspiration for every variant's evolution loop.

Rules:
- Store ONLY conceptual tactics and algorithms (plain English).
- NEVER include variant-specific C symbols, struct fields, macro names, or borg.prf item IDs.
- Every idea must still be adapted to the target variant's own API and pass its own A/B trial.

## Shared Principles
- [AngbandTk 2026-12-22] Weighting monster danger by speed ratio, line of sight, and awake/asleep state reduces unnecessary retreats compared to summing worst-case damage blindly, but pack danger must still scale with multiple attackers rather than averaging them down to one monster.
- [AngbandTk 2026-12-22] Tightening oscillation detection (short rolling window of ~8 turns with <=2 unique tiles) breaks town and stair loops faster and increases score per unit time.
- [AngbandTk 2026-12-22] Framing fight/flee decisions around expected value (score at risk vs progress gained) outperforms static threshold cascades when remaining escapes and depth are accounted for.
- [AngbandTk 2026-12-23] Short timed trials naturally favor early-game melee classes while casters scale better at deeper dungeon levels; using a peak-aware UCB bandit (blending mean and top-25% log-score) keeps late-scaling classes represented.
- [AngbandTk 2026-12-23] Relaxing overly conservative depth-gating requirements once HP, escapes, and basic gear are met raises total score because depth contributes directly to engine score.
