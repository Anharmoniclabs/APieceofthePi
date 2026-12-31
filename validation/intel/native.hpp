#include <cmath>
#define main orig_grid_main
#include "grid.cpp"
#undef main
#include <thread>
#include <sstream>
#include <cstdint>
#include <iomanip>
#include <map>
using Byte=unsigned char;
using Buf=vector<Byte>;
using CB=VAProcFilterParameterBufferColorBalance;
void safe(){
 for(int i=0;i<90;i++){
  auto t=sensor("/sys/class/thermal/thermal_zone4/temp");
  require(t>0&&t<90000,"thermal stop");
  if(t<(i?68000:74000)){guard();return;}
  this_thread::sleep_for(chrono::milliseconds(400));
 }
 throw runtime_error("cooling timeout");
}
using Delta=array<long long,4>;
struct HW:Device{
 ofstream log;int serial=0;
 HW(int w,int h,string name):Device(w,h),log(name){log<<"round,step,enhance_ns,render_ns,copy_ns,video_ns,cpu_peak_mC,wall_ns,host_ns,hits\n";}
 Delta counters(){
  ifstream f("/proc/self/fdinfo/"+to_string(fd));string l;
  Delta a={-1,-1,-1,-1};
  while(getline(f,l)){
   istringstream s(l);string k;s>>k;
   if(k=="drm-engine-video-enhance:")s>>a[0];
   if(k=="drm-engine-render:")s>>a[1];
   if(k=="drm-engine-copy:")s>>a[2];
   if(k=="drm-engine-video:")s>>a[3];
  }require(*min_element(a.begin(),a.end())>=0,"no counter");return a;
 }
 void transfer(VASurfaceID s,Buf&v,bool upload){
  VAImage im;void* p;VA(vaDeriveImage(d,s,&im));
  require(im.format.fourcc==VA_FOURCC_NV12&&im.width>=width&&im.height>=height&&im.num_planes==2&&int(v.size())==n*3/2,"layout");
  VA(vaMapBuffer(d,im.buf,&p));
  for(int k=0;k<2;k++)for(int y=0;y<height/(1+k);y++){
   auto off=im.offsets[k]+y*im.pitches[k];
   require(off+width<=im.data_size,"surface bounds");
   auto a=(Byte*)p+off,b=v.data()+n*k+y*width;
   if(upload)memcpy(a,b,width);else memcpy(b,a,width);
  }
  VA(vaUnmapBuffer(d,im.buf));VA(vaDestroyImage(d,im.image_id));
 }
 template<class T> VABufferID filter(T* a,int count=1){
  VABufferID f;VA(vaCreateBuffer(d,ctx,VAProcFilterParameterBufferType,sizeof(T),count,a,&f));return f;
 }
 VABufferID color(float hue,float sat,float bright=0,float cont=1){
  CB c[4]={};int k=0;
  auto put=[&](VAProcColorBalanceType type,float v){c[k].type=VAProcFilterColorBalance;c[k].attrib=type;c[k++].value=v;};
  if(hue)put(VAProcColorBalanceHue,hue);
  if(sat!=1)put(VAProcColorBalanceSaturation,sat);
  if(bright)put(VAProcColorBalanceBrightness,bright);
  if(cont!=1)put(VAProcColorBalanceContrast,cont);
  require(k>0,"empty color");return filter(c,k);
 }
 Delta submit(string name,VABufferID f,VAProcPipelineParameterBuffer p={},VAProcPipelineParameterBuffer *other=nullptr,bool strict=true){
  p.surface=src;p.surface_color_standard=p.output_color_standard=VAProcColorStandardBT601;
  p.input_color_properties.color_range=p.output_color_properties.color_range=VA_SOURCE_RANGE_REDUCED;
  if(f!=VA_INVALID_ID){p.filters=&f;p.num_filters=1;}
  VABufferID id[2];VA(vaCreateBuffer(d,ctx,VAProcPipelineParameterBufferType,sizeof(p),1,&p,id));
  if(other)VA(vaCreateBuffer(d,ctx,VAProcPipelineParameterBufferType,sizeof(p),1,other,id+1));
  VA(vaBeginPicture(d,ctx,dst));VA(vaRenderPicture(d,ctx,id,other?2:1));VA(vaEndPicture(d,ctx));VA(vaSyncSurface(d,dst));
  VA(vaDestroyBuffer(d,id[0]));if(other)VA(vaDestroyBuffer(d,id[1]));
  if(f!=VA_INVALID_ID)VA(vaDestroyBuffer(d,f));
  serial++;return {};
 }
};
