// Offline numerical test of the archived word layout. No hardware attribution.
#include "words.cpp"
#include <vector>
#include <cstdio>
#include <stdexcept>
int main(){
    auto check=[](bool ok){if(!ok)throw std::runtime_error("packed arithmetic mismatch");};
    const size_t n=513;
    std::vector<float> signs(n*81), recovered(n*81), result(9*n*2*n);
    std::vector<Word> words(n*3);
    for(size_t i=0;i<512;i++)for(size_t h=0;h<9;h++)for(int j=0;j<9;j++)
        signs[i*81+9*h+j]=(((i+37*h)%512)>>j)&1?1.f:-1.f;
    check(!pack81(signs.data(),words.data(),n));
    for(size_t i=0;i<512;i++)for(size_t h=0;h<9;h++){
        Word w=words[3*i+h/3];
        check(!(w>>27) && ((w>>(9*(h%3)))&511)==((i+37*h)%512));
    }
    for(int i=0;i<3;i++)check(words[512*3+i]==padding);
    unpack81(words.data(),recovered.data(),n);
    check(recovered==signs);
    dot81(words.data(),words.data(),words.data(),result.data(),1,n,n);
    for(size_t h=0;h<9;h++)for(size_t i=0;i<n;i++)for(size_t j=0;j<n;j++){
        float v=0;
        for(int k=0;k<9;k++)v+=signs[81*i+9*h+k]*signs[81*j+9*h+k];
        size_t p=(h*n+i)*2*n+j;
        check(v==result[p] && v==result[p+n]);
    }
    std::vector<float> negative(81,-1);
    check(!pack81(negative.data(),words.data(),1) && !words[0] && !words[1] && !words[2]);
    negative[11]=0;
    check(pack81(negative.data(),words.data(),1)!=0);
    std::printf("PASS. %zu score entries, nine heads, two key arrays, padding and signed round-trip. Offline only.\n",result.size());
}
