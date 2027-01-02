# Tier 3 Playtest Order (Lowest to Highest Expected Friction)

*Companion reference to [`PLAYTEST_CHECKLIST.md`](PLAYTEST_CHECKLIST.md) for the remaining 11 Tier 3 Phase-3 ports (`SteambandTk` already 9/9 verified).*

---

## Easiest Wins (Start Here)

- [x] **1. D11AngbandTk (`1.1.0r3`)**
  - Built directly on `Angband 2.9.3` (already 9/9 verified) with minimal engine/UI divergence.
  - **Watchpoints:** Drow/Drider racial powers, Quick Spells, backpack artifact, `MAX_CLASS` birth list.
- [x] **2. DiscbandTk (`0.0.5r3`)**
  - Built directly on `ZAngbandTk-2.4.0` (already 9/9 verified); already received the Z240 LOS/wilderness and savefile-depth fixes (#52, #77, #79).
  - **Watchpoints:** Discworld races/classes, Ankh-Morpork town & wilderness.
- [x] **3. EasybandTk (`2.3.0r3`)**
  - Standard `Angband 2.9.2` loop; already received almost every Angband-family fix (#6, #7, #14, #15, #17, #29, #30, #41, #42, #45, #46, #75, #80, #83).
  - **Watchpoints:** `PowPlayer`/`Snip` birth, auto-squelch options, beginner-friendly town/dungeon.
- [x] **4. FrazbandTk (`0.4.1r3`)**
  - Built directly on `ZAngbandTk-2.6.2`; inherited all recent Z262 fixes (#73, #75, #77, #78, #79, #80, #81, #82, #83 — buildings, `research_mon`, lighting, savefile depth, targeting, Recall tracking, store pricing) plus native New Magic system, Squelch, and Assign/Vault Editor fixes (#107–#120).
  - **Watchpoints:** Difficulty selector, Wizardry realm & new magic system.

---

## Low-to-Moderate Friction (Good Follow-Ups)

- [ ] **5. DrangbandTk (`2.9.9r3`)**
  - Standard `Angband 2.9.x` core with savefile parsing (#76), targeting (#63, #71, #75), and `get_string` (#59) already fixed.
  - **Watchpoints:** 10 dragon races, breath weapons (`U`), 6 ring equipment slots in the Equipment window.
- [ ] **6. AnimebandTk (`0.6.1r5`)**
  - Standard `Angband 2.9.3` core with town bounds (#45), spell hooks (#41), and ammo animation (#81) already wired.
  - **Watchpoints:** Custom anime special powers (check for any hidden-terminal prompts), remapped tileset.
- [ ] **7. PsiAngbandTk (`1.3.0r3`)**
  - Standard `Angband 2.9.2` core with town/store/spell/LOS/pricing fixes already in.
  - **Watchpoints:** Psionicist class / Psionic Foci casting UI, Bookstore building, trap kits, force walls.

---

## Save for Last (Highest Steamband-Like UI Risk)

- [ ] **8. GumbandTk (`2.3.2r3`)**
  - Older ZAngband fork with 7 magic realms, Psyche stat, and custom `TV_*`/savefile quirks.
  - **Watchpoints:** 7 magic realms, Psyche stat, savefile reload without pre-2.1.1 upgrade modal hang.
- [ ] **9. EyAngbandTk (`0.5.2r3`)**
  - Custom `*-ey.c` adapters and revamped subsystems.
  - **Watchpoints:** Town outer walls/layout (no generic town vault), `INVEN_MUSIC` slot, revamped magic, traps/alchemy, sound triggers.
- [ ] **10. CthAngbandTk (`4.1.0r5`)**
  - Skill-based Lovecraftian engine with multi-town wilderness.
  - **Watchpoints:** 13 templates, 27 skills & Skills tab, wilderness/multi-town travel, sanity/corruption.
- [ ] **11. SangbandTk (`1.0.2r3`)**
  - Closest to Steamband in custom-UI surface area (classless 3.0.x outlier).
  - **Watchpoints:** Classless birth, 36 skills & 65 talents (`O` menu), skill gain & investment screens.
