# TDD 267: links by kind, each process walking its own list (T-CORE-8, part 2)

GAME_SPEC §4.8. This is the second part of the redesign's T-CORE-8 (`docs/roadmap/REDESIGN.md`), for R-CORE-2. The parts
around it:
- 266 came before: the step's parts, the process on each ledger entry, and masks.
- 268 comes next: cell roles.

The physics knobs (T-KNOB-1, Stages 269 to 271) stand on all three.

**No behaviour changes.** Every digest, record and session is as it was. Each list is walked in edge index order, the
order the whole scan met the edges in.

The user's choice for this stage, on 2026-12-07, was "kinds and lists":
- explicit kinds;
- the world keeps each kind's list and each cell's own edges;
- each process walks its own list;
- contacts and ports are found without a scan;
- a circuit's elements join the graph;
- `Edge`'s fields stay as they are (not split into arrays).

## 1. What T-CORE-8 asks, and this stage's share

`REDESIGN.md` §4, T-CORE-8 asks for "typed links … each process with its links". Today:
- `Edge` is one struct with every link's fields;
- each process scans every edge for the ones it moves along;
- an electrode's contacts and a tube's ports are found by scanning every edge for the rod's or the slug's.

This stage makes a link's kind explicit and lists each kind's edges, so a process reads its own links and no others.

## 2. Decisions

**The kind follows from the edge.**
- `link_kinds(Edge)` reads the fields that make an edge a link of each kind: drain, work, column, side, mouth, conduit,
  tube, pump (§4.8's table).
- No field is added, so nothing new is saved: a load makes the kinds from the edges, as a build does.
- An edge may be several kinds. A tube's run is also a conduit, and every edge with a conductance is in the heat network.

**Lists are exact, in index order.**
- `World::links(kind)` holds the indices of the edges that are links of that kind, in ascending order.
  `World::edges_of(cell)` holds each cell's own edges.
- They are kept at the one place each such field is written:
  - an edge made at runtime: `connect`, a layer's column, a split's side, a tube's runs and ends (`adjoin`);
  - each setter: power, exchange, convection, pump, conduit, drain, tube (`relink`).
- A value set back to nought takes the edge off its kind's list.
  - A sticky list (once a kind, always on it) would not do: it would make a world differ from its own saved and loaded
    copy, whose lists come from the fields alone.
- `links_kept()` checks the lists against those a build would make. The random sweep asks it after every step of
  every world held off at random.

**Each process walks its list.**
- The work, the pumps, the drains, the mouths' exchange, the closure's conduits, and the columns and sides each walk
  their own kind's list.
- Walks from a cell walk that cell's list. These are:
  - the gas tree;
  - an electrode's contacts and a tube's ports;
  - the circuit's liquid paths;
  - the overflow's spill edge;
  - gravity's and the surface's edges.
- The circuit's energy tree takes the union of its cells' lists, sorted, in place of every edge.
- **The work's remainders.** `do_work` cleared the kept remainder of every edge it skipped, so it still does. Before
  walking its list, it clears the remainder of each edge that is not on it. Without that, a stirrer turned off and on
  again would carry an old remainder, and the digest would move.

**A circuit's elements are links.**
- `World::circuit_links()` gives each element its two nodes:
  - an electrode's terminal is its rod's cell;
  - a junction (a terminal that is no electrode's) is a node past the cells.
- `World::joined(cell)` is one part of the bench: the cells reached by open edges and the circuit's links.
  - A reservoir is reached and goes no further. Otherwise the room's air would join every vessel into one.
  - This is what the cell roles (268) and a knob's scope by area (269) read.

**What stays as it was.**
- An electrode's contact and a tube's port are still made in the step, where a liquid first wets a rod or a port.
  - Making them when the bench changes would put their edges earlier in the list. The edges' order is the save's, and
    the digest reads the save, so every digest would move.
  - The lists find them in place of a scan of every edge.
  - Gel runs are made by the build already.
- The heat network takes every edge with a conductance. Heat is no kind of its own, so the heat walk is unchanged.
- The guide's walks and the flow rows' loops read every edge's flows. These are not one process's links, so they
  stay as they are.
- cd's Stage 264 (`spill_to`) has not landed. It becomes a link or a role when it does (268 at the latest).

## 3. What was measured

| Check | Result |
|---|---|
| `test_links.cpp`: kinds listed in index order | Lists follow connect, a drain, power and exchange set, and power set back to 0. `edges_of` is in index order. A copy keeps its lists. All match a scan of every edge |
| `test_links.cpp`: a circuit's links | Three terminals (two rods and a junction), with leads from one rod through the junction to the other: `joined(a)` is a, the other rod's cell and the room; `joined(b)`, a third vessel, is b and the room |
| `test_links.cpp`: 400 random changes | Each setter at random values, including back to nought, on random edges. `links_kept` holds after each one |
| `test_sweeps.cpp`: the parts held off at random (2000 worlds, 60 steps each) | `links_kept` after every step. Every check holds |
| Every `chem_tests` entry | Passed: no digest, flow or result moved |
| `make verify-check`, `make sessions-check` (this Mac) | Every golden record and session the same, digest for digest |
| `chem_tests` under ASan and UBSan (Linux's runners) | Every shard passed (39.7 min) |

## Open

- The heat network's walk is not a list: it takes every edge with a conductance. A heat knob (H1, Stage 269) is a mask
  and needs no list.
- Contacts and ports made when the bench changes would let the step stop making edges. That needs a change to edge
  order, and so a re-recording, with the user's approval: it is not this stage's.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §4.8 | done |
| 2 | The core: `LinkKind`, `link_kinds`, the lists and their keeping, each process's walk, `circuit_links`, `joined` | done |
| 3 | Tests: `test_links.cpp`, `links_kept` in the masked sweep | done |
| 4 | Records: every digest, record and session as it was; `chem_tests` under the sanitizers on Linux | done |
| 5 | The user's sign-off | signed off 2026-12-07 ("Approved, land 267"); next, Stage 268: cell roles |
