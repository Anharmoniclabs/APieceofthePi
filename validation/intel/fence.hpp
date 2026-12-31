#include <sys/ioctl.h>
#include <linux/dma-buf.h>
static bool supportsFence(Shared& gl){
 return epoxy_has_egl_extension(gl.display,"EGL_ANDROID_native_fence_sync") &&
        epoxy_has_egl_extension(gl.display,"EGL_KHR_wait_sync");
}
static void insertWait(Shared& gl){
 dma_buf_export_sync_file info{DMA_BUF_SYNC_READ,-1};
 require(ioctl(gl.sharedfd,DMA_BUF_IOCTL_EXPORT_SYNC_FILE,&info)==0&&info.fd>=0,"video fence export failed");
 EGLint attrs[]={EGL_SYNC_NATIVE_FENCE_FD_ANDROID,info.fd,EGL_NONE};
 EGLSyncKHR sync=eglCreateSyncKHR(gl.display,EGL_SYNC_NATIVE_FENCE_ANDROID,attrs);
 require(sync!=EGL_NO_SYNC_KHR,"video fence import failed");
 require(eglWaitSyncKHR(gl.display,sync,0)==EGL_TRUE,"wait sync failed");
 require(eglDestroySyncKHR(gl.display,sync),"sync release failed");
}
