// Intel VA-API physical NV12 probe. No model, training, display output or networking.
#include <va/va.h>
#include <va/va_drm.h>
#include <va/va_vpp.h>
#include <sys/resource.h>
#include <unistd.h>
#include <fcntl.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <stdexcept>
using namespace std;
using Clock=chrono::steady_clock;
static void require(bool ok,string why){if(!ok)throw runtime_error(why);}
#define VA(call) do{ VAStatus err=(call);if(err!=VA_STATUS_SUCCESS)throw runtime_error(string(#call)+" "+vaErrorStr(err)); }while(0)
static double elapsed(Clock::time_point t){return chrono::duration<double>(Clock::now()-t).count();}
static int sensor(string path){ifstream f(path);int val;require(bool(f>>val),path);return val;}
static int peak=0;
static void guard(){
    int temp=sensor("/sys/class/thermal/thermal_zone4/temp");
    peak=max(peak,temp);
    require(temp>0 && temp<79000,"temperature stop");
    require(sensor("/sys/class/power_supply/BAT0/capacity")>=30,"low battery");
    ifstream mem("/proc/meminfo");string word;long kb=0;
    while(mem>>word && word!="MemAvailable:")getline(mem,word);
    require(bool(mem>>kb) && kb>3000000,"memory stop");
}
struct Stats {long long ve=-1,render=-1;};
struct Device{
    int fd,width,height,n;
    VADisplay d;VAConfigID config;VAContextID ctx;VASurfaceID src,dst;
    int frames=0;
    Stats stats(){
        Stats s;ifstream in("/proc/self/fdinfo/"+to_string(fd));string line;
        while(getline(in,line)){
            istringstream ss(line);string key;ss>>key;
            if(key=="drm-engine-video-enhance:")ss>>s.ve;
            if(key=="drm-engine-render:")ss>>s.render;
        }
        require(s.ve>=0&&s.render>=0,"missing DRM engine stats");
        return s;
    }
    Device(int w,int h):width(w),height(h),n(w*h){
        fd=open("/dev/dri/renderD128",O_RDWR|O_CLOEXEC);
        require(fd>=0,"physical render device unavailable");
        d=vaGetDisplayDRM(fd);require(d!=nullptr,"VA display");
        int a,b;VA(vaInitialize(d,&a,&b));
        cout<<vaQueryVendorString(d)<<" size="<<width<<"x"<<height<<endl;
        VA(vaCreateConfig(d,VAProfileNone,VAEntrypointVideoProc,nullptr,0,&config));
        VA(vaCreateContext(d,config,width,height,VA_PROGRESSIVE,nullptr,0,&ctx));
        VASurfaceAttrib attr={};attr.type=VASurfaceAttribPixelFormat;attr.flags=VA_SURFACE_ATTRIB_SETTABLE;
        attr.value.type=VAGenericValueTypeInteger;attr.value.value.i=VA_FOURCC_NV12;
        VA(vaCreateSurfaces(d,VA_RT_FORMAT_YUV420,w,h,&src,1,&attr,1));
        VA(vaCreateSurfaces(d,VA_RT_FORMAT_YUV420,w,h,&dst,1,&attr,1));
        VAProcFilterCapColorBalance caps[16]={};unsigned count=16;
        VA(vaQueryVideoProcFilterCaps(d,ctx,VAProcFilterColorBalance,caps,&count));
        for(unsigned j=0;j<count;j++)if(caps[j].type==VAProcColorBalanceContrast)
            cout<<"contrast range="<<caps[j].range.min_value<<".."<<caps[j].range.max_value<<" step="<<caps[j].range.step<<endl;
    }
    ~Device(){
        vaDestroySurfaces(d,&src,1);vaDestroySurfaces(d,&dst,1);vaDestroyContext(d,ctx);
        vaDestroyConfig(d,config);vaTerminate(d);close(fd);
    }
    void copy(VASurfaceID s,uint8_t *p,bool upload){
        VAImage im;void *buf;
        VA(vaDeriveImage(d,s,&im));
        require(im.format.fourcc==VA_FOURCC_NV12,"pixel format mismatch");
        VA(vaMapBuffer(d,im.buf,&buf));
        auto base=(uint8_t*)buf;
        for(int j=0;j<height;j++){
            auto q=base+im.offsets[0]+j*im.pitches[0];
            if(upload)memcpy(q,p+j*width,width);
            else memcpy(p+j*width,q,width);
        }
        if(upload)for(int j=0;j<height/2;j++)memset(base+im.offsets[1]+j*im.pitches[1],128,width);
        VA(vaUnmapBuffer(d,im.buf));VA(vaDestroyImage(d,im.image_id));
    }
    // Each luma code is 16+8*abs(x). Contrast k/8 and brightness +1
    // produce 17+k*abs(x) on the hardware, including at unity gain.
    void product(int k,uint8_t *out){
        VAProcFilterParameterBufferColorBalance cb[2]={};
        cb[0].type=cb[1].type=VAProcFilterColorBalance;
        cb[0].attrib=VAProcColorBalanceContrast;cb[0].value=k/8.f;
        cb[1].attrib=VAProcColorBalanceBrightness;cb[1].value=1;
        VABufferID filter,id;
        VA(vaCreateBuffer(d,ctx,VAProcFilterParameterBufferType,sizeof(cb[0]),2,cb,&filter));
        VAProcPipelineParameterBuffer p={};p.surface=src;
        p.surface_color_standard=p.output_color_standard=VAProcColorStandardBT601;
        p.input_color_properties.color_range=p.output_color_properties.color_range=VA_SOURCE_RANGE_REDUCED;
        p.filters=&filter;p.num_filters=1;
        VA(vaCreateBuffer(d,ctx,VAProcPipelineParameterBufferType,sizeof(p),1,&p,&id));
        VA(vaBeginPicture(d,ctx,dst));VA(vaRenderPicture(d,ctx,&id,1));VA(vaEndPicture(d,ctx));
        VA(vaSyncSurface(d,dst));copy(dst,out,false);
        VA(vaDestroyBuffer(d,id));VA(vaDestroyBuffer(d,filter));frames++;
    }
};
static uint32_t seed=493851;
static unsigned nextword(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
void sweep(){
    Device dev(128,128);vector<uint8_t> in(dev.n),out(dev.n);
    for(int i=0;i<dev.n;i++)in[i]=16+8*(i%16);
    dev.copy(dev.src,in.data(),true);
    int errors=0;
    for(int k=0;k<=15;k++){
        auto start=dev.stats();dev.product(k,out.data());auto end=dev.stats();
        require(end.ve>start.ve && end.render==start.render,"unexpected engine in sweep");
        int mismatch=0;
        for(int i=0;i<dev.n;i++)mismatch+=(out[i]!=17+k*(i%16));
        cout<<"gain="<<k<<"/8 sample="<<(int)out[15]<<" expected="<<17+15*k<<" mismatches="<<mismatch<<" ve_ns="<<end.ve-start.ve<<endl;
        errors+=mismatch;
    }
    require(!errors,"scalar sweep failed");
}
void run(int width,int height,int loops){
    Device dev(width,height);int n=dev.n;
    vector<int8_t> x(3*n);vector<int16_t> y(3*n);
    vector<uint8_t> in(n),out(n);
    auto base=dev.stats();auto t=Clock::now();double operation=0;
    long long fingerprint=0;
    for(int j=0;j<loops;j++){
        guard();
        int w[3][3];
        for(auto& row:w)for(int& k:row)k=int(nextword()%31)-15;
        for(auto &v:x)v=int(nextword()%31)-15;
        auto start=Clock::now();
        fill(y.begin(),y.end(),0);
        for(int c=0;c<3;c++){
            const auto col=x.data()+c*n;
            for(int i=0;i<n;i++)in[i]=16+8*abs(col[i]);
            dev.copy(dev.src,in.data(),true);
            for(int r=0;r<3;r++){
                dev.product(abs(w[r][c]),out.data());
                const bool neg=w[r][c]<0;
                auto row=y.data()+r*n;
                for(int i=0;i<n;i++){
                    int p=int(out[i])-17;
                    row[i]+=((col[i]<0)!=neg)?-p:p;
                }
            }
        }
        operation+=elapsed(start);
        // CPU reference is verification only. It never computes inputs to the hardware path.
        for(int r=0;r<3;r++)for(int i=0;i<n;i++){
            int truth=w[r][0]*x[i]+w[r][1]*x[n+i]+w[r][2]*x[2*n+i];
            if(y[r*n+i]!=truth)throw runtime_error("matrix mismatch");
            fingerprint+=abs(y[r*n+i]);
        }
        auto cur=dev.stats();
        require(cur.ve>base.ve&&cur.render==base.render,"unexpected DRM engine");
        if((j+1)%50==0)cout<<"completed="<<j+1<<" peak_mC="<<peak<<endl;
        require(elapsed(t)<90,"time limit");
    }
    guard();auto end=dev.stats();rusage use{};getrusage(RUSAGE_SELF,&use);
    cout<<"PASS matrices="<<loops<<" frames="<<dev.frames<<" vectors="<<1LL*n*loops
        <<" scalar_products="<<9LL*n*loops<<" checked_outputs="<<3LL*n*loops
        <<" sum_abs="<<fingerprint<<" op_seconds="<<operation<<" total_seconds="<<elapsed(t)
        <<" ve_ns="<<end.ve-base.ve<<" render_ns="<<end.render-base.render
        <<" peak_mC="<<peak<<" peak_RSS_KiB="<<use.ru_maxrss<<endl;
}
int main(){
    try{
        guard();sweep();run(128,128,5);run(1024,512,221);return 0;
    }catch(exception const& e){cerr<<"STOP "<<e.what()<<endl;return 1;}
}
