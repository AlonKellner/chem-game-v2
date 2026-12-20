"""A molecule as the game's tables layer holds one (`chemdata::Molecule`, native/core/include/chem/smiles.hpp):
atoms with their element, charge and hydrogens, and bonds with their order. Nothing more.

The research reads SMILES with RDKit, which takes all of SMILES where the game's reader takes a subset; what the
student's features (features.py) may use is only what is in `Graph`, so the native port needs nothing RDKit knows.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from rdkit import Chem, RDLogger

RDLogger.DisableLog("rdApp.*")  # a dataset's odd rows are counted by their callers, not printed one by one


@dataclass
class Graph:
    symbol: list[str] = field(default_factory=list)  # "C", "Cl": an aromatic atom's too
    number: list[int] = field(default_factory=list)  # the element's atomic number
    charge: list[int] = field(default_factory=list)
    hydrogens: list[int] = field(default_factory=list)  # those it carries, written or implied
    bonds: list[tuple[int, int, int]] = field(default_factory=list)  # (a, b, order): 1, 2, 3; 0 aromatic

    def __len__(self) -> int:
        return len(self.symbol)

    def neighbours(self) -> list[list[int]]:
        out: list[list[int]] = [[] for _ in self.symbol]
        for a, b, _ in self.bonds:
            out[a].append(b)
            out[b].append(a)
        return out


def mol_of(smiles: str):
    """RDKit's molecule, None where it cannot read the text."""
    if not isinstance(smiles, str) or not smiles.strip():
        return None
    return Chem.MolFromSmiles(smiles.strip())


def canonical(smiles: str) -> str | None:
    """One spelling a constitution: stereo marks dropped, as the game tells no stereoisomers apart."""
    m = mol_of(smiles)
    if m is None:
        return None
    return Chem.MolToSmiles(m, isomericSmiles=False)


def graph_of(smiles: str) -> Graph | None:
    m = mol_of(smiles)
    if m is None:
        return None
    g = Graph()
    for a in m.GetAtoms():
        g.symbol.append(a.GetSymbol())
        g.number.append(a.GetAtomicNum())
        g.charge.append(a.GetFormalCharge())
        g.hydrogens.append(a.GetTotalNumHs())
    for b in m.GetBonds():
        if b.GetIsAromatic():
            order = 0
        else:
            order = {1.0: 1, 2.0: 2, 3.0: 3}.get(b.GetBondTypeAsDouble(), 1)
        g.bonds.append((b.GetBeginAtomIdx(), b.GetEndAtomIdx(), order))
    return g


def components(g: Graph) -> int:
    """How many pieces the graph is in (a salt's ions, a hydrate's waters)."""
    seen = [False] * len(g)
    nb = g.neighbours()
    n = 0
    for s in range(len(g)):
        if seen[s]:
            continue
        n += 1
        stack = [s]
        seen[s] = True
        while stack:
            a = stack.pop()
            for b in nb[a]:
                if not seen[b]:
                    seen[b] = True
                    stack.append(b)
    return n


def ring_bonds(g: Graph) -> list[bool]:
    """Which bonds lie on a ring: those that are not bridges (Tarjan's low-link, without recursion)."""
    n = len(g)
    adj: list[list[tuple[int, int]]] = [[] for _ in range(n)]
    for k, (a, b, _) in enumerate(g.bonds):
        adj[a].append((b, k))
        adj[b].append((a, k))
    order = [-1] * n
    low = [0] * n
    bridge = [False] * len(g.bonds)
    clock = 0
    for root in range(n):
        if order[root] != -1:
            continue
        order[root] = low[root] = clock
        clock += 1
        stack = [(root, -1, 0)]  # (atom, the bond it was reached by, the next neighbour to try)
        while stack:
            a, via, i = stack.pop()
            if i < len(adj[a]):
                stack.append((a, via, i + 1))
                b, k = adj[a][i]
                if k == via:
                    continue
                if order[b] == -1:
                    order[b] = low[b] = clock
                    clock += 1
                    stack.append((b, k, 0))
                else:
                    low[a] = min(low[a], order[b])
            elif via != -1:
                p = g.bonds[via][0] if g.bonds[via][1] == a else g.bonds[via][1]
                low[p] = min(low[p], low[a])
                if low[a] > order[p]:
                    bridge[via] = True
    return [not x for x in bridge]
