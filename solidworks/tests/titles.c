/* Imitates the group titles of a SOLIDWORKS panel: each paint moves the title 4 pixels to the right. */
#include <windows.h>
#include <stdio.h>
static HWND b[3]; static int paints, draws, clicks;
static LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_PAINT){PAINTSTRUCT p;BeginPaint(h,&p);paints++;RECT q,r;GetClientRect(h,&q);
  if(paints<400)for(int i=0;i<3;i++)if(b[i]){GetWindowRect(b[i],&r);MapWindowPoints(0,h,(POINT*)&r,2);int x=r.left+4,e=min(r.right,q.right-8);SetWindowPos(b[i],HWND_TOP,x,r.top,max(0,e-x),r.bottom-r.top,0);}
  EndPaint(h,&p);return 0;}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_DRAWITEM){draws++;return 1;}
 if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED){clicks++;return 0;}
 return DefWindowProcW(h,m,w,l);}
static void pump(int ms){MSG m;DWORD t=GetTickCount();while(GetTickCount()-t<ms){while(PeekMessageW(&m,0,0,0,1)){TranslateMessage(&m);DispatchMessageW(&m);}Sleep(1);}}
static int bad;
static void show(const char*t,int x,int y,int w){RECT r;int ok=1;for(int i=0;i<3;i++){GetWindowRect(b[i],&r);MapWindowPoints(0,GetParent(b[i]),(POINT*)&r,2);if(r.left!=x||r.top!=y+40*i||r.right-r.left!=w)ok=0;if(!i||!ok)printf("%-26s titel %d x %ld y %ld breed %ld\n",t,i,r.left,r.top,r.right-r.left);}printf("%-26s %s (paneel %dx getekend)\n",t,ok?"ok":"FOUT",paints);bad+=!ok;paints=0;}
int main(void){WNDCLASSW c={0,P,0,0,GetModuleHandleW(0),0,0,0,0,L"pan"};RegisterClassW(&c);HWND h=CreateWindowW(L"pan",0,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN,0,0,217,576,0,0,0,0);
 for(int i=0;i<3;i++)b[i]=CreateWindowExW(0x28,L"Button",L"Items To Fillet",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,0,84+40*i,217,14,h,(HMENU)(INT_PTR)(53400+i),0,0);
 pump(1200);show("na openen",4,84,205);
 for(int k=0;k<20;k++){InvalidateRect(h,0,1);pump(15);}show("20x opnieuw getekend",4,84,205);
 for(int i=0;i<3;i++)SetWindowPos(b[i],0,0,200+40*i,217,14,SWP_NOZORDER);pump(600);show("groep verplaatst",4,200,205);
 for(int i=0;i<3;i++)SetWindowPos(b[i],0,4,150+40*i,205,14,SWP_NOZORDER);pump(600);show("alleen hoogte anders",4,150,205);
 SendMessageW(b[0],WM_LBUTTONDOWN,1,MAKELPARAM(190,7));SendMessageW(b[0],WM_LBUTTONUP,0,MAKELPARAM(190,7));pump(50);printf("klik op v'tje: %s\n",clicks==1?"ok":"FOUT");bad+=clicks!=1;
 HWND n=CreateWindowExW(0,L"Button",L"x",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,10,400,100,20,h,0,0,0);SetWindowPos(n,0,14,400,96,20,SWP_NOZORDER);RECT r;GetClientRect(n,&r);printf("gewone knop verplaatst: %s\n",r.right==96?"ok":"FOUT");bad+=r.right!=96;
 printf("titel getekend %dx\nfouten %d\n",draws,bad);return 0;}
