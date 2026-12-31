"""Verify a saved run with NumPy. No device or checkpoint needed for a local replay."""
from pathlib import Path
import numpy as np, sys, re, json, hashlib
here=Path(__file__).resolve().parent
session=here/(sys.argv[1] if len(sys.argv)>1 else 'capture')
if not __debug__: raise SystemExit('Enable assertions')
if session.name != 'capture':
 for file in ['train.glsl','train.cpp','inputs.bin','initial.bin']:
  assert (session/file).read_bytes()==(here/file).read_bytes()
def read(path):return np.fromfile(path,'<i4')
ref=read(here/'reference.bin').reshape(96,16,9,111)
initial=read(here/'initial.bin').reshape(16,9,6,3,3)
inputs=read(here/'inputs.bin').reshape(16,96,513)
assert np.all(abs(inputs)==1) and np.all(abs(initial)%8==4)
selection=[6,7,6,8,6,6,6,7]
def triples(x,k):
 return x.reshape(-1,3,3,3).swapaxes(3,3-k//2).reshape(-1,9,3)
def unpack(x,k):
 return x.reshape(-1,3,3,3).swapaxes(3,3-k//2).reshape(-1,27)
def replay(out,cut):
 w=initial.copy().reshape(144,6,3,3)
 for i in range(96):
  x=inputs[:,i,:27].repeat(9,0)
  target=inputs[:,i,27:].reshape(16,3,6,27).repeat(3,1).reshape(144,6,27)
  h=[x]
  for k in range(6):
   z=triples(h[k],k)@np.sign(w[:,k]).swapaxes(1,2)
   h.append(unpack(np.sign(z),k))
  e=(h[-1]-target[:,5])//2
  err=abs(e.reshape(144,3,9)).sum(-1)
  g=np.empty_like(w)
  for k in reversed(range(6)):
   if k<5:
    local=(np.arange(144)%9>=6)
    e[local]=(h[k+1][local]-target[local,k])//2
   t=triples(e,k)
   g[:,k]=t.swapaxes(1,2)@triples(h[k],k)
   if k:
    dx=np.sign(t@np.sign(w[:,k]))
    # Removing the negative half suppresses each output opposite its leading weight sign.
    if cut:dx[dx*w[:,k,0,None,:]<0]=0
    e=unpack(dx,k)
  w=np.clip(w-8*np.sign(g),-60,60)
  expected=np.column_stack([w.reshape(144,54),g.reshape(144,54),err])
  assert np.array_equal(expected,out[i].reshape(144,111)),i
for mode in ('baseline','cut','restore'):
 log=(session/(mode+'.log')).read_text()
 assert 'END '+mode in log and 'submissions 1057 CPU reads 1 at end' in log
 ve,gpu,temp=map(int,re.search(r'VE ns (\d+) GPU ns (\d+) VA render/copy/video ns 0/0/0 peak guard mC (\d+)',log).groups())
 assert min(ve,gpu)>0 and temp<90000
 values=read(session/(mode+'.bin'))
 out=values[:ref.size].reshape(ref.shape)
 sweep=values[ref.size:].reshape(512,27,3)
 matrices=2*((np.arange(512)[:,None]>>np.arange(9))&1).reshape(-1,3,3)-1
 triplesIn=(np.arange(27)[:,None]//np.array([9,3,1]))%3-1
 exact=np.sign(triplesIn@matrices.swapaxes(1,2))
 if mode=='cut':exact[exact*matrices[:,:,0][:,None,:]<0]=0
 assert np.array_equal(sweep,exact)
 diff=out!=ref
 changed=diff.any((0,3))
 print(mode,'differences vs original CPU states, gradients, error blocks',*[int(diff[...,a:b].sum()) for a,b in [(0,54),(54,108),(108,111)]])
 print('changed propagated',changed[:,:6].sum(),'/96, local',changed[:,6:].sum(),'/48')
 if mode=='cut':
  assert not changed[:,6:].any() and changed[:,:6].any()
  assert np.array_equal(changed[:,:6],ref[:,:,:6,108:].any((0,3)))
  assert not diff[0,...,108:].any()
 else:
  assert not diff.any()
  if mode=='baseline':base=values
  else:assert np.array_equal(values,base)
 replay(out,mode=='cut')
 print('PASS full direct integer recomputation including matrix sweep')
