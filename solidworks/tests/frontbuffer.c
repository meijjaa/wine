/* Imitates how SOLIDWORKS draws: GL_BACK, glCopyPixels to GL_FRONT, glFlush. */
#include <windows.h>
#define GLAPI __declspec(dllimport)
#define GLAPIENTRY __stdcall
#define APIENTRYP *
#define GL_GLEXT_LEGACY
#define __gl_glext_h_
#include "inc/GL/gl.h"
#include <stdio.h>

typedef HGLRC (WINAPI*CC)(HDC,HGLRC,const int*); typedef BOOL (WINAPI*CP)(HDC,const int*,const FLOAT*,UINT,int*,UINT*);
static CC cc; static CP cp; static HWND frame; struct V{HWND w;HDC dc;HGLRC rc;} A,B;
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_PAINT&&h!=frame){ValidateRect(h,0);return 0;} if(m==WM_ERASEBKGND&&h!=frame)return 1; return DefWindowProcA(h,m,w,l);}
static void pump(int ms){DWORD t=GetTickCount();MSG m;do{while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}Sleep(5);}while(GetTickCount()-t<ms);}
static void cur(struct V*v){if(!wglMakeCurrent(v->dc,v->rc))printf("makecurrent %lu\n",GetLastError());RECT r;GetClientRect(v->w,&r);glViewport(0,0,r.right,r.bottom);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,1,0,1,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();}
static void q(float x0,float y0,float x1,float y1,float r,float g,float b){glColor3f(r,g,b);glBegin(GL_QUADS);glVertex2f(x0,y0);glVertex2f(x1,y0);glVertex2f(x1,y1);glVertex2f(x0,y1);glEnd();}
static void make(struct V*v,int x,int y,int w,int h){
 v->w=CreateWindowA("V","v",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,x,y,w,h,frame,0,0,0);v->dc=GetDC(v->w);
 int f=0;UINT n=0;const int pa[]={0x2001,1,0x2010,1,0x2011,1,0x2003,0x2027,0x2013,0x202b,0x2014,24,0x201b,8,0x2022,24,0x2023,8,0};
 cp(v->dc,pa,0,1,&f,&n);PIXELFORMATDESCRIPTOR pfd={sizeof pfd};DescribePixelFormat(v->dc,f,sizeof pfd,&pfd);SetPixelFormat(v->dc,f,&pfd);
 const int a[]={0x2091,4,0x2092,5,0x9126,2,0x2094,4,0x8256,0x8261,0};v->rc=cc(v->dc,0,a);if(!v->rc)printf("geen context\n");}
static void present(struct V*v){RECT r;GetClientRect(v->w,&r);glReadBuffer(GL_BACK);glDrawBuffer(GL_FRONT);glDisable(GL_DEPTH_TEST);glRasterPos2f(0,0);glCopyPixels(0,0,r.right,r.bottom,GL_COLOR);glFlush();glDrawBuffer(GL_BACK);}
static void scene(struct V*v,float r,float g,float b,int planes){cur(v);glDrawBuffer(GL_BACK);glClearColor(r,g,b,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(planes)q(.6,.6,.9,.9,0,1,1);present(v);}
static void hot(struct V*v,int on){cur(v);glDrawBuffer(GL_FRONT);if(on)q(.1,.1,.4,.4,1,.5,0);else{glReadBuffer(GL_BACK);RECT r;GetClientRect(v->w,&r);glEnable(GL_SCISSOR_TEST);glScissor(0,0,r.right/2,r.bottom/2);glRasterPos2f(0,0);glCopyPixels(0,0,r.right/2,r.bottom/2,GL_COLOR);glDisable(GL_SCISSOR_TEST);}glFlush();glDrawBuffer(GL_BACK);}
static int N;static void step(const char*s){char f[64];printf("STEP %d %s err %x\n",++N,s,glGetError());fflush(stdout);sprintf(f,"r%d",N);FILE*o=fopen(f,"w");if(o)fclose(o);sprintf(f,"g%d",N);for(int i=0;i<1500&&GetFileAttributesA(f)==INVALID_FILE_ATTRIBUTES;i++)pump(10);}
int main(void){WNDCLASSA c={CS_OWNDC|CS_HREDRAW|CS_VREDRAW,proc};c.hCursor=LoadCursorA(0,(char*)IDC_ARROW);c.lpszClassName="V";RegisterClassA(&c);c.lpszClassName="F";c.style=0;c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&c);
 HWND t=CreateWindowA("V","t",WS_POPUP,0,0,10,10,0,0,0,0);HDC d=GetDC(t);PIXELFORMATDESCRIPTOR p={sizeof p,1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,0,24};SetPixelFormat(d,ChoosePixelFormat(d,&p),&p);HGLRC g=wglCreateContext(d);wglMakeCurrent(d,g);
 cc=(CC)wglGetProcAddress("wglCreateContextAttribsARB");cp=(CP)wglGetProcAddress("wglChoosePixelFormatARB");wglMakeCurrent(0,0);
 frame=CreateWindowA("F","swtest",WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN,0,0,1200,800,0,0,0,0);pump(500);
 make(&A,0,100,1200,700);cur(&A);printf("%s\n",glGetString(GL_RENDERER));
 scene(&A,.2,.2,.2,0);step("A grijs");
 scene(&A,.2,.2,.2,1);step("A vlakken");
 hot(&A,1);step("A highlight");
 hot(&A,0);step("A highlight weg");
 for(int i=0;i<30;i++){hot(&A,i%2==0);pump(16);}hot(&A,1);step("A na 30x hover");
 SetWindowPos(A.w,0,0,100,600,700,SWP_NOZORDER);make(&B,600,100,600,700);
 scene(&A,.2,.2,.2,1);scene(&B,0,.3,0,0);step("AB basis");
 scene(&B,0,.3,0,1);step("B vlakken");
 hot(&B,1);step("B highlight");
 hot(&A,1);step("A highlight naast B");
 hot(&B,0);step("B highlight weg");
 for(int i=0;i<40;i++){hot(i%4<2?&A:&B,i%2==0);pump(16);}hot(&A,1);hot(&B,1);step("AB na 40x hover");
 SetWindowPos(B.w,HWND_TOP,0,100,1200,700,0);scene(&B,0,0,.4,1);hot(&B,1);step("B groot over A");
 ShowWindow(B.w,SW_HIDE);SetWindowPos(A.w,HWND_TOP,0,100,1200,700,0);scene(&A,.2,.2,.2,1);hot(&A,1);step("terug naar A");
 HWND o=CreateWindowA("STATIC","",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|SS_WHITERECT,500,300,120,60,A.w,0,0,0);pump(100);
 hot(&A,0);step("knop over beeld, highlight weg");
 hot(&A,1);step("knop over beeld, highlight");
 scene(&A,.2,.2,.2,0);step("knop over beeld, nieuwe scene");
 scene(&A,.2,.2,.2,1);DestroyWindow(o);pump(100);scene(&A,.2,.2,.2,1);hot(&A,1);step("knop weg");
 hot(&A,0);step("na knop, highlight weg");
 HWND u=CreateWindowExA(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,"STATIC","",WS_POPUP|WS_VISIBLE|SS_WHITERECT,450,350,150,80,frame,0,0,0);pump(150);
 hot(&A,1);step("zwevend venster, highlight");DestroyWindow(u);pump(100);hot(&A,0);step("zwevend venster weg");
 SetWindowPos(frame,0,0,0,1400,900,SWP_NOZORDER);SetWindowPos(A.w,0,0,100,1400,800,SWP_NOZORDER);pump(150);scene(&A,.2,.2,.2,1);hot(&A,1);step("groter");
 SetWindowPos(A.w,0,0,100,1200,700,SWP_NOZORDER);SetWindowPos(frame,0,0,0,1200,800,SWP_NOZORDER);pump(150);scene(&A,.2,.2,.2,1);step("kleiner");
 LARGE_INTEGER fq,t0,t1;QueryPerformanceFrequency(&fq);QueryPerformanceCounter(&t0);
 for(int i=0;i<300;i++){scene(&A,.2,.2,.2,i&1);hot(&A,i%3==0);}glFinish();QueryPerformanceCounter(&t1);printf("TEMPO %.2f ms per beeld\n",(t1.QuadPart-t0.QuadPart)*1000.0/fq.QuadPart/600);
 scene(&A,.2,.2,.2,1);hot(&A,1);step("na 600 snelle beelden");
 make(&B,0,100,1200,700);SetWindowPos(B.w,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
 for(int i=0;i<40;i++){struct V*v=i&1?&A:&B;ShowWindow((i&1?&B:&A)->w,SW_HIDE);ShowWindow(v->w,SW_SHOW);scene(v,i&1?.2:0,i&1?.2:.3,i&1?.2:0,1);hot(v,1);hot(v,0);pump(10);}
 step("40x gewisseld van document");
 ShowWindow(A.w,SW_HIDE);ShowWindow(B.w,SW_SHOW);scene(&B,0,.3,0,1);
 cur(&B);glDrawBuffer(GL_FRONT);for(int i=0;i<60;i++){q(.1,.1,.4,.4,1,.5,0);glFlush();pump(5);}glFinish();glDrawBuffer(GL_BACK);step("B lang op front (extrude-voorbeeld)");
 scene(&B,0,.3,0,0);step("B bevestigd");
 return 0;}
