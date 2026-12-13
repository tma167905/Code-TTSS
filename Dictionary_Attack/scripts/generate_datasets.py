"""Generate reproducible numeric workloads (not password dictionaries)."""
import argparse
import json
import random
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=Path('datasets'))
    parser.add_argument('--sizes', type=int, nargs='+', default=[10000, 100000, 1000000])
    parser.add_argument('--seed', type=int, default=42)
    args = parser.parse_args()
    if any(n < 0 for n in args.sizes) or len(set(args.sizes)) != len(args.sizes):
        parser.error('Sizes must be nonnegative and unique')
    args.out.mkdir(parents=True, exist_ok=True)
    records = []
    for n in args.sizes:
        rng = random.Random(args.seed)
        path = args.out / f'dataset_{n}.txt'
        with path.open('w', encoding='ascii', newline='\n') as f:
            for _ in range(n):
                f.write(f'{rng.getrandbits(32)}\n')
        records.append({'file': path.name, 'count': n, 'bytes': path.stat().st_size, 'seed': args.seed})
    (args.out / 'metadata.json').write_text(json.dumps(records, indent=2), encoding='utf-8')


if __name__ == '__main__':
    main()
