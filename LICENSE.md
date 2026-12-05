# Licensing and Attribution

This repository (`omnibandtk-redux`) preserves and modernizes Tim Baker's **OmnibandTk** multi-variant Tcl/Tk frontend along with era-specific variant sources (**AngbandTk 2.9.2r2**, **ZAngbandTk 2.4.0r5**, etc.). Because this project combines legacy roguelike codebases, third-party libraries, graphical/audio assets, and new build/modernization work, different components are governed by their respective upstream licenses below.

---

## 1. New Build System & Modernization Work

Original contributions created for **omnibandtk-redux**—including `Makefile`, `build.cmd`, `PROJECT_PLAN.md`, documentation, and new C/Tcl modernization patches—are dual-licensed so they remain compatible with both legacy Angband variants and modern GPLv2 Angband releases:

* **GNU General Public License, version 2 (GPL-2.0)**, or
* **MIT License**

---

## 2. Legacy OmnibandTk, AngbandTk, and ZAngbandTk Sources

The C and Tcl/Tk source files written by Tim Baker (`OmnibandTk/`, `AngbandTk/`, `ZAngbandTk/`, `dbwin/`) and the upstream Angband / ZAngband game engines are distributed under the traditional **Angband Licence**:

> Copyright © 1997–2001 Tim Baker  
> Copyright © 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke  
> Copyright © 1997–2001 Topi Ylinen, Robert Ruehlmann, and the ZAngband Development Team  
>
> This software may be copied and distributed for educational, research, and not for profit purposes provided that this copyright and statement are included in all such copies. Other copyrights may also apply.

---

## 3. Third-Party Libraries & Extensions

* **Tcl/Tk 8.3.3 (`TclTk-8.3.3/`, `tcl8.3.3/`, `tk8.3.3/`):** Licensed under the open-source Tcl/Tk BSD-style license (Copyright © Regents of the University of California, Sun Microsystems, Inc., Scriptics Corporation, and other parties).
* **TkHTML (`TkHTML/`):** Copyright © D. Richard Hipp; distributed under open-source BSD/public-domain-style terms as noted in the source headers.
* **TclZip (`TclZip/`):** Distributed under open-source Tcl/zlib terms; uses `zlib` (Copyright © Jean-loup Gailly and Mark Adler).

---

## 4. Tilesets, Graphics, and Audio Assets

* **16x16 Tilesets:** Includes artwork by **Adam Bolt** and contributors; distributed under the original non-commercial Angband asset terms (see `AngbandTk/ReadMe/` and `ZAngbandTk/ReadMe/`).
* **Sound Effects:** Includes audio samples packaged with OmnibandTk/AngbandTk (such as Dubtrain sound sets); see the bundled `ReadMe` directories for original asset credits and distribution terms.
