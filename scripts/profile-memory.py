#!/usr/bin/env python3
"""Sample Android memory via ADB. No FPS or thermal estimates from memory dumps."""
import argparse, csv, pathlib, re, subprocess, sys, time

PACKAGES = {
    'bloodborne': 'com.ducvd89.bloodborne', 'tlou': 'com.daedalus.tlou.remastered',
    'tloups3': 'com.armsx3', 'tloups3play': 'com.armsx3.play',
    'regenesis': 'org.regenesis.console', 'gow': 'com.luisxl.gowcollection',
    'nfsu': 'com.nfsu1.androidevolved', 'nfsu2': 'com.nfsu2.androidevolved',
    'nfsmw': 'com.nfsmw.androidevolved', 'nfscarbon': 'com.nfscarbon.androidevolved',
}

def parse_system(text):
    values = dict((key, int(val)) for key,val in re.findall(r'^(MemTotal|MemAvailable):\s+(\d+)\s+kB\s*$',text,re.M))
    if set(values) != {'MemTotal','MemAvailable'} or not 0 < values['MemAvailable'] <= values['MemTotal']:
        raise ValueError('Missing/invalid system memory fields')
    return values['MemTotal'],values['MemAvailable']

def parse_processes(text, package):
    # Per-process App Summary; do not sum summary lines from global/system totals.
    headers=list(re.finditer(r'^\s*\*\* MEMINFO in pid (\d+) \[([^\]]+)\] \*\*\s*$',text,re.M))
    seen=set(); total=0
    for i,h in enumerate(headers):
        pid,name=h.groups()
        if name != package and not name.startswith(package+':'): continue
        block=text[h.end():headers[i+1].start() if i+1<len(headers) else len(text)]
        matches=re.findall(r'\bTOTAL PSS:\s*([\d,]+)\b',block)
        if pid in seen or len(matches)!=1: raise ValueError('Missing/ambiguous per-process PSS')
        seen.add(pid); total+=int(matches[0].replace(',',''))
    if not seen or total<=0: raise ValueError('No valid running game process; start gameplay first')
    return len(seen),total

def adb(*args):
    return subprocess.run(['adb',*args],check=True,capture_output=True,text=True,timeout=30).stdout.replace('\r','')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('game',choices=PACKAGES);p.add_argument('output',type=pathlib.Path)
    p.add_argument('--samples',type=int,default=120);p.add_argument('--interval',type=float,default=30)
    a=p.parse_args()
    if not 1<=a.samples<=720 or not 5<=a.interval<=300:p.error('samples 1..720; interval 5..300 seconds')
    package=PACKAGES[a.game]
    try:
        if adb('get-state').strip()!='device':raise ValueError('No ready ADB device')
        if not adb('shell','pm','path',package).startswith('package:'):raise ValueError('Package not installed')
        start=time.monotonic()
        with a.output.open('x',newline='') as f:
            w=csv.writer(f);w.writerow(['elapsed_s','total_kib','available_kib','game_pss_kib','processes','budget_kib','reserve_kib','memory_gate'])
            for i in range(a.samples):
                total,avail=parse_system(adb('shell','cat','/proc/meminfo'))
                count,pss=parse_processes(adb('shell','dumpsys','meminfo',package),package)
                budget=min(850*1024,total//4);reserve=max(512*1024,total//5)
                w.writerow([round(time.monotonic()-start,2),total,avail,pss,count,budget,reserve,'WITHIN_BUDGET' if pss<=budget and avail>=reserve else 'INVESTIGATE']);f.flush()
                if i+1<a.samples:time.sleep(max(0,start+(i+1)*a.interval-time.monotonic()))
    except (OSError,subprocess.SubprocessError,ValueError) as e:
        print(f'Incomplete capture: {e}',file=sys.stderr);return 1
    print(f'Complete memory capture: {a.output}. Package PSS only; separately named native child processes and GPU allocations may be missing. Not an FPS/compatibility result.');return 0

if __name__=='__main__':sys.exit(main())
