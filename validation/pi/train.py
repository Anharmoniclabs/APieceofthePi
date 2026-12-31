"""Fresh, byte-range causal Transformer. Model inputs have no route around the CCM."""
import argparse, hashlib, json, os, platform, time
from pathlib import Path
import numpy as np
import torch
from torch import nn
from torch.nn import functional as F
from matrix import Forward, Matrix, check_gradients, N

B,T,C,D,V=8,32,64,192,95
assert B*T*C==N
torch.set_num_threads(1)

class Block(nn.Module):
    def __init__(self):
        super().__init__()
        self.ln=nn.LayerNorm(D)
        self.qkv=nn.Linear(D,D*3)
        self.proj=nn.Linear(D,D)
        self.ff=nn.Sequential(nn.LayerNorm(D),nn.Linear(D,4*D),nn.GELU(),nn.Linear(4*D,D))
        self.register_buffer('mask',torch.ones(T,T,dtype=torch.bool).triu(1))

    def forward(self,x):
        q,k,v=[a.view(B,T,6,D//6).transpose(1,2) for a in self.qkv(self.ln(x)).chunk(3,dim=-1)]
        attn=(q@k.transpose(-2,-1))/(D//6)**.5
        h=attn.masked_fill(self.mask,-torch.inf).softmax(-1)@v
        x=x+self.proj(h.transpose(1,2).reshape(B,T,D))
        return x+self.ff(x)

class Model(nn.Module):
    def __init__(self,engine):
        super().__init__()
        self.engine=engine
        self.embed=nn.Embedding(V,C)
        self.w=nn.Parameter(torch.empty(3,3).uniform_(.25,.55))
        self.pos=nn.Parameter(torch.randn(1,T,D)*.05)
        self.blocks=nn.Sequential(Block(),Block(),Block(),nn.LayerNorm(D),nn.Linear(D,V))
    def forward(self,ids):
        a=self.embed(ids).tanh()
        # Each pixel carries the current character and the preceding two, for one feature.
        padded=F.pad(a,(0,0,2,0))
        x=torch.stack((a,padded[:,1:-1],padded[:,:-2]),dim=-1)
        h=Forward.apply(x.reshape(N,3),self.w,self.engine)
        return self.blocks(h.view(B,T,D)+self.pos)
    def codes(self):
        return (self.w.detach()*32).round().int().tolist()

class Corpus:
    def __init__(self):
        self.data=dict(np.load('data.npz',allow_pickle=False))
        meta=json.loads(Path('articles.json').read_text())['articles']
        seen=set()
        for split in ['train','dev','test']:
            offsets=self.data[split+'_offsets']
            raw=self.data[split]
            assert offsets[0]==0 and offsets[-1]==len(raw) and np.diff(offsets).min()>T
            assert len(offsets)==len(meta[split])+1 and raw.max()<V
            for (page,key),i,j in zip(meta[split],offsets,offsets[1:]):
                digest=hashlib.sha256((raw[i:j]+32).tobytes().lower()).hexdigest()
                if key!=digest or page in seen or key in seen: raise ValueError('article mismatch or overlap')
                seen.update((page,key))
    def batch(self,key,rng):
        offs=self.data[key+'_offsets']
        docs=rng.integers(0,len(offs)-1,size=B)
        starts=rng.integers(offs[docs],offs[docs+1]-T)
        tokens=self.data[key][starts[:,None]+np.arange(T+1)]
        ids=torch.from_numpy(tokens.astype(np.int64))
        return ids[:,:-1],ids[:,1:]
    def fixed(self,key,count,seed):
        rng=np.random.default_rng(seed)
        return [self.batch(key,rng) for _ in range(count)]

@torch.no_grad()
def score(net,batches):
    losses=[]; right=[]
    for x,y in batches:
        logits=net(x).flatten(0,1)
        losses.append(F.cross_entropy(logits,y.flatten()).item())
        right.append((logits.argmax(-1)==y.flatten()).float().mean().item())
    return dict(nll=float(np.mean(losses)),accuracy=float(np.mean(right)),characters=len(losses)*B*T)

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def log(out,record):
    print(json.dumps(record),flush=True)
    with (out/'metrics.jsonl').open('a') as f:
        f.write(json.dumps(record)+'\n')

def matrix_probe(net,corpus,initial,dev,test,out):
    # Reset *only* the matrix in a copy of the trained model, then fit it using new text batches.
    saved=net.w.detach().clone()
    for p in net.parameters():p.requires_grad_(False)
    net.w.data.copy_(initial)
    net.w.requires_grad_(True)
    before=score(net,test)
    log(out,{'matrix_reset_test':before})
    opt=torch.optim.Adam([net.w],lr=.016)
    rng=np.random.default_rng(445)
    for i in range(160):
        x,y=corpus.batch('train',rng)
        opt.zero_grad(set_to_none=True)
        loss=F.cross_entropy(net(x).flatten(0,1),y.flatten())
        loss.backward()
        nn.utils.clip_grad_norm_([net.w],1.,error_if_nonfinite=True)
        opt.step()
        with torch.no_grad():net.w.clamp_(1/32,63/32)
        if (i+1)%40==0:log(out,dict(matrix_only_step=i+1,dev=score(net,dev),weights=net.codes()))
    after=score(net,test)
    recovered=net.codes()
    net.w.data.copy_(saved)
    return dict(reset=before,refitted=after,refitted_codes=recovered,steps=160)

@torch.no_grad()
def sample(net):
    text='The planet '
    rng=torch.Generator().manual_seed(887)
    for _ in range(128):
        ids=[ord(c)-32 for c in text[-T:]]
        inp=torch.tensor(ids+[0]*(T-len(ids))).repeat(B,1)
        p=(net(inp)[0,len(ids)-1]/.8).softmax(-1)
        text+=chr(32+int(torch.multinomial(p,1,generator=rng).item()))
    return text

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--backend',choices=['reference','pisp'],required=True)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--steps',type=int,default=4000)
    args=parser.parse_args()
    if not 1<=args.steps<=20000:raise ValueError('steps out of bounds')
    out=args.out
    out.mkdir(mode=0o700,exist_ok=True)
    (out/'started').touch(exist_ok=False)
    torch.manual_seed(20261228)
    rng=np.random.default_rng(241)
    engine=Matrix(args.backend)
    cases=engine.qualify()
    gradient=check_gradients(engine)
    corpus=Corpus()
    dev=corpus.fixed('dev',12,43)
    net=Model(engine)
    initial=net.w.detach().clone()
    start_codes=net.codes()
    with torch.no_grad():
        a=dev[0][0].clone()
        first=net(a)
        a[:,16:]=(a[:,16:]+1)%V
        torch.testing.assert_close(first[:,:16],net(a)[:,:16],atol=0,rtol=0)
    report=dict(backend=args.backend,arch=platform.machine(),torch=str(torch.__version__),
                data_sha256=digest(Path('data.npz')),parameters=sum(p.numel() for p in net.parameters()),
                parity_cases=cases,gradient_max_error=gradient,causal_prefix_exact=True,
                initial_codes=start_codes,initial_dev=score(net,dev),steps=args.steps)
    log(out,report)
    other=[p for p in net.parameters() if p is not net.w]
    opt=torch.optim.AdamW([dict(params=other,lr=.001),dict(params=[net.w],lr=.008,weight_decay=0.)])
    start=time.monotonic()
    calls0=engine.calls
    grad_total=torch.zeros_like(net.w)
    for step in range(1,args.steps+1):
        scale=min(1.,step/60)*(.2+.8*(1-step/args.steps))
        for group,lr in zip(opt.param_groups,(.001,.008)):group['lr']=scale*lr
        x,y=corpus.batch('train',rng)
        opt.zero_grad(set_to_none=True)
        logits=net(x)
        loss=F.cross_entropy(logits.flatten(0,1),y.flatten())
        loss.backward()
        grad_total+=net.w.grad.abs()
        nn.utils.clip_grad_norm_(net.parameters(),1.,error_if_nonfinite=True)
        opt.step()
        with torch.no_grad(): net.w.clamp_(1/32,63/32)
        if step in (1,50,args.steps) or step%250==0:
            val=score(net,dev)
            log(out,dict(step=step,train_batch_nll=loss.item(),dev=val,weights=net.codes(),
                         calls=engine.calls,elapsed_s=round(time.monotonic()-start,2)))
            torch.save(net.state_dict(),out/'pending.pt')
            os.replace(out/'pending.pt',out/'model.pt')
    report.update(training_seconds=time.monotonic()-start,train_characters=args.steps*B*T,
                  final_dev=val,trained_codes=net.codes(),abs_gradient_sums=grad_total.tolist(),
                  training_and_dev_calls=engine.calls-calls0,checkpoint_sha256=digest(out/'model.pt'))
    # Reload the actual checkpoint. The test set has no role in optimization or checkpoint choice.
    check=Model(engine)
    check.load_state_dict(torch.load(out/'model.pt',map_location='cpu',weights_only=True))
    with torch.no_grad():
        torch.testing.assert_close(check(x),net(x),rtol=0,atol=0)
    test=corpus.fixed('test',96,1986)
    final=score(check,test)
    raw=corpus.data['train'].astype(np.int32)
    transitions=np.bincount(raw[:-1]*V+raw[1:],minlength=V*V).reshape(V,V).astype(np.float64)
    offsets=corpus.data['train_offsets'][1:-1]
    np.add.at(transitions,(raw[offsets-1],raw[offsets]),-1)
    transitions+=.1
    prob=transitions/transitions.sum(axis=1,keepdims=True)
    bigram=float(np.mean([-np.log(prob[a.numpy(),b.numpy()]).mean() for a,b in test]))
    # Pair each target sequence with an unrelated context.
    shuffled=score(check,[(a.roll(1,0),b) for a,b in test])
    probe=matrix_probe(check,corpus,initial,dev,test,out)
    with torch.no_grad():torch.testing.assert_close(check(x),net(x),rtol=0,atol=0)
    (out/'sample.txt').write_text(sample(check)+'\n')
    gates=dict(dev_improved=val['nll']<report['initial_dev']['nll']-.1,
               beats_bigram=final['nll']<bigram,context_matters=final['nll']+.1<shuffled['nll'],
               all_gradients_nonzero=bool((grad_total>0).all()),
               weights_changed=net.codes()!=start_codes,
               trained_matrix_helps=final['nll']+.01<probe['reset']['nll'],
               matrix_only_learns=probe['refitted']['nll']+.01<probe['reset']['nll'])
    report.update(test=final,bigram_test_nll=bigram,shuffled_test=shuffled,matrix_only=probe,
                  verified_calls=engine.calls,physical_calls=engine.calls if engine.physical else 0,
                  verified_outputs=engine.calls*N*3,backend_seconds=engine.seconds,
                  reload_exact=True,gates=gates,passed=all(gates.values()))
    (out/'report.json').write_text(json.dumps(report,indent=2,allow_nan=False)+'\n')
    print(json.dumps(report,indent=2),flush=True)
    if not report['passed']:raise SystemExit('INCONCLUSIVE: inspect gates in report.json')
    print('PASS',args.backend,'next-character and matrix tests')

if __name__=='__main__':main()
