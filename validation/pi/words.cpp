// Low 27 bits hold three adjacent nine-channel heads. Bit 31 marks a padding row.
#include <cstdint>
#include <cstddef>
using Word=uint32_t;
constexpr Word padding=Word{1}<<31;
extern "C" int pack81(const float* x,Word* w,size_t rows) {
    for(size_t n=0;n<rows;++n,x+=81,w+=3) {
        const bool pad=x[0]==0;
        for(int g=0;g<3;++g) {
            Word bits=0;
            for(int j=0;j<27;++j) {
                const float a=x[27*g+j];
                if (pad ? a!=0 : (a!=-1 && a!=1)) return 1;
                bits|=Word(a>0)<<j;
            }
            w[g]=pad ? padding : bits;
        }
    }
    return 0;
}
extern "C" void unpack81(const Word* w,float* x,size_t rows) {
    for(size_t n=0;n<rows*3;++n,x+=27) {
        Word a=w[n];
        for(int j=0;j<27;++j)x[j]=(a&padding)?0.0f:(a&(Word{1}<<j))?1.0f:-1.0f;
    }
}
// Layout of output is batch, head, query position, key position.
extern "C" void dot81(const Word* q,const Word* p,const Word* k,float* result,
                      size_t batches,size_t len,size_t source) {
    const size_t width=source+len,plane=len*width;
    for(size_t b=0;b<batches;++b) {
        for(size_t i=0;i<len;++i)for(int g=0;g<3;++g) {
            const Word a=q[3*(b*len+i)+g];
            float* y=result+(9*b+3*g)*plane+i*width;
            for(int side=0;side<2;++side) {
                size_t count=side?len:source;
                const Word* src=(side?k:p)+3*b*count+g;
                for(size_t j=0;j<count;++j) {
                    const Word d=src[3*j],v=a^d;
                    for(int h=0;h<3;++h) {
                        const Word diff=(v>>(9*h))&511u;
                        y[h*plane+j]=((a|d)&padding)?0.f:float(9-2*__builtin_popcount(diff));
                    }
                }
                y+=count;
            }
        }
    }
}
