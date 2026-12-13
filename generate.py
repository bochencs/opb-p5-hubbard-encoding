import os
from pathlib import Path
import subprocess
import tempfile

from mirror import cost, mirror


def generate():
    environment = os.environ.copy()
    for option in ('FOUR', 'FIVE', 'ANNEAL'):
        environment.pop(option, None)
    destination = Path('submission')
    destination.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir='.') as directory:
        work = Path(directory).resolve()
        binary = work / 'cliff'
        subprocess.run([os.getenv('CXX', 'clang++'), '-std=c++17', '-O3', '-pthread',
                        'cliff.cpp', '-o', binary], check=True)
        source = Path('seed16.txt').read_text().splitlines()
        block = min(mirror(source, 16), key=lambda rows: cost(rows, 16))
        assert cost(block, 16) == 5046
        reflected = work / 'reflected.txt'
        reflected.write_text('\n'.join(block)+'\n')
        for side, seed, steps, source in [(8, 17, 20, 'seed8.txt'), (16, 123, 15, reflected)]:
            output = work / f'majoranas_L{side}.txt'
            subprocess.run([binary, str(side), '2', source, output, str(steps), str(seed)],
                           check=True, env=environment)
            output.replace(destination / output.name)


if __name__ == '__main__':
    generate()
