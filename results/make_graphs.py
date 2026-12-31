import csv
from pathlib import Path

rows=list(csv.DictReader(open('results/benchmark_10k_100k_real.csv')))
out=Path('results/graphs')
out.mkdir(exist_ok=True)

def svg_bar_chart(title, labels, values, filename, width=900, height=420):
    if not values: return
    maxv=max(values)
    if maxv==0: maxv=1
    pad_l, pad_r, pad_t, pad_b = 70, 30, 50, 90
    chart_w = width - pad_l - pad_r
    chart_h = height - pad_t - pad_b
    n=len(values)
    bar_w = chart_w / max(n,1) * 0.6
    gap = chart_w / max(n,1) * 0.4
    parts=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">']
    parts.append(f'<style>text{{font-family:Arial,sans-serif;font-size:12px}}</style>')
    parts.append(f'<rect width="100%" height="100%" fill="white"/>')
    parts.append(f'<text x="{width/2}" y="24" text-anchor="middle" font-size="16">{title}</text>')
    # axis
    x0=pad_l; y0=pad_t+chart_h
    parts.append(f'<line x1="{x0}" y1="{pad_t}" x2="{x0}" y2="{y0}" stroke="black"/>')
    parts.append(f'<line x1="{x0}" y1="{y0}" x2="{x0+chart_w}" y2="{y0}" stroke="black"/>')
    for i in range(5):
        v=maxv*i/4
        y=y0 - chart_h*i/4
        parts.append(f'<line x1="{x0-4}" y1="{y}" x2="{x0}" y2="{y}" stroke="black"/>')
        parts.append(f'<text x="{x0-8}" y="{y+4}" text-anchor="end">{v:.2g}</text>')
    for i,(lab,val) in enumerate(zip(labels,values)):
        x=x0 + i*(bar_w+gap) + gap/2
        h=0 if maxv==0 else (val/maxv)*chart_h
        y=y0-h
        parts.append(f'<rect x="{x}" y="{y}" width="{bar_w}" height="{h}" fill="#4e79a7"/>')
        parts.append(f'<text x="{x+bar_w/2}" y="{y-4}" text-anchor="middle" font-size="10">{val:.2g}</text>')
        parts.append(f'<text x="{x+bar_w/2}" y="{y0+15}" text-anchor="middle" font-size="10">{lab}</text>')
    parts.append('</svg>')
    Path(filename).write_text('\n'.join(parts))

# Graph 1: insert random 100000
vals=[]; labs=[]
for r in rows:
    if r['operation']=='insert' and r['size']=='100000' and r['variant']=='random' and r['decorator']=='without_decorator':
        labs.append(r['storage'].replace('Storage',''))
        vals.append(float(r['median_ns'])/1e6)
svg_bar_chart('Insertion random 100000 (médiane, ms)', labs, vals, out/'insert_100k_random.svg')

# Graph 2: lookup hit 100000
vals=[]; labs=[]
for r in rows:
    if r['operation']=='lookup_hit' and r['size']=='100000' and r['variant']=='random':
        labs.append(r['storage'].replace('Storage',''))
        vals.append(float(r['median_ns'])/1e6)
svg_bar_chart('Recherche exacte (hit) 100000 (médiane, ms)', labs, vals, out/'lookup_hit_100k.svg')

# Graph 3: memory allocations 100000
vals=[]; labs=[]
for r in rows:
    if r['operation']=='memory' and r['size']=='100000':
        labs.append(r['storage'].replace('pmr_','').replace('+new_delete','\nstd').replace('+unsynchronized_pool','\npool'))
        vals.append(float(r['alloc_count']))
svg_bar_chart('Allocations observées PMR 100000 (count)', labs, vals, out/'memory_alloc_100k.svg')

# Graph 4: decorator overhead tree/hash/hybrid 100000
vals=[]; labs=[]
for r in rows:
    if r['operation']=='insert_decorator' and r['size']=='100000':
        labs.append(r['storage'].replace('Storage','') + ('\nplain' if r['variant']=='random_plain' else '\ndeco'))
        vals.append(float(r['median_ns'])/1e6)
svg_bar_chart('Insertion random 100000 avec/sans Decorator (médiane, ms)', labs, vals, out/'decorator_100k.svg')

print('ok')
