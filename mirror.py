import sys
from functools import reduce
from operator import xor
from pathlib import Path


def cost(rows, side):
    total = 0
    for index, row in enumerate(rows):
        others = [index ^ 1]
        if index // 2 % side:
            others.append((index - 2) ^ 1)
        if index >= 2*side:
            others.append((index - 2*side) ^ 1)
        for other in others:
            total += sum(left != right for left, right in zip(row, rows[other]))
    return total


def mirror(rows, side):
    for stride in (1, side):
        for half in (0, 1):
            selected = [idx for idx in range(len(rows)) if (idx // (2*stride)) % side // (side//2) == half]
            fixed = [idx ^ (2*stride*(side-1)) for idx in selected]
            columns = [col for col in zip(*rows) if all(col[idx] == col[fixed[0]] for idx in fixed)]
            if len(columns) != side**2//2:
                continue
            if any(len({col[idx] for idx in selected}) > 1 for col in zip(*rows) if col not in columns):
                continue
            result = ['']*len(rows)
            axes = 'IXZY'
            parity = ''.join(axes[reduce(xor, (axes.index(col[idx]) for idx in selected))] for col in columns)
            other = ''.join(col[fixed[0]] for col in columns)
            if other not in (parity, 'I'*len(other)):
                continue
            for source, target in zip(selected, fixed):
                own = ''.join(col[source] for col in columns)
                relative = ''.join(axes[axes.index(left)^axes.index(right)] for left, right in zip(own, other))
                result[source] = relative + parity
                result[target] = 'I'*len(own) + ''.join(axes[axes.index(left)^axes.index(right)] for left, right in zip(relative, parity))
            yield result


if __name__ == '__main__':
    best = {8: 10000, 16: 20000}
    for file in sys.argv[1:]:
        data = Path(file).read_text().splitlines()
        side = int(len(data[0])**0.5)
        for rows in mirror(data, side):
            score = cost(rows, side)
            if score < best[side]:
                print(side, file, score)
                best[side] = score
                Path(f'scratch/mirror{side}').write_text('\n'.join(rows)+'\n')
