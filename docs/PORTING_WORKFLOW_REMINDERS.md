# Variant Porting Workflow Reminders (Keep Token Usage Low)

Follow these habits whenever starting a new variant port in OmnibandTk Redux so each port uses **60–75% fewer tokens** and stays fast and predictable.

---

## 1. Start a Fresh Chat for Every New Variant
- **Always start a new conversation** before importing the next variant (or run `/compact` if you must stay in the same thread).
- Long threads re-send all prior history on every tool call; starting fresh with `docs/VARIANT_PORTING.md` gives the agent everything it needs at a fraction of the cost.

## 2. Copy-Paste Starter Prompt for a New Variant
Use this template when opening a new chat:

> Port **\<VariantName\> \<Version\>** from `reference/<folder>/` into `variant/<VariantTk>/` following `docs/VARIANT_PORTING.md`.
> 1. Run `python scripts/import_variant.py --name <VariantTk> --ref reference/<folder> --base <AngbandTk|ZAngbandTk> --version <ver>r1` first.
> 2. Wire the TNB hooks, `src/common/` guards, and Tcl UI entries (`init-startup.tcl`, `value-manager.tcl`, `adamNN-common`, `dg32-common`, `tk/msgs/birth/en.msg`).
> 3. Wire modular **LDLBorg** (`variant/<VariantTk>/borg/ldl<ver>/`, `ALLOW_BORG`/`BORG_TK`/`ADD_SUBDIRECTORY (borg)` in `CMakeLists.txt`, and `scripts/borg-loop.ps1` `$variantTargetMap`) following `docs/VARIANT_PORTING.md` Section 7.
> 4. Iterate using `--target <target>_library borg_ldl<ver>` only, then verify with `python scripts/import_variant.py --name <VariantTk> --audit-hooks` and `.\scripts\smoke_test.ps1 <VariantTk>`.
> 5. Once passing, do one full `cmake --build --preset mingw32` + `cmake --install build-out`, update `CHANGELOG.md`, `tk/doc/change-log.txt`, `LICENSE.md`, `README.md`, and `PROJECT_PLAN.md`, and commit.

## 3. Token-Saving Rules During a Port
- **Use `scripts/import_variant.py` first:** It scaffolds `variant/<Name>/` and prints `VERSION_*`, macro diffs (`TV_*`, `RF*`, `TR1_*`, `RBM_*`, `FEAT_*`), races/classes, and TNB hook line numbers in **one** command.
- **Iterate on one target only:** Build `cmake --build --preset mingw32 --target <variant>_library` and copy just `build-out/variant/<Name>/angband.dll` to `install-out/variant/<Name>/angband.dll` until the smoke test passes. Save the full all-variants build + install for the final verification step.
- **Use `scripts/smoke_test.ps1 <VariantTk>`:** Don't write inline PowerShell test loops — the script handles `tk/config/variant`, timeout, cleanup, and `install-out/errors.txt` automatically.
- **Inherit the base macro (`ANGBANDTK` or `ZANGBANDTK`):** Define both the base macro and the new variant macro (e.g. `ANGBANDTK` + `EYANGBANDTK`) so shared `src/common/` and `tk/` code works automatically without duplicating hundreds of `#ifdef`s.
- **Batch playtest bugs together:** When playtesting a newly ported variant, jot down 3–5 issues and send them in one message rather than one message per minor visual tweak.

## 4. Remaining Reference Variants & Recommended Base
| Variant | Reference Folder | Recommended `--base` |
| :--- | :--- | :--- |
| **Sangband `1.0.2`** | `reference/sangband-1.0.2` | `AngbandTk` |
| **Steamband `0.4.1`** | `reference/steamband-0.4.1` | `AngbandTk` |
| **CthAngband `5.0.0`** *(via ArchiveRL by akeley)* | `reference/cthangband-5.0.0` | `CthAngbandTk` / `ZAngbandTk-2.4.0` |
| **Multiband `1.1.4`** *(via ArchiveRL by akeley)* | `reference/multiband-1.1.4` | `AngbandTk` |
| **PernAngband `5.1.1`** *(via ArchiveRL by akeley)* | `reference/pernangband-5.1.1` | `ZAngbandTk-2.4.0` |
| **PsiAngband `1.3.0`** *(via ArchiveRL by akeley)* | `reference/psiangband-1.3.0` | `AngbandTk` |
