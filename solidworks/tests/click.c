/* A button that behaves like the SOLIDWORKS tick: it holds the capture while hovered and lets go on WM_CAPTURECHANGED. */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
static WNDPROC old; static int klik,hover;
static LRESULT CALLBACK B(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_MOUSEMOVE&&hover&&GetCapture()!=h)SetCapture(h);
 if(m==WM_CAPTURECHANGED&&hover&&GetCapture()==h)ReleaseCapture();
 return CallWindowProcA(old,h,m,w,l);}
static LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_COMMAND&&HIWORD(w)==BN_CLICKED)klik++;return DefWindowProcA(h,m,w,l);}
static void pomp(void){MSG m;for(int i=0;i<5;i++){while(PeekMessageA(&m,0,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageA(&m);}Sleep(5);}}
int main(){INITCOMMONCONTROLSEX x={sizeof x,ICC_STANDARD_CLASSES};InitCommonControlsEx(&x);
 WNDCLASSA c={0};c.lpfnWndProc=P;c.lpszClassName="Na";RegisterClassA(&c);HWND f=CreateWindowA("Na","d",WS_OVERLAPPEDWINDOW|WS_VISIBLE,0,0,300,200,0,0,0,0),e=CreateWindowA("EDIT","",WS_CHILD|WS_VISIBLE,100,10,80,30,f,0,0,0);
 int types[]={BS_PUSHBUTTON,BS_AUTOCHECKBOX,BS_AUTORADIOBUTTON,BS_OWNERDRAW,BS_SPLITBUTTON};
 char n[300]="";GetModuleFileNameA(GetModuleHandleA("comctl32.dll"),n,300);printf("%s vensters %d\n",n,!!f);
 for(int k=0;k<5;k++)for(hover=0;hover<2;hover++){HWND b=CreateWindowA("BUTTON","ok",WS_CHILD|WS_VISIBLE|types[k],10,10,80,30,f,(HMENU)7,0,0);old=(WNDPROC)SetWindowLongPtrA(b,GWLP_WNDPROC,(LONG_PTR)B);
  int r[4];LPARAM in=MAKELPARAM(5,5),uit=MAKELPARAM(500,500);
  SetFocus(e);klik=0;PostMessageA(b,WM_MOUSEMOVE,0,in);PostMessageA(b,WM_LBUTTONDOWN,1,in);PostMessageA(b,WM_LBUTTONUP,0,in);pomp();r[0]=klik;
  klik=0;for(int i=0;i<5;i++){PostMessageA(b,WM_MOUSEMOVE,0,in);PostMessageA(b,WM_LBUTTONDOWN,1,in);PostMessageA(b,WM_LBUTTONUP,0,in);}pomp();r[1]=klik;
  klik=0;PostMessageA(b,WM_LBUTTONDOWN,1,in);PostMessageA(b,WM_LBUTTONUP,0,uit);pomp();r[2]=klik;
  klik=0;SetFocus(b);PostMessageA(b,WM_KEYDOWN,VK_SPACE,0);PostMessageA(b,WM_KEYUP,VK_SPACE,0);pomp();r[3]=klik;
  int s=SendMessageA(b,BM_GETSTATE,0,0);
  printf("type %d hover %d: klik %d/1, vijf %d/5, buiten losgelaten %d/0, spatie %d/1, blijft ingedrukt %d/0 %s\n",types[k],hover,r[0],r[1],r[2],r[3],!!(s&BST_PUSHED),r[0]==1&&r[1]==5&&!r[2]&&r[3]==1&&!(s&BST_PUSHED)?"ok":"FOUT");
  DestroyWindow(b);}
 return 0;}
