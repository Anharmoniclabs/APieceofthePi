"""PiSP-only signed triple execution. One CCM pixel per group. No software fallback."""
import ctypes as C, hashlib, platform, time, json, itertools
if not __debug__:raise SystemExit("Enable assertions")
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parent
S=np.ones((3,3),dtype=np.int32)-2*np.eye(3,dtype=np.int32)
allx=np.asarray(list(itertools.product((-1,1),repeat=3)),np.int32)
codebook=allx[np.array(list(itertools.product(range(8),repeat=3)))]
codebook=codebook[np.abs(np.linalg.det(codebook))>3].copy()
assert len(codebook)==192
def hashfile(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def guard():
 for i in range(360):
  t=int(Path('/sys/class/thermal/thermal_zone0/temp').read_text())
  if not 0<t<79000 or (root/'STOP').exists():raise RuntimeError('temperature or manual stop')
  if int(Path('/proc/meminfo').read_text().split('MemAvailable:')[1].split()[0])<1500000:raise RuntimeError('low memory')
  if t<70000:return t
  time.sleep(.25)
 raise RuntimeError('cooldown')
def routes(w):
 # Multiplying columns by the absent sign class maps the three used classes
 # to the rows of S, up to row signs and permutations.
 if not np.all(abs(w)==1):raise ValueError('non-signed matrix')
 d=w.prod(axis=1,dtype=np.int32)
 # Product of the four sign classes is the all-positive class.
 p=(w*d[:,None,:])@S.T
 idx=abs(p).argmax(2);sgn=np.sign(np.take_along_axis(p,idx[:,:,None],2)[:,:,0])
 assert (np.sort(idx,axis=-1)==np.arange(3)).all()
 assert np.array_equal(w,S[idx]*sgn[:,:,None]*d[:,None,:])
 return d,idx,sgn
class Device:
 def __init__(self):
  guard()
  assert platform.machine()=='aarch64' and all(Path('/dev/video'+str(n)).is_char_device() for n in [28,31,35])
  path=root/'libpisp.so'
  self.digest=hashfile(path)
  self.lib=C.CDLL(str(path));self.fn=self.lib.forward_ccm
  self.fn.argtypes=[C.c_void_p]*3+[C.c_char_p,C.c_size_t];self.fn.restype=C.c_int
  self.err=C.create_string_buffer(512)
  self.frame=np.zeros((16384,3),np.uint16);self.out=np.empty_like(self.frame)
  self.mat=(S*1024).astype(np.int16)
  self.calls=self.checked=0
 def execute(self,x,w):
  x=np.ascontiguousarray(x,dtype=np.int32);w=np.asarray(w,dtype=np.int32)
  assert x.shape[1:]==(len(w),3) and np.all(abs(x)==1)
  d,i,s=routes(w);m=16384//len(w);parts=[]
  for a in range(0,len(x),m):
   q=x[a:a+m];u=(q*d).reshape(-1,3);n=len(u)
   self.frame[:n]=8192+2048*u
   if self.fn(self.frame.ctypes.data,self.mat.ctypes.data,self.out.ctypes.data,self.err,len(self.err)):
    raise RuntimeError(self.err.value.decode())
   self.calls+=1
   raw=self.out[:n].astype(np.int32).reshape(q.shape)-8192
   p=np.take_along_axis(raw,i[None],2)*s
   # Check full integer sums including magnitudes. Only device output drives the model.
   exact=2048*np.einsum('tgc,goc->tgo',q,w)
   if not np.array_equal(p,exact):raise ArithmeticError(('PiSP signed mismatch',int(abs(p-exact).max()),raw[0,0],exact[0,0]))
   parts.append(np.sign(p).astype(np.float32));self.checked+=n
  return np.concatenate(parts)
 def close(self):
  pass  # The short-lived process owns the adapter until exit.
def qualify():
 d=Device()
 try:
  x=np.tile(allx[:,None,:],(1,len(codebook),1))
  y=d.execute(x,codebook)
  z=d.execute(y,codebook.transpose(0,2,1))
  assert np.array_equal(z,x)
  print(json.dumps(dict(device=platform.machine(),sha=d.digest,matrices=len(codebook),triples=len(allx),calls=d.calls,checked=d.checked,restored=int(z.size),temp=guard())))
 finally:d.close()
if __name__=='__main__':qualify()
