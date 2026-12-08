# Licensing and Attribution

This repository (`omnibandtk-redux`) preserves and modernizes Tim Baker's **OmnibandTk** multi-variant Tcl/Tk graphical frontend—built atop the archived **angbandplus-omnibandtk** distribution—along with era-specific variant sources (**AngbandTk**, **ZAngbandTk**, **KAngbandTk**, and **OAngbandTk**). Because this project combines legacy roguelike codebases, upstream community updates, third-party libraries, graphical/audio assets, and new build/modernization work, different components are governed by their respective licenses below.

---

## 1. New Build System & Modernization Work

Original contributions created for **omnibandtk-redux**—including build scripts (`Makefile`, `build.cmd`, `CMakeLists.txt`), `PROJECT_PLAN.md`, documentation, and new C/Tcl modernization patches—are dual-licensed so they remain compatible with both legacy Angband variants and modern GPLv2 Angband releases:

* **GNU General Public License, version 2 (GPL-2.0)**, or
* **MIT License**

---

## 2. Legacy OmnibandTk & Variant Sources

The C and Tcl/Tk source files written by Tim Baker (`OmnibandTk/`, `AngbandTk/`, `ZAngbandTk/`, `KAngbandTk/`, `OAngbandTk/`, `dbwin/`), subsequent community maintenance from **angbandplus-omnibandtk**, and the upstream game engines are distributed under the traditional **Angband Licence**:

> Copyright © 1997–2002 Tim Baker  
> Copyright © 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke  
> Copyright © 1997–2001 Topi Ylinen, Robert Ruehlmann, and the ZAngband Development Team  
> Copyright © Ken Wigle (KAngband)  
> Copyright © Leon Marrick, Bahman Rabii (OAngband)  
>
> This software may be copied and distributed for educational, research, and not for profit purposes provided that this copyright and statement are included in all such copies. Other copyrights may also apply.

---

## 3. Third-Party Libraries & Extensions

* **Tcl/Tk 8.5.7:** Licensed under the open-source Tcl/Tk BSD-style license (Copyright © Regents of the University of California, Sun Microsystems, Inc., Scriptics Corporation, ActiveState Corporation, and other parties).
* **TkHTML (`TkHTML/`):** Copyright © D. Richard Hipp; distributed under open-source BSD/public-domain-style terms as noted in the source headers.
* **TclZip (`TclZip/`):** Distributed under open-source Tcl/zlib terms; uses `zlib` (Copyright © Jean-loup Gailly and Mark Adler).
* **Togl / OpenGL & Audio Extensions (if bundled):** Governed by their respective open-source licenses in their subdirectory headers.

---

## 4. Tilesets, Graphics, and Audio Assets

* **16x16 & 32x32 Tilesets:** Includes artwork by **Adam Bolt**, **David Gervais**, and contributors; distributed under the original non-commercial Angband asset terms (see bundled `ReadMe` directories).
* **Sound Effects:** Includes audio samples packaged with OmnibandTk/AngbandTk (such as Dubtrain sound sets); see the bundled `ReadMe` directories for original asset credits and distribution terms.
