#!/usr/bin/env python3
"""Extract paired measured/filtered NTC data from a Slave's saved PuTTY log."""
import argparse,csv,re,sys
PATTERN=re.compile(r'NTC_DSP: t_ms=(\d+) raw=(\d+) measured_cC=(-?\d+) filtered_cC=(-?\d+)')
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('log',help='One Slave log; do not mix clocks from different boards')
    p.add_argument('csv',help='Output CSV for Excel, MATLAB or Python')
    a=p.parse_args();count=0
    with open(a.log,encoding='utf-8',errors='replace') as src,open(a.csv,'w',newline='',encoding='utf-8') as dst:
        w=csv.writer(dst);w.writerow(['timestamp_ms','raw_adc','measured_centi_c','filtered_centi_c','measured_c','filtered_c'])
        for line in src:
            m=PATTERN.search(line)
            if m:
                t,raw,measured,filtered=map(int,m.groups())
                w.writerow([t,raw,measured,filtered,f'{measured/100:.2f}',f'{filtered/100:.2f}']);count+=1
    print(f'{count} paired measurements exported.',file=sys.stderr)
    if not count:raise SystemExit('No NTC_DSP lines found; use the updated Slave firmware console log.')
if __name__=='__main__':main()
