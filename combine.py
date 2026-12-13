from functools import reduce
from operator import xor
from pathlib import Path
from random import Random
import sys

from mirror import cost


def halves(rows):
    axes = 'IXZY'
    for stride in (1, 8):
        for start in (0, 7):
            for reverse in (False, True):
                selected = [2*(stride*abs(start-depth) + 8//stride*(7-offset if reverse else offset))+axis
                            for depth in range(4) for offset in range(8) for axis in range(2)]
                fixed = [idx ^ (14*stride) for idx in selected]
                columns = [col for col in zip(*rows) if len({col[idx] for idx in fixed}) == 1]
                if len(columns) != 32:
                    continue
                if any(len({col[idx] for idx in selected}) > 1 for col in zip(*rows) if col not in columns):
                    continue
                rel = [[axes.index(col[idx]) ^ axes.index(col[fixed[0]]) for col in columns] for idx in selected]
                parity = [reduce(xor, col) for col in zip(*rel)]
                first = [''.join(axes[val ^ mask] for val, mask in zip(row, parity)) for row in rel]
                second = [''.join(axes[val] for val in row) for row in rel]
                yield first, second, ''.join(axes[val] for val in parity)


def join(left, right):
    return [row+'I'*32 for row in left[0]] + [left[2]+right[1][idx^48] for idx in range(64)]


if __name__ == '__main__':
    pool = []
    for file in sys.argv[1:]:
        for item in halves(Path(file).read_text().splitlines()):
            if cost(join(item,item),8) <= 1058:
                pool.append(item)
    rng = Random(12)
    print(len(pool))
    for index in range(500):
        rows = join(rng.choice(pool),rng.choice(pool))
        Path(f'scratch/join{index}').write_text('\n'.join(rows)+'\n')
