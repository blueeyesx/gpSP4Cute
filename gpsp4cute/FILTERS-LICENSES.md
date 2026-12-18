Third-party image scaler sources bundled in this directory

- hq2x.cpp, hq2x.h, interp.h: Advance project, copyright Andrea Mazzoleni.
  GNU GPL version 2 or later; upstream MAME linking exception is retained.
  Source: https://github.com/TASEmulators/desmume/tree/master/desmume/src/filter
- 2xsai.cpp: Super 2xSaI implementation distributed by DeSmuME under GPLv2 or later.
  Source: https://github.com/TASEmulators/desmume/blob/master/desmume/src/filter/2xsai.cpp
- xbrz.cpp and xbrz.h: xBRZ by Zenju, DeSmuME-modified implementation, GNU GPLv3
  with upstream MAME linking exception retained.
  Source: https://github.com/TASEmulators/desmume/tree/master/desmume/src/filter

Original source copyright and license notices are preserved in imported files.
The main project is GPL version 2 or (at your option) any later version.

The Super 2xSaI wrapper adds replicated edge padding before filtering to keep
its neighborhood sampling inside the allocated source image.

- fsr1_cpu.cpp and fsr1_cpu.h: scalar CPU adaptation of AMD FidelityFX Super Resolution 1.0 EASU + RCAS algorithms, based on FidelityFX-FSR 1.0.2 by AMD. MIT License; see the upstream license at https://github.com/GPUOpen-Effects/FidelityFX-FSR/blob/master/LICENSE.txt. This is a CPU-side adaptation; it does not include the upstream GPU shader portability header.
