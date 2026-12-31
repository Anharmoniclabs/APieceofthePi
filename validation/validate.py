"""Run from an unpacked copy. No device, network, training or pickle reads."""
from pathlib import Path
import csv, hashlib, json, statistics, math, subprocess, sys
from itertools import product
from collections import Counter
import numpy as np
if not __debug__:raise SystemExit('Run without -O')
root=Path(__file__).resolve().parent
D=root/'data'
def rows(n):
    with (D/(n+'.csv')).open() as f:return list(csv.DictReader(f))
def doc(n):return json.loads((D/(n+'.json')).read_text())
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def checked(label,result,target):
    if result!=target: raise ValueError((label,result,target))
    print(label,result,flush=True)
p=doc('Pi-report')
assert p['backend']=='pisp' and all(p['gates'].values())
checked('Pi calls and checked channels',(p['physical_calls'],p['verified_outputs']),(4991,4991*128*128*3))
checked('Fig. 2 upper-right codes',[x[0][2] for x in [p['initial_codes'],p['trained_codes'],p['matrix_only']['refitted_codes']]],[17,49,39])
parts=doc('split')['articles']
checked('Articles',[len(parts[k]) for k in ['train','dev','test']],[2050,285,265])
for i in [0,1]:assert len({v[i] for group in parts.values() for v in group})==2600
reports=[p['test'],p['matrix_only']['reset'],p['matrix_only']['refitted'],p['shuffled_test']]
assert all(q['characters']==24576 and (q['accuracy']*24576).is_integer() for q in reports)
checked('Accuracy (%)',[round(r['accuracy']*100,2) for r in reports],[50.69,22.03,50.39,7.73])
checked('NLL',[round(r['nll'],5) for r in reports],[1.71053,3.23274,1.71918,5.66176])
a,b,c=[r['nll'] for r in reports[:3]]
checked('Reset penalty recovered (%)',round(100*(b-c)/(b-a),2),99.43)
t=rows('steps')
pi,arm=[sorted((r for r in t if r['route']==k and int(r['block'])>0),key=lambda r:int(r['step'])) for k in ('PiSP','ARM')]
assert len(pi)==len(arm)==200 and all((a['step'],a['loss'])==(b['step'],b['loss']) for a,b in zip(pi,arm))
checked('Step ms',[round(1000*statistics.mean(float(r['total']) for r in run),3) for run in (pi,arm)],[139.950,139.936])
checked('Slower Pi layer',sum(float(a['layer_total'])>float(b['layer_total']) for a,b in zip(pi,arm)),200)
# W = P S D. Match each row of W D to exactly one signed row of S.
cube=list(product([-1,1],repeat=3))
def dot(x,y):return sum(a*b for a,b in zip(x,y))
def signs(w,x):return tuple(1 if dot(row,x)>0 else -1 for row in w)
S=tuple(tuple(1-2*(i==j) for j in range(3)) for i in range(3))
gates=[];hist=Counter()
for w in product(cube,repeat=3):
 truth=[signs(w,x) for x in cube]
 hist[len(set(truth))]+=1
 if len(set(truth))!=8:continue
 gates.append([cube.index(y) for y in truth])
 d=tuple(math.prod(c) for c in zip(*w))
 P=[next((j,s) for j,row in enumerate(S) for s in [-1,1] if all(s*a==b*c for a,b,c in zip(row,z,d))) for z in w]
 assert len({j for j,s in P})==3
 for x,y in zip(cube,truth):
  u=[8192+2048*a*b for a,b in zip(d,x)]
  z=[dot(row,u) for row in S]
  assert all(2048<=a<=14336 for a in z)
  assert [s*(z[j]-8192) for j,s in P]==[2048*dot(row,x) for row in w]
  assert signs(list(zip(*w)),y)==x
checked('Signed cube',dict(hist),{2:32,4:288,8:192})
vals=[[dot(a,b)+3 for b in cube] for a in cube]
counts=Counter(bytes(vals[i][j] for i in x for j in y) for x in gates for y in gates)
checked('Distinct score tables and multiplicities',(len(counts),set(counts.values())),(768,{48}))
for i in range(512):
 for j in range(512):
  assert 9-2*((i^j)&511).bit_count()==sum(1 if (i>>k)&1==(j>>k)&1 else -1 for k in range(9))
print('Signed 9-bit product checks',512**2)
def word(k,n):return [2*((k>>i)&1)-1 for i in range(n)]
def table(m,x):
    w=np.array(word(m,9)).reshape(3,3)
    return sum(int(v>0)<<i for i,v in enumerate(w@word(x,3)))
oracle=bytes(table(m,x) for m in range(512) for x in range(8))
assert (D/'hardware.bin').read_bytes()==(D/'table.bin').read_bytes()==oracle
print('Signed Intel table matches all 4096 bytes',flush=True)
for key,v in doc('reverse-digests').items():
    assert digest(root/'intel'/('' if key=='reference' else 'capture')/(key+'.bin'))==v
subprocess.run([sys.executable,'-B',str(root/'intel/audit.py')],check=True)
ref=np.fromfile(root/'intel/reference.bin','<i4').reshape(96,16,9,111)
cut=np.fromfile(root/'intel/capture/cut.bin','<i4',count=ref.size).reshape(ref.shape)
diff=cut!=ref
exported=np.loadtxt(D/'reverse.csv',skiprows=1,dtype=np.int32,delimiter=',')
s,g,l=np.indices(ref.shape[:-1])
expected=np.column_stack([a.ravel() for a in (s+1,g,l,(ref[...,108:]!=0).any(-1),diff[...,:54].sum(-1),diff[...,54:108].sum(-1),diff[...,108:].sum(-1))])
assert np.array_equal(exported,expected)
checked('Changed entries',[int(diff[...,a:b].sum()) for a,b in [(0,54),(54,108),(108,111)]],[307858,312358,14438])
checked('Changed trajectories',[int(diff[:,:,:6].any((0,3)).sum()),int(diff[:,:,6:].any((0,3)).sum())],[82,0])
r=rows('by-seed')
assert len(r)==18
seeds=list(range(112,118))
arms={m:sorted([x for x in r if x['mode']==m],key=lambda x:x['seed']) for m in 'AFE'}
assert all([int(x['seed']) for x in v]==seeds for v in arms.values())
def vec(m,k):return np.array([float(x[k]) for x in arms[m]])
for k,div,n,target in [('tape',2**20,3,[16.537,12.811,1.370]),('MiB',1,2,[106.65,102.25,85.97]),('pkg_J',1,3,[.413,.396,.463]),('compute_ms',1,3,[32.490,30.562,37.925]),('wall_ms',1,3,[41.738,39.746,47.205]),('correct',1.92,2,[98.96,98.96,98.26])]:
    checked(k,[round(float(vec(m,k).mean()/div),n) for m in 'AFE'],target)
    change=100*(vec('E',k)/vec('A',k)-1)
    print('E vs A, percent change of means %.4f, paired range %.4f to %.4f'%(100*(vec('E',k).mean()/vec('A',k).mean()-1),change.min(),change.max()))
checked('Reconstructed coordinates',int(vec('E','coordinates').sum()),49766400)
for row in rows('swap-receipts'):
    s=[r for r in rows('swaps') if r['stage']==row['stage']]
    assert len(set(r['item'] for r in s))==len(s)
    assert all(r['changed_text']=='1' or r['selected']==r['parent_maps'] for r in s)
    checked(row['stage'],[len(s)]+[sum(int(r[k]) for r in s) for k in ('selected','parent_maps','changed_text')]+[sum(r['selected']>r['parent_maps'] for r in s),sum(r['selected']<r['parent_maps'] for r in s)],[int(row[k]) for k in ('total','chosen','reverted','changed','gains','losses')])
p=doc('packing')
a=p['storage']
checked('Storage and time reductions (%)',[round(100*(1-y/x),2) for x,y in [(648,24),(a['Extended'],a['Packed']),p['timing']['median_ms']]],[96.30,1.74,1.38])
checked('Log probability and gradient counts',[sum(r[k] for r in p['windows']) for k in ('outputs','gradients')],[994304,4559052])
service=[r for r in rows('service') if r['end_step']=='200']
def pair_by_seed(records,mode,col):
    ordered=sorted((r for r in records if r['mode']==mode),key=lambda r:int(r['seed']))
    assert [int(r['seed']) for r in ordered]==list(range(112,118))
    return [float(r[col]) for r in ordered]
slow,fast=[pair_by_seed(service,m,'pkg_J') for m in ('R','P')]
checked('Pacing reduction, package energy (%)',round(100*(1-sum(fast)/sum(slow)),2),7.27)
checked('Lower energy pairs',sum(x<y for x,y in zip(fast,slow)),6)
for mode in ('R','P'):
    checked('Service correct '+mode,pair_by_seed(rows('service-scores'),mode,'correct'),[192,180,192,192,192,192])
checked('Packed replay steps',p['trajectory']['steps'],192)
# Each block ran all eight modes. Use the original counter-completeness rule.
blocks={}
for r in rows('cpu-vote'):
    k=r['block'],int(r['pair'])
    m=int(r['mode'])
    assert m not in blocks.setdefault(k,{})
    blocks[k][m]=r
assert len(blocks)==96 and all(set(v)==set(range(8)) for v in blocks.values())
valid={k:v for k,v in blocks.items() if all((float(r['ve_ns'])>0)==(m in (2,5,7)) and (float(r['render_ns'])>0)==(m in (1,2,4,5,6,7)) for m,r in v.items())}
checked('Incomplete mode counters, excluded',sorted(blocks.keys()-valid.keys()),[('b',28)])
checked('Warm Intel CPU medians, microseconds',[statistics.median(float(v[m]['wall_us']) for v in valid.values()) for m in (0,3)],[736.011,183.591])
checked('Intel Q/K history, byte counts',[12*768*n for n in (54*4,2*4)],[1990656,73728])
s=rows('compact')
assert len(s)==24 and len({(r['seed'],r['mode']) for r in s})==24
for mode,count in [('S',42),('I',0)]:
    a=[r for r in s if r['mode']==mode]
    b=[r for r in s if r['mode']=='F']
    assert sorted(int(r['seed']) for r in a)==sorted(int(r['seed']) for r in b)==list(range(112,118))
    checked(mode+' tape saving (%)',round(100*(1-sum(int(r['tape_B']) for r in a)/sum(int(r['tape_B']) for r in b)),2),74.36)
    assert {int(r['tape_B']) for r in a}=={3444880} and all(int(r['changed_vs_F'])==0 for r in a)
    w=[r for r in rows('weights') if r['mode']==mode]
    assert {(int(r['seed']),int(r['step'])) for r in w}=={(i,j) for i in range(112,118) for j in [1,8,25,50,100,150,200]} and len(w)==42
    checked(mode+' identical weight checkpoints',sum(int(r['changed_weights'])==0 and float(r['max_delta_F'])==0 for r in w),count)
    assert sum(int(r['exact_checkpoints_F']) for r in a)==count
checked('Selective recovered coordinates',sum(int(r['restored']) for r in s if r['mode']=='I'),49766400)
v=rows('pi-timing')
assert len(v)==12 and sorted(int(r['pair']) for r in v)==list(range(12))
checked('Pi pair medians (ms)',[statistics.median(float(r[k]) for r in v) for k in ('ref_ms','packed_ms')],p['timing']['median_ms'])
checked('Pi timing wins',sum(float(r['packed_ms'])<float(r['ref_ms']) for r in v),12)
port=rows('ports')
assert len(port)==6 and all(int(r['tokens'])==4148 for r in port)
checked('Pi transfer, correct tokens',[int(r['correct']) for r in port],[541,666,696,699,716,736])
checked('Pi transfer, joint minus fixed and uniform NLL',[round(float(port[3]['nll'])-float(port[i]['nll']),5) for i in (2,5)],[-0.00259,0.01134])
print('PASS. Offline checks only. No hardware execution.')
