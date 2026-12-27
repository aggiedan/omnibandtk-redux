# LDLBorg Directed AI Evolution (`ldl293`)

A two-tier, directive-driven evolution loop for Angband 2.9.3's `ldl293` borg using a local Ollama LLM.

## Architecture

1. **Engine-score reward (`variant/AngbandTk-2.9.3/borg/ldl293/src/borg9.c`)**
   - Reward is the game engine's own `total_points()` (`max_exp + 100 * max_depth`).
   - `run_reward` sums score gained across *every* character played during a run (banking score before each death/respawn) and writes `score`, `score_start`, `run_reward`, `deaths`, `lost_score`, `best_char_score`, and `respawn` to `summary.json`.
   - Every birth, death, winner, and end-of-run snapshot is appended to `borg-runs/evo-state/ledger.jsonl`.
   - In automated runs (`borg_auto_mode`), `borg.prf` boolean flags (`borg_worships_*`, `borg_plays_risky`, etc.) are now honoured under Tk.

2. **In-place respawn & point-buy birth policy (`borg9.c` + `borg-birth.txt`)**
   - When `-Respawn:$true` (`LDLBORG_RESPAWN=1`, default in `borg-evolve.ps1` / `borg-meta.ps1`), dying rolls a new character *in place* and reuses the same savefile.
   - `borg_bp_point_buy()` exhaustively optimizes the 2.9.3 point-buy pool (48 points, base 10–18, 100 gold per unspent point) over **final stats** (after race + class bonuses) plus the real `blows_table` melee-blow count for the class's starting weapon.
   - `variant/AngbandTk-2.9.3/borg/ldl293/borg-birth.txt` holds two parts:
     - `STATW` / `BLOW` / `MIN` / `GOLD` rules (seed priors that the meta reviewer and `D08` experiments can refine).
     - `# BEGIN AUTO-COMBO ... # END AUTO-COMBO` (rewritten each meta cycle by a UCB-softmax bandit over `log10(1 + score)` from `ledger.jsonl`, so strong race/class combinations get exploited while untried ones still get explored).

3. **Directives & Knowledge Base (`scripts/borg-evo/`)**
   - `directives.md`: Human-editable research agenda (`D01`–`D10`: depth progression, probabilistic danger, expected-value fight/flee/heal, cross-generation memory, time efficiency, prf valuation, targeting, birth rules, loop elimination, open innovation). Each directive specifies `scope`, `weight`, `status`, `anchors` (exact C functions extracted as editing context), and a `brief`.
   - `knowledge.md`: Shared lab notebook. Every kept/reverted/compile-failed experiment and every meta-reviewer insight is appended and fed back into future prompts.
   - `BorgEvo.ps1`: Shared PowerShell helpers (directive parsing, brace-matched C function extraction, fuzzy + exact atomic patching, timestamp-safe rollback, ledger/bandit updater).

4. **Inner A/B Loop (`scripts/borg-evolve.ps1`)**
   - Picks an active directive (weighted, biased toward the meta reviewer's focus).
   - Extracts the directive's anchor C functions / `borg.prf` / `borg-birth.txt` + recent deaths + knowledge base.
   - Asks Ollama for a hypothesis + 1–4 edits; compiles C edits (with 1 automatic compiler-error repair pass).
   - Runs **paired A/B trials** (champion vs candidate, `-Trials` times each from the *same* savefile snapshot).
   - Keeps the candidate only if its mean `run_reward` (optionally minus `DeathPenalty * lost_score`) beats the champion by `-MinGainPct` with zero crashes/errors; otherwise reverts cleanly and advances the lineage savefile with the winning side.

5. **Outer Meta Reviewer (`scripts/borg-meta.ps1`)**
   - Updates `borg-birth.txt` race/class bandit weights and `borg-runs/evo-state/race-class.md` from `ledger.jsonl`.
   - Runs one cycle of `borg-evolve.ps1`.
   - Asks Ollama to review the cycle's scoreboard, deaths, race/class table, and knowledge base to: distil durable insights, re-weight directives, optionally propose a new custom directive (`X01`, `X02`, ...), refine `borg-birth.txt` `STATW`/`BLOW`/`MIN`/`GOLD` rules, and pick the next focus and trial duration.

## Usage

```powershell
# Run the full two-tier evolution loop (default: AngbandTk-2.9.3 / ldl293, savefile "Dan")
.\scripts\borg-meta.ps1 -Cycles 20 -ItersPerCycle 8 -Seconds 60 -Trials 2

# Use a larger local model and context window
.\scripts\borg-meta.ps1 -Cycles 50 -ItersPerCycle 6 -Seconds 90 -Trials 2 -Model "qwen2.5-coder:32b" -NumCtx 32768

# Run a focused inner session on a single directive
.\scripts\borg-evolve.ps1 -Iterations 5 -Seconds 60 -Trials 2 -Directive D01

# Single manual test run with respawn and ledger enabled
.\scripts\borg-loop.ps1 -Seconds 60 -Savefile Dan -Respawn:$true -Ledger .\borg-runs\evo-state\ledger.jsonl -UseOllama:$false
```

## Key Outputs
- `borg-runs/evo-state/ledger.jsonl` — Every character's birth, death, and snapshot (race, class, point-buy base stats, final engine score, cause of death).
- `borg-runs/evo-state/race-class.md` — Live race/class performance table and next bandit weights.
- `borg-runs/evo-state/scoreboard.jsonl` — Every A/B experiment outcome.
- `scripts/borg-evo/knowledge.md` — Distilled insights and experiment log.
- `borg-runs/meta-<timestamp>/meta-history.md` — Cycle-by-cycle strategic reviews.
