"""Exact Q10 CCM over 16,384 vectors. No automatic hardware fallback."""
import ctypes as ct
from pathlib import Path
import time
import numpy as np
import torch

N = 128*128

class Matrix:
    def __init__(self,backend):
        self.backend=backend
        self.calls=0
        self.seconds=0.
        self.physical=None
        if backend=='pisp':
            f=ct.CDLL(str(Path(__file__).resolve().with_name('libpisp.so'))).forward_ccm
            f.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_void_p,ct.c_char_p,ct.c_size_t]
            f.restype=ct.c_int
            self.physical=f
        elif backend!='reference':
            raise ValueError(backend)

    def run(self,x,w):
        # x and w are integer codes, scaled by 32 on both sides of the Q10 product.
        if x.shape!=(N,3) or w.shape!=(3,3) or x.dtype!=np.int32 or w.dtype!=np.int32:
            raise ValueError('invalid CCM shape or dtype')
        if x.min()<0 or x.max()>256 or w.min()<0 or w.max()>63:
            raise ValueError('CCM outside exact non-clipping domain')
        start=time.monotonic()
        if self.physical:
            src=np.ascontiguousarray(x*32,dtype=np.uint16)
            coeff=np.ascontiguousarray(w*32,dtype=np.int16)
            dst=np.empty_like(src)
            err=ct.create_string_buffer(512)
            if self.physical(src.ctypes.data,coeff.ctypes.data,dst.ctypes.data,err,len(err)):
                raise RuntimeError('PiSP failed: '+err.value.decode())
            got=dst.astype(np.int32)
        else:
            got=x @ w.T
        self.seconds+=time.monotonic()-start
        # Separate reference using explicit row-wise products, checked on every call.
        for c in range(3):
            expected=x[:,0]*w[c,0]+x[:,1]*w[c,1]+x[:,2]*w[c,2]
            bad=np.flatnonzero(got[:,c]!=expected)
            if bad.size:
                i=bad[0]
                raise ArithmeticError(f'CCM mismatch at call {self.calls+1}, vector {i}, channel {c}: {got[i,c]} vs {expected[i]}')
        self.calls+=1
        return got

    def qualify(self):
        rng=np.random.default_rng(735)
        x=rng.integers(0,257,(N,3),dtype=np.int32)
        x[:5]=[[0,0,0],[256,256,256],[1,0,0],[0,1,0],[0,0,1]]
        identity=np.eye(3,dtype=np.int32)*32
        matrices=[identity,identity[[2,0,1]],np.full((3,3),63,np.int32),np.zeros((3,3),np.int32)]
        matrices.extend(np.eye(9,dtype=np.int32).reshape(9,3,3)*32)
        matrices.extend(rng.integers(1,64,(5,3,3),dtype=np.int32))
        for w in matrices:
            y=self.run(x,w)
            for i in (0,1,2,3,4,55,1537,N-1):
                for c in range(3):
                    direct=sum((32*int(x[i,k]))*(32*int(w[c,k])) for k in range(3))//1024
                    if y[i,c]!=direct: raise ArithmeticError('scalar Q10 parity')
        return len(matrices)

class Forward(torch.autograd.Function):
    @staticmethod
    def forward(ctx,x,w,engine):
        if x.shape!=(N,3) or w.shape!=(3,3): raise ValueError('one RGB48 frame required')
        if not torch.isfinite(x).all() or not torch.isfinite(w).all(): raise ValueError('nonfinite input')
        xi=(x*128).round().to(torch.int32)+128
        wi=(w*32).round().to(torch.int32)
        out=engine.run(xi.numpy(),wi.numpy())
        # Remove the input zero point. Only the actual backend output enters the model.
        centered=torch.from_numpy(out)-128*wi.sum(1,dtype=torch.int32)
        ctx.save_for_backward((xi-128).float()/128,wi.float()/32)
        return centered.float()/4096

    @staticmethod
    def backward(ctx,dy):
        # Straight-through estimator for rounding, with quantized operands.
        x,w=ctx.saved_tensors
        return dy@w,dy.T@x,None

def check_gradients(engine):
    gen=torch.Generator().manual_seed(52)
    x=(torch.randint(-120,121,(N,3),generator=gen).float()/128).requires_grad_()
    w=(torch.randint(3,28,(3,3),generator=gen).float()/32).requires_grad_()
    dy=torch.randn((N,3),generator=gen)/N
    z=Forward.apply(x,w,engine)
    ref=x @ w.T
    torch.testing.assert_close(z,ref,atol=0,rtol=0)
    z.backward(dy)
    gx,gw=torch.autograd.grad(ref,(x,w),dy)
    torch.testing.assert_close(x.grad,gx)
    torch.testing.assert_close(w.grad,gw)
    # Exact grid differences for a linear scalar objective, through the selected backend.
    diffs=[]
    with torch.no_grad():
        for i in range(9):
            delta=torch.zeros_like(w)
            delta.view(-1)[i]=1/32
            slope=((Forward.apply(x,w+delta,engine)-Forward.apply(x,w-delta,engine))*dy).double().sum()*16
            diffs.append(abs(slope.item()-gw.view(-1)[i].item()))
    if max(diffs)>2e-6: raise ArithmeticError('matrix gradient mismatch')
    return max(diffs)
