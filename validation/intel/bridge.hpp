#include <epoxy/egl.h>
#include <epoxy/gl.h>
#include <gbm.h>
#include <va/va_drmcommon.h>
#include "native.hpp"
static void glok(string w){auto e=glGetError();require(!e,w+" GL "+to_string(e));}
static GLuint shader(string s){
 GLuint sh=glCreateShader(GL_COMPUTE_SHADER);const char* txt=s.c_str();
 glShaderSource(sh,1,&txt,nullptr);glCompileShader(sh);
 GLint good=0;char msg[4096]={};glGetShaderiv(sh,GL_COMPILE_STATUS,&good);
 if(!good){glGetShaderInfoLog(sh,4096,nullptr,msg);throw runtime_error(msg);}
 GLuint prog=glCreateProgram();glAttachShader(prog,sh);glLinkProgram(prog);
 glGetProgramiv(prog,GL_LINK_STATUS,&good);if(!good){glGetProgramInfoLog(prog,4096,nullptr,msg);throw runtime_error(msg);}
 glDeleteShader(sh);return prog;
}
struct Shared{
 int sharedfd=-1;
 int fd; gbm_device* gb; EGLDisplay display; EGLContext ctx;vector<GLuint> textures;vector<EGLImageKHR> images;
 Shared(){
  fd=open("/dev/dri/renderD128",O_RDWR|O_CLOEXEC);require(fd>=0,"render fd");
  gb=gbm_create_device(fd);require(gb,"no gbm");
  display=eglGetPlatformDisplayEXT(EGL_PLATFORM_GBM_KHR,gb,nullptr);EGLint x,y;
  require(eglInitialize(display,&x,&y),"EGL init");
  require(eglBindAPI(EGL_OPENGL_API),"OpenGL");
  EGLint attr[]={EGL_CONTEXT_MAJOR_VERSION,4,EGL_CONTEXT_MINOR_VERSION,5,EGL_NONE};
  ctx=eglCreateContext(display,EGL_NO_CONFIG_KHR,EGL_NO_CONTEXT,attr);
  require(ctx!=EGL_NO_CONTEXT && eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,ctx),"surfaceless context");
  string renderer=(const char*)glGetString(GL_RENDERER);
  cout<<renderer<<" GL "<<glGetString(GL_VERSION)<<endl;
  require(renderer.find("Intel")!=string::npos,"non Intel");
 }
 GLuint import(HW& h,VASurfaceID surface,int k){
  VADRMPRIMESurfaceDescriptor desc={};
  VA(vaExportSurfaceHandle(h.d,surface,VA_SURFACE_ATTRIB_MEM_TYPE_DRM_PRIME_2,VA_EXPORT_SURFACE_READ_WRITE|VA_EXPORT_SURFACE_SEPARATE_LAYERS,&desc));
  require(desc.num_layers==2,"NV12 layers");auto a=desc.layers[k];auto obj=desc.objects[a.object_index[0]];
  if(k==1){sharedfd=dup(obj.fd);require(sharedfd>=0,"cannot retain chroma fd");}
  require(a.num_planes==1,"unsupported modifier planes");
  EGLint p[]={EGL_WIDTH,h.width>>k,EGL_HEIGHT,h.height>>k,EGL_LINUX_DRM_FOURCC_EXT,int(a.drm_format),
   EGL_DMA_BUF_PLANE0_FD_EXT,obj.fd,EGL_DMA_BUF_PLANE0_OFFSET_EXT,int(a.offset[0]),EGL_DMA_BUF_PLANE0_PITCH_EXT,int(a.pitch[0]),
   EGL_DMA_BUF_PLANE0_MODIFIER_LO_EXT,int(obj.drm_format_modifier),EGL_DMA_BUF_PLANE0_MODIFIER_HI_EXT,int(obj.drm_format_modifier>>32),EGL_NONE};
  EGLImageKHR im=eglCreateImageKHR(display,EGL_NO_CONTEXT,EGL_LINUX_DMA_BUF_EXT,nullptr,p);
  for(unsigned i=0;i<desc.num_objects;i++)close(desc.objects[i].fd);
  require(im!=EGL_NO_IMAGE_KHR,"import "+to_string(eglGetError()));
  images.push_back(im); GLuint tex;glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
  glEGLImageTargetTexture2DOES(GL_TEXTURE_2D,im);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  GLint fmt=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&fmt);glok("import");
  cout<<"shared plane "<<k<<" GL format "<<hex<<fmt<<" modifier "<<obj.drm_format_modifier<<dec<<endl;
  textures.push_back(tex);return tex;
 }
 ~Shared(){
  if(sharedfd>=0)close(sharedfd);
  glDeleteTextures(textures.size(),textures.data());for(auto im:images)eglDestroyImageKHR(display,im);
  eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,ctx);eglTerminate(display);gbm_device_destroy(gb);close(fd);
 }
};
struct Pass{
 HW* h; VABufferID f,id; VASurfaceID out;
 Pass(HW& hw,VASurfaceID a,VASurfaceID b,float hue,float gain,float brightness=0):h(&hw),out(b){
  f=h->color(hue,gain,brightness);
  VAProcPipelineParameterBuffer p={};p.surface=a;p.surface_color_standard=p.output_color_standard=VAProcColorStandardBT601;
  p.input_color_properties.color_range=p.output_color_properties.color_range=VA_SOURCE_RANGE_REDUCED;
  p.filters=&f;p.num_filters=1;
  VA(vaCreateBuffer(h->d,h->ctx,VAProcPipelineParameterBufferType,sizeof(p),1,&p,&id));
 }
 void run(bool sync){
  VA(vaBeginPicture(h->d,h->ctx,out));VA(vaRenderPicture(h->d,h->ctx,&id,1));VA(vaEndPicture(h->d,h->ctx));h->serial++;
  if(sync){VA(vaSyncSurface(h->d,out));}
 }
 ~Pass(){vaDestroyBuffer(h->d,id);vaDestroyBuffer(h->d,f);}
};
