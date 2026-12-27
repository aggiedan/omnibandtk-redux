# Licensing and Attribution

This repository (`omnibandtk-redux`) preserves and modernizes Tim Baker's **OmnibandTk** multi-variant Tcl/Tk graphical frontend—built atop the archived **angbandplus-omnibandtk** distribution—along with era-specific variant sources (**AngbandTk-2.8.3**, **AngbandTk-2.9.3**, **AnimebandTk**, **CthAngbandTk**, **D11AngbandTk**, **DiscbandTk**, **DrangbandTk**, **EasybandTk**, **EyAngbandTk**, **FrazbandTk**, **GumbandTk**, **KAngbandTk**, **OAngbandTk**, **PsiAngbandTk**, **SangbandTk**, **SteambandTk**, **ZAngbandTk-2.4.0**, and **ZAngbandTk-2.6.2**). Because this project combines legacy roguelike codebases, upstream community updates, third-party libraries, graphical/audio assets, and new build/modernization work, different components are governed by their respective licenses below.

---

## 1. New Build System & Modernization Work

> Copyright © 2026 Dan Luera and `omnibandtk-redux` contributors

Original contributions created for **omnibandtk-redux**—including build configuration and scripts (`CMakeLists.txt`, `CMakePresets.json`, `scripts/`), `PROJECT_PLAN.md`, documentation, the SDL3/SDL3_mixer audio plugins (`src/sound/SDL3/`, `src/music/SDL3/`), the pure-Tcl 8.6 `TclZip` implementation (`lib/TclZip/tclzip.tcl`), and new C/Tcl modernization patches—are dual-licensed so they remain compatible with both legacy Angband variants and modern GPLv2 Angband releases:

* **GNU General Public License, version 2 (GPL-2.0)**, or
* **MIT License**

---

## 2. Legacy OmnibandTk & Variant Sources

The C and Tcl/Tk source files written by Tim Baker (`OmnibandTk/`, `AngbandTk/`, `ZAngbandTk/`, `KAngbandTk/`, `OAngbandTk/`, `dbwin/`), subsequent community maintenance from **angbandplus-omnibandtk**, and the upstream game engines are distributed under the traditional **Angband Licence**:

> Copyright © 1997–2009 Tim Baker  
> Copyright © 1985 Robert Alan Koeneke (Moria), © 1989 James E. Wilson (Umoria)  
> Copyright © 1990–1994 Alex Cutler, Andy Astrand, Sean Marsh, Geoff Hill, Charles Teague, Charles Swiger (Angband 2.0–2.6.2)  
> Copyright © 1994–2001 Ben Harrison, Robert Ruehlmann (Angband 2.7.0–2.9.3 / 3.0.3)  
> Copyright © 1997–2002 Topi Ylinen, Robert Ruehlmann, Steven Fuerst, and the ZAngband Development Team (Zangband 2.2.8–2.7.5-pre1)  
> Copyright © Ken Wigle, Mark Howson, and John I'anson-Holton (Kangband 2.8.3–2.9.3r1; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © 1998–1999 Leon Marrick (Oangband 0.1.0–0.4.0)  
> Copyright © 2000–2006 Bahman Rabii and contributors including Christer J. Nyfalt (Oangband 0.5.0–1.1.0; archived at `github.com/oangband/Oangband`)  
> Copyright © 2003 Ernest Huang and contributors including Tybwyn, Luc French, Sloppy, AdamH, and Kusunose Toru (Animeband 0.5.0–0.6.1; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © 1998–2001 Dean Anderson, David Thornley, and contributors (Cthangband 4.1.0–5.0.0; 4.1.0 archived via Nick McConnell's `AngbandPlus`, 5.0.0 archived via **ArchiveRL — the classic roguelike archive by akeley**)  
> Copyright © 2001 Stefan "Dunkelelf" Jurisch (D11Angband 1.1.0; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © Joel Kleitman (Discband 0.0.5 — Discworld-themed Zangband 2.4.0 modification; archived at `https://www.lspace.org/games/discband/`)  
> Copyright © 1998–2001 Aaron Mandelbaum, Tom Morton, and Dr. Andrew White (DrAngband 2.1–2.9.9; archived via **ArchiveRL — the classic roguelike archive by akeley** and Nick McConnell's `AngbandPlus` `DrAngband` branch)  
> Copyright © Andres Zanzani and contributors (Easyband 2.3.0; GNU GPL / Angband-derived)  
> Copyright © Eytan Zweig (EyAngband 0.5.2; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © Benjamin Mann (Frazband 0.4.1; archived via **ArchiveRL — the classic roguelike archive by akeley**)  
> Copyright © Joseph W. Dixon and R. Dan Henry (Gumband 2.3.2; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © 2001 Emily Fu (Multiband 1.1.4; reference source archived via **ArchiveRL — the classic roguelike archive by akeley**)  
> Copyright © Nicolas "DarkGod" Casalini and contributors (PernAngband 5.1.1; reference source archived via **ArchiveRL — the classic roguelike archive by akeley**)  
> Copyright © Aram Harrow, Matthias Kurzke, Jonathan Ellis, and Mawende (PsiAngband / Psiband 1.0.0–1.3.0; archived via **ArchiveRL — the classic roguelike archive by akeley**)  
> Copyright © Chris Petit, Michael Gorse, Julian Lighton, Leon Marrick, and Joshua Middendorf (Sangband 1.0.2; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © Courtney Campbell (Steamband 0.4.1; archived via Nick McConnell's `AngbandPlus`)  
> Copyright © Andrew White (APWBorg)  
> Copyright © 2026 Dan Luera (LDLBorg — forked and adapted from APWBorg)  
>
> This software may be copied and distributed for educational, research, and not for profit purposes provided that this copyright and statement are included in all such copies. Other copyrights may also apply.

---

## 3. Third-Party Libraries & Extensions

* **Tcl/Tk 8.6.18:** Licensed under the open-source Tcl/Tk BSD-style license (Copyright © Regents of the University of California, Sun Microsystems, Inc., Scriptics Corporation, ActiveState Corporation, and other parties; see `deps/src/tcl8.6.18/license.terms` and `deps/src/tk8.6.18/license.terms`).
* **zlib 1.4:** Licensed under the **zlib License** (Copyright © 1995–2026 Jean-loup Gailly and Mark Adler; see `deps/src/zlib-1.4/LICENSE`).
* **SDL3 3.4.22 & SDL3_mixer 3.2.6:** Licensed under the **zlib License** (Copyright © 1997–2026 Sam Lantinga and SDL contributors; see `deps/src/SDL3-3.4.22/LICENSE.txt` and `deps/src/SDL3_mixer-3.2.6/LICENSE.txt`). Includes built-in public-domain / MIT-0 decoders (`dr_mp3`, `dr_flac`, `stb_vorbis`) and TiMidity MIDI support.
* **TkTreeCtrl 2.2.9:** Licensed under the open-source Tcl/Tk BSD-style license (Copyright © Tim Baker and other parties; see `deps/src/tktreectrl-2.2.9/license.terms`).
* **Tkhtml 3.0 (`hv3` / `Tkhtml30`):** Licensed under the **BSD 3-Clause License** (Copyright © 2005 Dan Kennedy, with financial support from Eolas Technologies Inc.; upstream maintenance via `olebole/tkhtml3`; see `deps/src/tkhtml3-main/COPYRIGHT`).
* **TclZip 1.0 (`lib/TclZip/tclzip.tcl`):** Pure-Tcl 8.6 replacement created for `omnibandtk-redux` using Tcl 8.6's built-in `zlib` command (dual-licensed GPL-2.0 / MIT as part of Section 1).

---

## 4. Tilesets, Graphics, and Audio Assets

* **16x16 & 32x32 Tilesets:** Includes artwork by **Adam Bolt**, **David Gervais**, and contributors; distributed under the original non-commercial Angband asset terms (see bundled `ReadMe` directories).
* **Sound Effects:** Includes audio samples packaged with OmnibandTk/AngbandTk (such as Dubtrain sound sets); see the bundled `ReadMe` directories for original asset credits and distribution terms.
