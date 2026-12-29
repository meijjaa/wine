/* A parent that, like the SOLIDWORKS panel, releases the DC it gets with WM_PRINTCLIENT. */
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <stdio.h>
static int los;
static LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_CTLCOLORSTATIC){SetBkMode((HDC)w,TRANSPARENT);return (LRESULT)GetSysColorBrush(COLOR_WINDOW);}if(m==WM_PRINTCLIENT&&los){ReleaseDC(h,(HDC)w);return 0;}
 if(m==WM_DRAWITEM){DRAWITEMSTRUCT*d=(void*)l;FillRect(d->hDC,&d->rcItem,GetStockObject(BLACK_BRUSH));return 1;}return DefWindowProcA(h,m,w,l);}
static int beeld(HWND b,int W,int H){BITMAPINFO i={{sizeof(BITMAPINFOHEADER),W,-H,1,32}};DWORD*p;HDC g=GetDC(b),d=CreateCompatibleDC(g);HBITMAP q=CreateDIBSection(0,&i,0,(void**)&p,0,0);HGDIOBJ o=SelectObject(d,q);BitBlt(d,0,0,W,H,g,0,0,SRCCOPY);GdiFlush();int n=0;DWORD wit=GetSysColor(COLOR_WINDOW)&0xffffff;for(int k=0;k<W*H;k++)n+=(p[k]&0xffffff)!=wit;SelectObject(d,o);DeleteDC(d);DeleteObject(q);ReleaseDC(b,g);return n;}
int main(){INITCOMMONCONTROLSEX x={sizeof x,ICC_STANDARD_CLASSES};InitCommonControlsEx(&x);WNDCLASSA c={0};c.lpfnWndProc=P;c.lpszClassName="V";c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&c);HWND f=CreateWindowA("V","d",WS_OVERLAPPEDWINDOW|WS_VISIBLE,0,0,1000,400,0,0,0,0);
 struct{int t;const char*n;}s[]={{BS_PUSHBUTTON,"knop"},{BS_AUTOCHECKBOX,"vakje"},{BS_AUTORADIOBUTTON,"keuze"},{BS_GROUPBOX,"groep"},{BS_OWNERDRAW,"eigen"},{BS_SPLITBUTTON,"splits"},{BS_COMMANDLINK,"link"}};
 int fout=0;for(int t=0;t<7;t++){int r[2];for(los=0;los<2;los++){HWND b=CreateWindowExA(4,"BUTTON","Full previe&w",WS_CHILD|WS_VISIBLE|s[t].t,10,10,300,40,f,(HMENU)7,0,0);RedrawWindow(f,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);RedrawWindow(b,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_UPDATENOW);r[los]=beeld(b,300,40);DestroyWindow(b);}
  int ok=r[0]>0&&r[0]==r[1];fout+=!ok;printf("%-7s normaal %5d, dc vrijgegeven %5d %s\n",s[t].n,r[0],r[1],ok?"ok":"FOUT");}
 los=1;HWND b=CreateWindowExA(4,"BUTTON","x",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,10,10,300,40,f,(HMENU)7,0,0);DWORD g0=GetGuiResources(GetCurrentProcess(),0);for(int i=0;i<3000;i++)RedrawWindow(b,0,0,RDW_INVALIDATE|RDW_UPDATENOW);printf("3000x getekend, gdi-objecten %lu -> %lu\n",g0,GetGuiResources(GetCurrentProcess(),0));
 int voor=beeld(b,300,40);SendMessageA(b,BM_SETCHECK,1,0);UpdateWindow(b);int na=beeld(b,300,40);printf("aanvinken zichtbaar: %s\n",na!=voor?"ok":"FOUT");printf("fouten %d\n",fout+(na==voor));return 0;}
