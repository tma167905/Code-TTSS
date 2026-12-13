import argparse
import csv
import itertools
import json
import os
import platform
import pathlib
import statistics
import subprocess
import sys


def quantile(values, q):
    v = sorted(values)
    pos = q * (len(v) - 1)
    i = int(pos)
    return v[i] + (pos-i) * (v[min(i+1,len(v)-1)]-v[i])


def summarize(rows):
    result = {}
    for key in ('io_s','init_s','compute_s','final_s','total_s'):
        values = [float(r[key]) for r in rows]
        result[key+'_median'] = statistics.median(values)
        result[key+'_iqr'] = quantile(values,.75)-quantile(values,.25)
        result[key+'_min'] = min(values)
        result[key+'_max'] = max(values)
    return result


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--exe', required=True)
    p.add_argument('--out', default='results')
    p.add_argument('--sizes', nargs='+', type=int, default=[10000,100000,1000000])
    p.add_argument('--threads', nargs='+', type=int, default=[1,2,4])
    p.add_argument('--groups', nargs='+', type=int, default=[64,1024])
    p.add_argument('--schedules', nargs='+', choices=['static','dynamic','guided'], default=['static','dynamic','guided'])
    p.add_argument('--rounds', type=int, default=100)
    p.add_argument('--repeats', type=int, default=5)
    p.add_argument('--sched-chunk', type=int, default=1)
    p.add_argument('--include-direct', action='store_true')
    a = p.parse_args()
    if a.repeats < 5: p.error('at least five repeats required')
    out = pathlib.Path(a.out); out.mkdir(parents=True, exist_ok=True)
    exe = str(pathlib.Path(a.exe).resolve())
    env = {'platform':platform.platform(), 'machine':platform.machine(), 'processor':platform.processor(), 'logical_cpus':os.cpu_count(), 'python':sys.version, 'arguments':vars(a), 'omp_environment':{k:v for k,v in os.environ.items() if k.startswith('OMP_')}}
    try: env['g++'] = subprocess.check_output(['g++','--version'], text=True).splitlines()[0]
    except (OSError,subprocess.CalledProcessError): pass
    (out/'environment.json').write_text(json.dumps(env,indent=2),encoding='utf8')
    configs = list(itertools.product(a.sizes,a.threads,a.schedules,a.groups))
    if a.include_direct: configs += list(itertools.product(a.sizes,a.threads,a.schedules,[0]))
    all_rows=[]; summary=[]
    for idx,(n,t,s,k) in enumerate(configs,1):
        raw=out/f'run_{idx:04}.csv'
        cmd=[exe,'--n',str(n),'--threads',str(t),'--rounds',str(a.rounds),'--schedule',s,'--sched-chunk',str(a.sched_chunk),'--repeats',str(a.repeats),'--output',str(raw)]
        cmd += ['--group',str(k)] if k else ['--direct']
        print(f'[{idx}/{len(configs)}] N={n} P={t} S={s} K={k}',flush=True)
        subprocess.run(cmd,check=True,stdout=subprocess.DEVNULL)
        with raw.open(newline='') as f: rows=list(csv.DictReader(f))
        for r in rows: r['config_id']=idx
        all_rows.extend(rows)
        seq=[r for r in rows if r['mode']=='sequential']; par=[r for r in rows if r['mode']!='sequential']
        b,c=summarize(seq),summarize(par)
        actual=int(par[0]['actual_threads'])
        row={'config_id':idx,'mode':par[0]['mode'],'n':n,'rounds':a.rounds,'requested_threads':t,'actual_threads':actual,'schedule':s,'group_size':k,'sched_chunk':a.sched_chunk,'repeats':a.repeats}
        row.update({'seq_'+key:v for key,v in b.items()}); row.update({'par_'+key:v for key,v in c.items()})
        for metric in ('compute','total'):
            denom=c[metric+'_s_median']; speed=b[metric+'_s_median']/denom if denom else float('nan')
            row[metric+'_speedup']=speed; row[metric+'_efficiency']=speed/actual
        summary.append(row)
    for name,rows in [('raw.csv',all_rows),('summary.csv',summary)]:
        with (out/name).open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)

if __name__=='__main__': main()
