import argparse
import csv
from collections import defaultdict
from pathlib import Path
import matplotlib.pyplot as plt

p=argparse.ArgumentParser()
p.add_argument('--summary',default='results/summary.csv')
p.add_argument('--out',default='results/plots')
a=p.parse_args(); out=Path(a.out); out.mkdir(parents=True,exist_ok=True)
with open(a.summary,newline='') as f: rows=list(csv.DictReader(f))
for n in sorted({int(r['n']) for r in rows}):
    groups=defaultdict(list)
    for r in rows:
        if int(r['n'])==n: groups[(r['mode'],r['schedule'],r['group_size'],r['sched_chunk'],r['rounds'])].append(r)
    for metric,label in [('compute_speedup','Compute speedup'),('compute_efficiency','Compute efficiency'),('par_compute_s_median','Compute time (s)'),('total_speedup','Total speedup')]:
        fig,ax=plt.subplots(figsize=(9,5))
        for key,series in groups.items():
            series.sort(key=lambda r:int(r['actual_threads']))
            x=[int(r['actual_threads']) for r in series]; y=[float(r[metric]) for r in series]
            ax.plot(x,y,marker='o',label=f'{key[0]} {key[1]} k={key[2]} q={key[3]} r={key[4]}')
        ax.set(xlabel='Actual threads',ylabel=label,title=f'{label} | N={n:,}')
        ax.grid(alpha=.25); ax.legend(fontsize=7); fig.tight_layout(); fig.savefig(out/f'{n}_{metric}.png',dpi=150); plt.close(fig)
