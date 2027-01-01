# Third-party code

Chem Game's own code is under the MIT licence ([LICENSE](LICENSE)). Its data is under other terms:
[data/LICENSE.md](data/LICENSE.md). This file has the notices of the code it takes from others.

| What | Where | Copyright | Licence | In a packaged game |
|---|---|---|---|---|
| Godot Engine 4.7 | the engine the game runs in; the rule by which it cuts a polygon, in `native/game/src/drawable.cpp` (after its `core/math/triangulate.cpp`) | 2014-present Godot Engine contributors; 2007-2014 Juan Linietsky, Ariel Manzur | MIT, below | yes |
| what Godot itself takes from others | inside Godot | each its own | listed in Godot's `COPYRIGHT.txt`, packed beside the game as `GODOT_COPYRIGHT.txt` | yes |
| godot-cpp | `native/extern/godot-cpp` | 2017-present Godot Engine contributors | MIT, below | yes |
| JSON for Modern C++ 3.11.3 | `native/extern/nlohmann` | 2013-2023 Niels Lohmann | MIT, below | yes |
| fdlibm | `native/core/src/math.cpp`: its algorithms and constants, rewritten | 1993, 2004 Sun Microsystems, Inc. | its own notice, below | yes |
| Open Sans 3.003 (SemiBold, Bold) | `data/fonts/`: the screen's font, the file the game draws with (Stage 1240) | 2020 The Open Sans Project Authors | SIL Open Font License 1.1, `data/fonts/OFL.txt` (packed beside the game as `FONT_LICENSE.txt`) | yes |
| doctest 2.4.12 | `native/extern/doctest` | 2016-2023 Viktor Kirilov | MIT, below | no: tests alone |
| GUT 9.6.0 | `engines/godot/addons/gut` | its `LICENSE.md` | MIT; its fonts the SIL Open Font License (`fonts/OFL.txt`) | no: tests alone |

The Windows package also carries Microsoft's C++ runtime, as its redistribution terms allow.

## Data taken from others' software

- **PHREEQC** (U.S. Geological Survey): the ions' mixing terms and their change with temperature in `data/solutions.json` are
  numbers of its `pitzer.dat`, chosen for the ions the game has and written in the game's own layout (Stages 321 and 341). The game's file is not the
  original: that is at <https://github.com/usgs-coupled/phreeqc3>. Its notice is below.
- **thermo** (Copyright (C) 2016-2020 Caleb Bell, MIT, below): Joback and Reid's group table in `data/estimators.json`, 24 of
  its 41 groups.

## The smell track's research files

`tools/smell/`, `bench/smell/` and `docs/TDD_593_SMELL_FROM_STRUCTURE.md` are covered by neither the MIT licence nor CC BY 4.0. They
hold words from others' sources, some 220 labels of a set that joins Leffingwell's (CC BY-NC 4.0) to a scrape of The Good Scents
Company, which states no terms. Their terms are in `tools/smell/TERMS.md` and `bench/smell/TERMS.md` where those files are
present, and in `tools/smell/sources.json`. No package carries them.

## fdlibm

    Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
    Copyright (C) 2004 by Sun Microsystems, Inc. All rights reserved. (e_exp.c)

    Developed at SunSoft, a Sun Microsystems, Inc. business.
    Permission to use, copy, modify, and distribute this
    software is freely granted, provided that this notice
    is preserved.

## The MIT licence

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

## PHREEQC's user rights notice

    This software and related material (data and (or) documentation),
    contained in or furnished in connection with PHREEQC, are made available
    by the U.S. Geological Survey (USGS) to be used in the public interest
    and in the advancement of science.  You may, without any fee or cost,
    use, copy, modify, or distribute this software, and any derivative works
    thereof, and its supporting documentation, subject to the following
    restrictions and understandings.

    If you distribute copies or modifications of the software and related
    material, make sure the recipients receive a copy of this notice and
    receive or can get a copy of the original distribution.  If the software
    and (or) related material are modified and distributed, it must be
    made clear that the recipients do not have the original and they must
    be informed of the extent of the modifications.  For example, modified
    files must include a prominent notice stating the modifications made, the
    author of the modifications, and the date the modifications were made.
    This restriction is necessary to guard against problems introduced in the
    software by others, reflecting negatively on the reputation of the USGS.

    The software is public property and you therefore have the right to
    the source code, if desired.

    You may charge fees for distribution, warranties, and services provided
    in connection with the software or derivative works thereof.  The name
    USGS can be used in any advertising or publicity to endorse or promote
    any products or commercial entity using this software if specific
    written permission is obtained from the USGS.

    The user agrees to appropriately acknowledge the authors and the USGS
    in publications that result from the use of this software or in products
    that include this software in whole or in part.

    Although this software program has been used by the U.S. Geological
    Survey (USGS), no warranty, expressed or implied, is made by the USGS
    or the U.S. Government as to the accuracy and functioning of the
    program and related program material nor shall the fact of distribution
    constitute any such warranty, and no responsibility is assumed by the
    USGS in connection therewith.

    The authors, the USGS, and the United States Government are not
    obligated to provide the user with any support, consulting, training or
    assistance of any kind with regard to the use, operation, and
    performance of this software nor to provide the user with any updates,
    revisions, new versions, or "bug fixes."

    The user assumes all risk for any damages whatsoever resulting from
    loss of use, data, or profits arising in connection with the access,
    use, quality, or performance of this software.
