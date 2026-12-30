/* libGL.so.1 between Wine's winex11.so and the real driver, for sldworks.exe only.
 *
 * SOLIDWORKS never swaps buffers. It draws a frame in GL_BACK, copies it to GL_FRONT with
 * glCopyPixels, draws highlights straight into GL_FRONT and calls glFlush. Under XWayland
 * the front buffer of a window is not reliably shown or preserved.
 *
 * This keeps an own copy of the front buffer. While the program draws to GL_FRONT, the real
 * GL_BACK holds that copy (so the depth buffer still matches) and the program's back buffer
 * is saved. glFlush and glFinish show the copy with a normal buffer swap.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <GL/glext.h>
typedef void (*Fn)(void);
typedef Fn (*GetProc)(const GLubyte *);
static GetProc next;
static int active,debug,waitswap;
static pthread_once_t once=PTHREAD_ONCE_INIT;
enum {FRONT,SAVED};
struct view {
    GLXContext ctx; GLXDrawable draw;
    int usable,w,h,front,pending,flushed,shown;
    GLuint fb[2],rb[2]; GLenum read;
};
static struct view views[64];
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static __thread struct view *last;

#define LIST(X) \
 X(PFNGLBLITNAMEDFRAMEBUFFERPROC,glBlitNamedFramebuffer) X(PFNGLCREATEFRAMEBUFFERSPROC,glCreateFramebuffers) \
 X(PFNGLCREATERENDERBUFFERSPROC,glCreateRenderbuffers) X(PFNGLNAMEDRENDERBUFFERSTORAGEPROC,glNamedRenderbufferStorage) \
 X(PFNGLNAMEDFRAMEBUFFERRENDERBUFFERPROC,glNamedFramebufferRenderbuffer) X(PFNGLDELETERENDERBUFFERSPROC,glDeleteRenderbuffers) \
 X(PFNGLNAMEDFRAMEBUFFERDRAWBUFFERPROC,glNamedFramebufferDrawBuffer) X(PFNGLNAMEDFRAMEBUFFERREADBUFFERPROC,glNamedFramebufferReadBuffer) \
 X(PFNGLBINDFRAMEBUFFERPROC,glBindFramebuffer) X(PFNGLBLITFRAMEBUFFERPROC,glBlitFramebuffer) \
 X(void(*)(GLenum),glDrawBuffer) X(void(*)(GLenum),glReadBuffer) X(void(*)(void),glFlush) X(void(*)(void),glFinish) \
 X(void(*)(GLenum,GLint*),glGetIntegerv) X(GLboolean(*)(GLenum),glIsEnabled) X(void(*)(GLenum),glEnable) X(void(*)(GLenum),glDisable) \
 X(void(*)(GLint,GLint,GLsizei,GLsizei,GLenum),glCopyPixels) \
 X(void(*)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*),glReadPixels) \
 X(void(*)(GLenum,GLint,GLint,GLint,GLint,GLint,GLsizei,GLsizei),glCopyTexSubImage2D) \
 X(GLXContext(*)(void),glXGetCurrentContext) X(GLXDrawable(*)(void),glXGetCurrentDrawable) X(Display*(*)(void),glXGetCurrentDisplay) \
 X(void(*)(Display*,GLXDrawable),glXSwapBuffers) X(void(*)(Display*,GLXContext),glXDestroyContext) \
 X(void(*)(Display*,GLXDrawable,int,unsigned*),glXQueryDrawable) X(void(*)(Display*,GLXDrawable,int),glXSwapIntervalEXT) \
 X(Bool(*)(Display*,GLXDrawable,int64_t,int64_t*,int64_t*,int64_t*),glXWaitForSbcOML)
#define X(t,n) static __typeof__(t) r_##n;
LIST(X)
#undef X
static int get(GLenum e) { GLint v=0; r_glGetIntegerv(e,&v); return v; }

__attribute__((constructor)) static void start(void);
static void load(void) {
    static const char *const paths[]={"/usr/lib/libGL.so.1","/usr/lib/x86_64-linux-gnu/libGL.so.1","/usr/lib64/libGL.so.1"};
    void *lib=NULL;
    for(int i=0;!lib && i<3;i++) lib=dlopen(paths[i],RTLD_NOW|RTLD_GLOBAL);
    if(!lib || !(next=(GetProc)dlsym(lib,"glXGetProcAddressARB"))) return;
    char cmd[4096]; size_t n=0; FILE *f=fopen("/proc/self/cmdline","r");
    if(f) { n=fread(cmd,1,sizeof(cmd)-1,f); fclose(f); }
    cmd[n]=0;
    /* argv[0] of a Wine process is the Windows path of the program. */
    for(size_t i=0;i<n;i+=strlen(cmd+i)+1) {
        char *p=strrchr(cmd+i,'\\'),*q=strrchr(cmd+i,'/');
        const char *base=p>q ? p+1 : q ? q+1 : cmd+i;
        if(!strcasecmp(base,"sldworks.exe")) { active=1; break; }
        if(strcasestr(base,".exe")) break;
    }
    if(getenv("SW_GL_FRONT") && !strcmp(getenv("SW_GL_FRONT"),"0")) active=0;
    waitswap=getenv("SW_GL_WAIT")!=NULL;
    debug=active && getenv("SW_GL_DEBUG");
#define X(t,n) if(!(r_##n=(t)next((const GLubyte*)#n))) { active=0; if(debug) fprintf(stderr,"swgl mist %s\n",#n); }
    LIST(X)
#undef X
}

static void blit(struct view *v,GLuint from,GLuint to) {
    r_glBlitNamedFramebuffer(from,to,0,0,v->w,v->h,0,0,v->w,v->h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
}
struct keep { int scissor,srgb; };
static struct keep plain(void) {
    struct keep k={r_glIsEnabled(GL_SCISSOR_TEST),r_glIsEnabled(GL_FRAMEBUFFER_SRGB)};
    if(k.scissor) r_glDisable(GL_SCISSOR_TEST);
    if(k.srgb) r_glDisable(GL_FRAMEBUFFER_SRGB);
    return k;
}
static void undo(struct keep k) {
    if(k.scissor) r_glEnable(GL_SCISSOR_TEST);
    if(k.srgb) r_glEnable(GL_FRAMEBUFFER_SRGB);
}

static struct view *view(void) {
    if(!active) return NULL;
    GLXContext c=r_glXGetCurrentContext();
    if(!c) return NULL;
    GLXDrawable d=r_glXGetCurrentDrawable();
    struct view *v=last;
    if(!v || v->ctx!=c) {
        v=NULL;
        pthread_mutex_lock(&lock);
        for(int i=0;i<64;i++) if(views[i].ctx==c) { v=&views[i]; break; }
        for(int i=0;!v && i<64;i++) if(!views[i].ctx) {
            v=&views[i]; memset(v,0,sizeof(*v)); v->ctx=c;
        }
        pthread_mutex_unlock(&lock);
        if(!v) return NULL;
        last=v;
    }
    if(v->draw!=d) {
        v->draw=d; v->w=v->h=v->front=v->pending=0; v->read=GL_BACK;
        v->usable=d && get(GL_MAJOR_VERSION)*10+get(GL_MINOR_VERSION)>=45 &&
                  get(GL_DOUBLEBUFFER) && !get(GL_STEREO) && !get(GL_SAMPLE_BUFFERS);
        if(debug) fprintf(stderr,"swgl view gl%d%d db %d st %d ms %d\n",get(GL_MAJOR_VERSION),get(GL_MINOR_VERSION),get(GL_DOUBLEBUFFER),get(GL_STEREO),get(GL_SAMPLE_BUFFERS));
        if(v->usable) r_glXSwapIntervalEXT(r_glXGetCurrentDisplay(),d,0);
    }
    return v->usable ? v : NULL;
}
static int fit(struct view *v) {
    unsigned w=0,h=0; Display *dpy=r_glXGetCurrentDisplay();
    r_glXQueryDrawable(dpy,v->draw,GLX_WIDTH,&w); r_glXQueryDrawable(dpy,v->draw,GLX_HEIGHT,&h);
    if(!w || !h) return 0;
    if((int)w==v->w && (int)h==v->h) return 1;
    if(!v->fb[0]) r_glCreateFramebuffers(2,v->fb);
    GLuint old[2]={v->rb[0],v->rb[1]};
    r_glCreateRenderbuffers(2,v->rb);
    for(int i=0;i<2;i++) {
        r_glNamedRenderbufferStorage(v->rb[i],GL_RGBA8,w,h);
        r_glNamedFramebufferRenderbuffer(v->fb[i],GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,v->rb[i]);
    }
    if(old[0]) r_glDeleteRenderbuffers(2,old);
    v->w=w; v->h=h;
    blit(v,0,v->fb[FRONT]); blit(v,0,v->fb[SAVED]);
    return 1;
}
static void enter(struct view *v) {
    if(v->front) return;
    struct keep k=plain();
    r_glNamedFramebufferReadBuffer(0,GL_BACK); r_glNamedFramebufferDrawBuffer(0,GL_BACK);
    if(fit(v)) { blit(v,0,v->fb[SAVED]); blit(v,v->fb[FRONT],0); v->front=1; v->flushed=0; }
    undo(k);
}
static void leave(struct view *v) {
    if(!v->front) return;
    struct keep k=plain();
    blit(v,0,v->fb[FRONT]); blit(v,v->fb[SAVED],0);
    v->front=0;
    if(!v->flushed) v->pending=1;
    undo(k);
}
/* Wine copies document windows to the main window after glFlush returns. The swap must be
 * finished by then, otherwise the screen stays one picture behind. */
static void swap(struct view *v) {
    Display *dpy=r_glXGetCurrentDisplay(); int64_t ust,msc,sbc;
    r_glXSwapBuffers(dpy,v->draw);
    if(waitswap) r_glXWaitForSbcOML(dpy,v->draw,0,&ust,&msc,&sbc);
}
static void show(struct view *v) {
    if(!v->front && !v->pending) return;
    struct keep k=plain();
    GLenum draw=GL_BACK;
    if(v->front) blit(v,0,v->fb[FRONT]);
    else {
        int fbo=get(GL_DRAW_FRAMEBUFFER_BINDING);
        if(!fbo) { draw=get(GL_DRAW_BUFFER); r_glNamedFramebufferDrawBuffer(0,GL_BACK); }
        blit(v,0,v->fb[SAVED]); blit(v,v->fb[FRONT],0);
    }
    if(debug && v->shown++<5) fprintf(stderr,"swgl %dx%d front %d\n",v->w,v->h,v->front);
    swap(v);
    blit(v,v->fb[v->front ? FRONT : SAVED],0);
    if(draw!=GL_BACK) r_glNamedFramebufferDrawBuffer(0,draw);
    v->pending=0; v->flushed=1;
    undo(k);
}
static int isfront(GLenum m) { return m==GL_FRONT || m==GL_FRONT_LEFT; }
static int isback(GLenum m) { return m==GL_BACK || m==GL_BACK_LEFT; }

static void h_glDrawBuffer(GLenum m) {
    struct view *v=view();
    if(v && !get(GL_DRAW_FRAMEBUFFER_BINDING)) {
        if(isfront(m)) { enter(v); if(v->front) return; }
        else leave(v);
    }
    r_glDrawBuffer(m);
}
static void h_glNamedFramebufferDrawBuffer(GLuint fb,GLenum m) {
    struct view *v=fb ? NULL : view();
    if(v) { if(isfront(m)) { enter(v); if(v->front) return; } else leave(v); }
    r_glNamedFramebufferDrawBuffer(fb,m);
}
static void h_glReadBuffer(GLenum m) {
    struct view *v=view();
    if(v && !get(GL_READ_FRAMEBUFFER_BINDING) && (isfront(m) || isback(m))) { v->read=m; m=GL_BACK; }
    r_glReadBuffer(m);
}
static void h_glNamedFramebufferReadBuffer(GLuint fb,GLenum m) {
    struct view *v=fb ? NULL : view();
    if(v && (isfront(m) || isback(m))) { v->read=m; m=GL_BACK; }
    r_glNamedFramebufferReadBuffer(fb,m);
}
static GLuint source(struct view *v) {
    if(!v->w && !(isfront(v->read) && fit(v))) return 0;
    if(isfront(v->read)) return v->front ? 0 : v->fb[FRONT];
    return v->front ? v->fb[SAVED] : 0;
}
static GLuint redirect(int colour) {
    struct view *v=colour ? view() : NULL;
    GLuint s=v && !get(GL_READ_FRAMEBUFFER_BINDING) ? source(v) : 0;
    if(s) r_glBindFramebuffer(GL_READ_FRAMEBUFFER,s);
    return s;
}
static void h_glCopyPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum kind) {
    GLuint s=redirect(kind==GL_COLOR);
    r_glCopyPixels(x,y,w,h,kind);
    if(s) r_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
}
static void h_glReadPixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum t,void *p) {
    GLuint s=redirect(f!=GL_DEPTH_COMPONENT && f!=GL_STENCIL_INDEX && f!=GL_DEPTH_STENCIL);
    r_glReadPixels(x,y,w,h,f,t,p);
    if(s) r_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
}
static void h_glCopyTexSubImage2D(GLenum t,GLint l,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h) {
    GLuint s=redirect(1);
    r_glCopyTexSubImage2D(t,l,xo,yo,x,y,w,h);
    if(s) r_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
}
static void h_glBlitFramebuffer(GLint a,GLint b,GLint c,GLint d,GLint e,GLint f,GLint g,GLint h,GLbitfield m,GLenum q) {
    GLuint s=redirect(m==GL_COLOR_BUFFER_BIT);
    r_glBlitFramebuffer(a,b,c,d,e,f,g,h,m,q);
    if(s) r_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
}
static void h_glBlitNamedFramebuffer(GLuint r,GLuint w,GLint a,GLint b,GLint c,GLint d,GLint e,GLint f,GLint g,GLint h,GLbitfield m,GLenum q) {
    struct view *v=!r && m==GL_COLOR_BUFFER_BIT ? view() : NULL;
    r_glBlitNamedFramebuffer(v ? source(v) : r,w,a,b,c,d,e,f,g,h,m,q);
}
static void h_glGetIntegerv(GLenum e,GLint *p) {
    r_glGetIntegerv(e,p);
    if(e!=GL_DRAW_BUFFER && e!=GL_DRAW_BUFFER0 && e!=GL_READ_BUFFER) return;
    struct view *v=view();
    if(!v) return;
    if(e==GL_READ_BUFFER) { if(!get(GL_READ_FRAMEBUFFER_BINDING) && isback(*p)) *p=v->read; }
    else if(v->front && !get(GL_DRAW_FRAMEBUFFER_BINDING)) *p=GL_FRONT;
}
static void h_glFlush(void) { struct view *v=view(); if(v) show(v); r_glFlush(); }
static void h_glFinish(void) { struct view *v=view(); if(v) show(v); r_glFinish(); }
static void h_glXSwapBuffers(Display *dpy,GLXDrawable d) {
    struct view *v=view();
    if(v && v->draw==d) {
        leave(v);
        struct keep k=plain();
        if(fit(v)) blit(v,0,v->fb[FRONT]);
        v->pending=0;
        undo(k);
    }
    r_glXSwapBuffers(dpy,d);
}
/* Every highlight is a swap here, so waiting for the screen would make SOLIDWORKS slow. */
static void h_glXSwapIntervalEXT(Display *dpy,GLXDrawable d,int n) { (void)n; r_glXSwapIntervalEXT(dpy,d,0); }
static int h_glXSwapIntervalMESA(unsigned n) { (void)n; return 0; }
static int h_glXSwapIntervalSGI(int n) { (void)n; return 0; }
static void h_glXDestroyContext(Display *dpy,GLXContext c) {
    pthread_mutex_lock(&lock);
    for(int i=0;i<64;i++) if(views[i].ctx==c) memset(&views[i],0,sizeof(views[i]));
    pthread_mutex_unlock(&lock);
    r_glXDestroyContext(dpy,c);
}

static void start(void) { pthread_once(&once,load); }
/* Wine asks for the OpenGL 1.x functions with dlsym, so export those by name as well. */
#define E(f) extern __typeof__(f) f __attribute__((alias("h_"#f),visibility("default")));
E(glDrawBuffer) E(glReadBuffer) E(glCopyPixels) E(glReadPixels) E(glCopyTexSubImage2D) E(glGetIntegerv)
E(glFlush) E(glFinish) E(glXSwapBuffers) E(glXDestroyContext)
#undef E
__attribute__((visibility("default"))) Fn glXGetProcAddressARB(const GLubyte *name) {
    pthread_once(&once,load);
    if(!next) return NULL;
    if(active) {
        const char *n=(const char*)name;
#define H(f) if(!strcmp(n,#f)) return (Fn)h_##f;
        H(glDrawBuffer) H(glReadBuffer) H(glNamedFramebufferDrawBuffer) H(glNamedFramebufferReadBuffer)
        H(glCopyPixels) H(glReadPixels) H(glCopyTexSubImage2D) H(glBlitFramebuffer) H(glBlitNamedFramebuffer)
        H(glGetIntegerv) H(glFlush) H(glFinish) H(glXSwapBuffers) H(glXDestroyContext)
        H(glXSwapIntervalEXT) H(glXSwapIntervalMESA) H(glXSwapIntervalSGI)
#undef H
    }
    return next(name);
}
__attribute__((visibility("default"))) Fn glXGetProcAddress(const GLubyte *name) { return glXGetProcAddressARB(name); }
