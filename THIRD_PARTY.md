# Third-party code

Chem Game's own code is under the MIT licence ([LICENSE](LICENSE)). Its data is under other terms:
[data/LICENSE.md](data/LICENSE.md). This file has the notices of the code it takes from others.

| What | Where | Copyright | Licence | In a packaged game |
|---|---|---|---|---|
| Godot Engine 4.7 | the engine the game runs in | 2014-present Godot Engine contributors; 2007-2014 Juan Linietsky, Ariel Manzur | MIT, below | yes |
| what Godot itself takes from others | inside Godot | each its own | listed in Godot's `COPYRIGHT.txt`, packed beside the game as `GODOT_COPYRIGHT.txt` | yes |
| godot-cpp | `native/extern/godot-cpp` | 2017-present Godot Engine contributors | MIT, below | yes |
| JSON for Modern C++ 3.11.3 | `native/extern/nlohmann` | 2013-2023 Niels Lohmann | MIT, below | yes |
| fdlibm | `native/core/src/math.cpp`: its algorithms and constants, rewritten | 1993, 2004 Sun Microsystems, Inc. | its own notice, below | yes |
| doctest 2.4.12 | `native/extern/doctest` | 2016-2023 Viktor Kirilov | MIT, below | no: tests alone |
| GUT 9.6.0 | `engines/godot/addons/gut` | its `LICENSE.md` | MIT; its fonts the SIL Open Font License (`fonts/OFL.txt`) | no: tests alone |

The Windows package also carries Microsoft's C++ runtime, as its redistribution terms allow.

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
