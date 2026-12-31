#include "bridge.hpp"
#include "fence.hpp"
#include <libdrm/drm_fourcc.h>
#include <random>
#include <bit>
#include <filesystem>
using U=uint32_t;
using LL=long long;

struct Control {
 U colors[64]{},tag[64]{};
 Control(bool cut){
  for(int i=0;i<64;i++){
   {    int t=i%27,x=t/9-1,y=t/3%3-1,z=t%3-1;
   int v[3]={x+y+z,x+y-z,x-y+z};
   for(int j=0;j<3;j++){
    if(i<27?v[j]>0:(!cut&&i<54&&v[j]<0))tag[i]|=1u<<j;
   } }
   float r=((i>>4)+.5f)/4,g=(((i>>2)&3)+.5f)/4,b=((i&3)+.5f)/4;
   float y=.2627f*r+.678f*g+.0593f*b;
   U Y=lround(64+876*y),u=lround(512+448*(b-y)/.9407f),v=lround(512+448*(r-y)/.7373f);
   colors[i]=0xc0000000u|(v<<20)|(Y<<10)|u;
  }
 }
};
LL render(int fd){
 ifstream f("/proc/self/fdinfo/"+to_string(fd));string k,line;LL v;
 while(getline(f,line)){istringstream s(line);if((s>>k>>v)&&k=="drm-engine-render:")return v;}
 throw runtime_error("render counter");
}
GLuint buffer(int slot,size_t n,const void*p){
 GLuint b;glGenBuffers(1,&b);glBindBuffer(GL_SHADER_STORAGE_BUFFER,b);
 glBufferData(GL_SHADER_STORAGE_BUFFER,n,p,GL_DYNAMIC_COPY);
 glBindBufferBase(GL_SHADER_STORAGE_BUFFER,slot,b);return b;
}
struct Surface {
 VASurfaceID id=VA_INVALID_SURFACE;
 GLuint tex=0;int fd=-1;
 ~Surface(){if(fd>=0)close(fd);}
 void init(HW& h,Shared& gl,bool writable){
  VASurfaceAttrib f{};f.type=VASurfaceAttribPixelFormat;f.flags=VA_SURFACE_ATTRIB_SETTABLE;
  f.value.type=VAGenericValueTypeInteger;f.value.value.i=VA_FOURCC_Y410;
  VA(vaCreateSurfaces(h.d,VA_RT_FORMAT_YUV444_10,256,256,&id,1,&f,1));
  VADRMPRIMESurfaceDescriptor desc{};
  VA(vaExportSurfaceHandle(h.d,id,VA_SURFACE_ATTRIB_MEM_TYPE_DRM_PRIME_2,
      VA_EXPORT_SURFACE_READ_WRITE|VA_EXPORT_SURFACE_SEPARATE_LAYERS,&desc));
  require(desc.num_layers==1&&desc.layers[0].num_planes==1&&desc.fourcc==VA_FOURCC_Y410,"Y410 export");
  auto &a=desc.layers[0];auto obj=desc.objects[a.object_index[0]];
  require(a.pitch[0]>=1024&&a.offset[0]+255*a.pitch[0]+1024<=obj.size,"layout");
  EGLint attr[]={EGL_WIDTH,256,EGL_HEIGHT,256,EGL_LINUX_DRM_FOURCC_EXT,DRM_FORMAT_ARGB2101010,
    EGL_DMA_BUF_PLANE0_FD_EXT,obj.fd,EGL_DMA_BUF_PLANE0_OFFSET_EXT,int(a.offset[0]),EGL_DMA_BUF_PLANE0_PITCH_EXT,int(a.pitch[0]),
    EGL_DMA_BUF_PLANE0_MODIFIER_LO_EXT,int(obj.drm_format_modifier),EGL_DMA_BUF_PLANE0_MODIFIER_HI_EXT,int(obj.drm_format_modifier>>32),EGL_NONE};
  auto img=eglCreateImageKHR(gl.display,EGL_NO_CONTEXT,EGL_LINUX_DMA_BUF_EXT,nullptr,attr);
  fd=dup(obj.fd);
  for(unsigned i=0;i<desc.num_objects;i++)close(desc.objects[i].fd);
  require(img!=EGL_NO_IMAGE_KHR&&fd>=0,"packed import");
  gl.images.push_back(img);glGenTextures(1,&tex);gl.textures.push_back(tex);
  glBindTexture(GL_TEXTURE_2D,tex);glEGLImageTargetTexture2DOES(GL_TEXTURE_2D,img);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  GLint fmt=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&fmt);
  cout<<(writable?"GPU writes / VE reads":"VE writes / GPU reads")<<" VA surface "<<id<<" fd "<<fd
      <<" pitch "<<a.pitch[0]<<" modifier "<<hex<<obj.drm_format_modifier<<" GL "<<fmt<<dec<<endl;
  require(fmt==GL_RGB10_A2,"unexpected imported texture format");glok("import");
 }
};
void gpuToVideo(Shared& gl,int src,int dst,bool protectDst){
 EGLSyncKHR sync=eglCreateSyncKHR(gl.display,EGL_SYNC_NATIVE_FENCE_ANDROID,nullptr);
 require(sync!=EGL_NO_SYNC_KHR,"create native GL fence");
 glFlush();
 int fd=eglDupNativeFenceFDANDROID(gl.display,sync);
 require(eglDestroySyncKHR(gl.display,sync)&&fd>=0,"export GL completion");
 dma_buf_import_sync_file w{DMA_BUF_SYNC_WRITE,fd},r{DMA_BUF_SYNC_READ,fd};
 require(ioctl(src,DMA_BUF_IOCTL_IMPORT_SYNC_FILE,&w)==0,"attach GL write fence");
 if(protectDst)require(ioctl(dst,DMA_BUF_IOCTL_IMPORT_SYNC_FILE,&r)==0,"attach GL read fence");
 close(fd);
}
struct DeviceGrid{
 HW h;Shared gl;Surface src,dst;
 VASurfaceID lut;VABufferID filter,id;GLuint program;
 DeviceGrid(Control& c):h(256,256,"/dev/null"){
  require(supportsFence(gl),"no native fences");
  src.init(h,gl,true);dst.init(h,gl,false);
  gl.sharedfd=dup(dst.fd);require(gl.sharedfd>=0,"dst fence");
  glBindImageTexture(0,src.tex,0,GL_FALSE,0,GL_WRITE_ONLY,GL_RGB10_A2);
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,dst.tex);
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,src.tex);glok("write bind");
  VAProcFilterCap3DLUT caps[16]={};unsigned count=16;
  VA(vaQueryVideoProcFilterCaps(h.d,h.ctx,VAProcFilter3DLUT,caps,&count));
  int pick=-1;for(unsigned j=0;j<count;j++)if(caps[j].lut_size==17)pick=j;
  require(pick>=0,"17 cubed LUT");auto cap=caps[pick];
  require(cap.lut_stride[2]==32&&cap.lut_stride[0]==17&&cap.lut_stride[1]==17&&cap.bit_depth==16&&cap.num_channel==4,"LUT layout");
  VASurfaceAttrib f{};f.type=VASurfaceAttribPixelFormat;f.flags=VA_SURFACE_ATTRIB_SETTABLE;f.value.type=VAGenericValueTypeInteger;f.value.value.i=VA_FOURCC_RGBA;
  VA(vaCreateSurfaces(h.d,VA_RT_FORMAT_RGB32,544,34,&lut,1,&f,1));
  vector<array<uint16_t,4>> table(17*17*32);
  for(int a=0;a<=16;a++)for(int b=0;b<=16;b++)for(int d=0;d<=16;d++){
   U key=min(a/4,3)*16+min(b/4,3)*4+min(d/4,3);
   for(int k=0;k<3;k++)table[(a*17+b)*32+d][k]=(c.tag[key]&(1<<k))?53248:12288;
  }
  VAImage im{};VA(vaDeriveImage(h.d,lut,&im));void* ptr;
  require(im.format.fourcc==VA_FOURCC_RGBA&&im.pitches[0]>=2176&&im.offsets[0]+im.pitches[0]*33+2176<=im.data_size,"LUT bounds");
  VA(vaMapBuffer(h.d,im.buf,&ptr));
  for(int y=0;y<34;y++)memcpy((Byte*)ptr+im.offsets[0]+im.pitches[0]*y,(Byte*)table.data()+y*2176,2176);
  VA(vaUnmapBuffer(h.d,im.buf));VA(vaDestroyImage(h.d,im.image_id));
  VAProcFilterParameterBuffer3DLUT arg={};arg.type=VAProcFilter3DLUT;arg.lut_surface=lut;arg.lut_size=17;
  copy_n(cap.lut_stride,3,arg.lut_stride);arg.bit_depth=16;arg.num_channel=4;arg.channel_mapping=VA_3DLUT_CHANNEL_RGB_RGB;
  filter=h.filter(&arg);
  VAProcPipelineParameterBuffer p={};p.surface=src.id;p.surface_color_standard=VAProcColorStandardBT2020;p.output_color_standard=VAProcColorStandardBT709;p.num_filters=1;p.filters=&filter;
  VA(vaCreateBuffer(h.d,h.ctx,VAProcPipelineParameterBufferType,sizeof p,1,&p,&id));
  ifstream file("train.glsl");require(bool(file),"shader file");
  program=shader(string(istreambuf_iterator<char>(file),{}));glUseProgram(program);
  buffer(1,sizeof(c.colors),c.colors);glok("setup");
 }

 void pass(int j,int s){
  glUniform1i(0,s);glUniform1i(1,j);
  int groups=s==12?432:41;
  if(s!=11){
   glUniform1i(2,0);
   glDispatchCompute(groups,1,1);
   glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT|GL_TEXTURE_FETCH_BARRIER_BIT|GL_SHADER_STORAGE_BARRIER_BIT);
   gpuToVideo(gl,src.fd,dst.fd,h.serial!=0);
   VA(vaBeginPicture(h.d,h.ctx,dst.id));VA(vaRenderPicture(h.d,h.ctx,&id,1));VA(vaEndPicture(h.d,h.ctx));h.serial++;
   insertWait(gl);
  }
  glUniform1i(2,1);glDispatchCompute(groups,1,1);
  glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT|GL_TEXTURE_FETCH_BARRIER_BIT|GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
  glok("stage");
 }
 ~DeviceGrid(){
  vaDestroyBuffer(h.d,id);vaDestroyBuffer(h.d,filter);vaDestroySurfaces(h.d,&lut,1);
  vaDestroySurfaces(h.d,&src.id,1);vaDestroySurfaces(h.d,&dst.id,1);
 }
};
LL proc(){timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
vector<int> load(string name,size_t n){
 vector<int>a(n);
 ifstream f(name,ios::binary);
 require(bool(f.read((char*)a.data(),4*n))&&f.peek()==EOF,name);
 return a;
}
constexpr int histLen=96*144*111, probeLen=13824*3;
int main(int argc,char**argv)try{
 cout<<unitbuf;
 require(argc==2,"train baseline|cut|restore");
 string mode=argv[1];bool cut=mode=="cut";
 require(cut||mode=="baseline"||mode=="restore","mode");
 require(!filesystem::exists(mode+".bin"),"existing result");
 safe();Control c(cut);
 auto samples=load("inputs.bin",16*96*513);
 auto initial=load("initial.bin",144*54);
 vector<int> scratch(7776+27216+23328+13824,0);
 copy(initial.begin(),initial.end(),scratch.begin());
 vector<int> result(histLen+probeLen,999);
 DeviceGrid engine(c);safe();
 buffer(0,samples.size()*4,samples.data());
 auto b=buffer(2,result.size()*4,result.data());
 buffer(3,scratch.size()*4,scratch.data());glok("upload");
 cout<<"training "<<mode<<" 144 trajectories 96 steps"<<endl;
 auto start=engine.h.counters();LL gpu0=render(engine.gl.fd);
 auto t0=Clock::now();auto c0=proc();
 LL guardns=0;
 for(int j=0;j<96;j++){
   if(j%4==0){
    auto t=Clock::now();safe();guardns+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
   }
   for(int s=0;s<12;s++)engine.pass(j,s);
 }
 engine.pass(0,12);
 glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
 glBindBuffer(GL_SHADER_STORAGE_BUFFER,b);
 glGetBufferSubData(GL_SHADER_STORAGE_BUFFER,0,result.size()*4,result.data());glok("results");
 LL wall=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t0).count(),cpu=proc()-c0;
 auto stop=engine.h.counters();LL gpu=render(engine.gl.fd)-gpu0;safe();
 cout<<"VE ns "<<stop[0]-start[0]<<" GPU ns "<<gpu<<" VA render/copy/video ns "<<stop[1]-start[1]<<"/"<<stop[2]-start[2]<<"/"<<stop[3]-start[3]<<" peak guard mC "<<peak<<endl;
 cout<<"submissions "<<engine.h.serial<<" CPU reads 1 at end, bytes "<<result.size()*4<<" wall ns "<<wall<<" CPU ns "<<cpu<<" guard wall ns "<<guardns<<endl;
 ofstream out(mode+".bin",ios::binary);out.write((char*)result.data(),result.size()*4);out.close();require(bool(out),"save");
 require(engine.h.serial==1057&&stop[0]>start[0]&&gpu>0&&stop[1]==start[1]&&stop[2]==start[2]&&stop[3]==start[3],"device counters");
 int bad=0;
 for(int m=0;m<512;m++)for(int t=0;t<27;t++)for(int r=0;r<3;r++){
  int x[3]={t/9-1,t/3%3-1,t%3-1};
  int a=0;for(int j=0;j<3;j++)a+=x[j]*(((m>>(r*3+j))&1)?1:-1);
  int v=result[histLen+(m*27+t)*3+r];
  if(v!=((a>0)-(a<0)))bad++;
 }
 cout<<"ternary scalar differences "<<bad<<"/41472"<<endl;
 require(cut?bad>0:bad==0,"matrix sweep failed");
 cout<<"END "<<mode<<endl;
 return 0;
}catch(exception& e){cerr<<"FAILED "<<e.what()<<endl;return 1;}
