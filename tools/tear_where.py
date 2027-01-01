import sys, collections
# W mark frame changed over_changed torn over_torn w0..w5 ow0..ow5
names = ['no glass', 'glass over glass', 'liquid', 'empty |dx|>=0.8', 'empty 0.6-0.8', 'empty <0.6']
rows = collections.defaultdict(list)
for line in open(sys.argv[1], errors='replace'):
	if line.startswith('W '):
		p = line.split()
		v = list(map(int, p[-17:]))
		rows['_'.join(p[1:-17])].append(v)
		rows['all'].append(v)
def mean_share(fr, drop=(), over=False):
	s = n = 0
	for v in fr:
		ch, och, t, ot, w, ow = v[1], v[2], v[3], v[4], v[5:11], v[11:17]
		if over:
			if och <= 0: continue
			s += (ot - sum(ow[k] for k in drop)) / och; n += 1
		else:
			n += 1
			s += (t - sum(w[k] for k in drop)) / ch if ch > 0 else 0.0
	return 100 * s / max(n, 1)
for m, fr in rows.items():
	w = [sum(v[5 + k] for v in fr) for k in range(6)]
	ow = [sum(v[11 + k] for v in fr) for k in range(6)]
	tot, otot = sum(w), sum(ow)
	print(f'== {m}: {len(fr)} judged frames, torn {tot}, over torn {otot}')
	for k in range(6):
		print(f'  {names[k]:18s} {w[k]:7d} ({100*w[k]/max(tot,1):5.1f} %)   over {ow[k]:7d} ({100*ow[k]/max(otot,1):5.1f} %)')
	print(f'  share {mean_share(fr):.2f}  over_share {mean_share(fr, over=True):.2f}')
	for lab, d in [('empty rims right (>=0.8)', (3,)), ('empty rims right (>=0.6)', (3, 4)), ('all empty glass right', (3, 4, 5)), ('empty + glass over glass right', (1, 3, 4, 5))]:
		print(f'  if {lab:32s}: share {mean_share(fr, d):.2f}  over_share {mean_share(fr, d, True):.2f}')
