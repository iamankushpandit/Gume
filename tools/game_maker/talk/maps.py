# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A little map with a way through it: walls, and things put beside the way."""

import random
from collections import deque


def way(rows, start="P", goal="G", shut=""):
    """The shortest way from one letter to another, or to a place; None if
    there is none. `shut` are letters to keep off besides the walls."""
    at = {c: (x, y) for y, row in enumerate(rows) for x, c in enumerate(row) if c in (start, goal)}
    if isinstance(goal, tuple):
        at[goal] = goal
    if len(at) < 2:
        return None
    back, todo = {at[start]: None}, deque([at[start]])
    while todo:
        here = todo.popleft()
        if here == at[goal]:
            path = []
            while here:
                path.append(here)
                here = back[here]
            return path[::-1]
        x, y = here
        for nx, ny in ((x + 1, y), (x, y + 1), (x - 1, y), (x, y - 1)):
            if 0 <= ny < len(rows) and 0 <= nx < len(rows[0]) and (nx, ny) not in back and rows[ny][nx] not in "#" + shut:
                back[nx, ny] = here
                todo.append((nx, ny))
    return None


def make(wide, high, extra):
    """`extra` is how many of each further letter to put down, off the way.
    The same asking gives the same map."""
    rng = random.Random("%d %d" % (wide, high))
    for _ in range(400):
        cells = [["#" if rng.random() < 0.28 else "." for _ in range(wide)] for _ in range(high)]
        cells[0][0], cells[-1][-1] = "P", "G"
        path = way(["".join(r) for r in cells])
        if path and len(path) > wide + high - 1:
            break           # it bends: there is something to find
    else:
        cells = [["."] * wide for _ in range(high)]
        cells[0][0], cells[-1][-1] = "P", "G"
        path = way(["".join(r) for r in cells])
    for _ in range(60):
        done = _put([list(r) for r in cells], path, extra, rng)
        if all(way(done, "P", (x, y), "DW") for y, r in enumerate(done) for x, c in enumerate(r) if c == "C"):
            return done
    return _put(cells, path, {k: n for k, n in extra.items() if k == "C"}, rng)


def _put(cells, path, extra, rng):
    high, wide = len(cells), len(cells[0])
    spare = [(x, y) for y in range(high) for x in range(wide) if cells[y][x] == "." and (x, y) not in path]
    walls = [(x, y) for y in range(high) for x in range(wide) if cells[y][x] == "#"
             and any((x + a, y + b) in path for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
    rng.shuffle(spare)
    rng.shuffle(walls)
    for letter, many in extra.items():
        for _ in range(many):
            if spare or walls:
                x, y = (spare or walls).pop()
                cells[y][x] = letter
    return ["".join(r) for r in cells]
