import itertools
import sys
from pathlib import Path


def junctions(rows):
    columns = list(zip(*rows))
    supports = [{idx for idx, val in enumerate(col) if val != 'I'} for col in columns]
    edges = set()
    for first, second in itertools.permutations(range(len(columns)), 2):
        if supports[first] < supports[second] and not any(supports[first] < other < supports[second] for other in supports):
            edges.add((first, second))
            edges.add((second, first))
    clusters = {frozenset([idx]) for idx in range(len(columns))}
    for depth in range(5):
        clusters = {group | {other} for group in clusters for first, other in edges if first in group and other not in group}
    size = [max(col.count(axis) for axis in 'IXYZ') for col in columns]
    for group in sorted(clusters, key=lambda group: sum(size[idx] for idx in group)):
        print(*sorted(group))


if __name__ == '__main__':
    junctions(Path(sys.argv[1]).read_text().splitlines())
