import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def check(directory):
    checker_env = os.environ.get('CHECKER')
    if not checker_env:
        raise SystemExit('Set CHECKER to the path of the official hubbard-encoding-cost tests/check.py.')
    checker = Path(checker_env)
    output = subprocess.check_output([sys.executable, str(checker), directory], text=True)
    print(output, end='')
    result = json.loads(output)
    assert result['valid']
    return result['costs']


if __name__ == '__main__':
    if '--jw' in sys.argv:
        with tempfile.TemporaryDirectory() as tmp:
            for side in (8, 16):
                sites = side**2
                with (Path(tmp) / f'majoranas_L{side}.txt').open('w') as out:
                    for site in range(sites):
                        for qubit in (site, sites + site):
                            for axis in 'XY':
                                print('Z'*qubit + axis + 'I'*(2*sites-qubit-1), file=out)
            assert check(tmp) == {'8': 2720, '16': 19264}
    else:
        costs = check('submission')
        assert costs['8'] <= 2108 and costs['16'] <= 10084
