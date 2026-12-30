#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
static int erase=1,print,ox,oy;
static LRESULT CALLBACK P(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_CTLCOLORSTATIC){SetBkMode((HDC)w,TRANSPARENT);return (LRESULT)GetSysColorBrush(COLOR_WINDOW);}
 if(m==WM_ERASEBKGND){POINT v;GetViewportOrgEx((HDC)w,&v);ox=v.x;oy=v.y;if(!erase)return 0;}if(m==WM_PRINTCLIENT){print++;return 0;}return DefWindowProcA(h,m,w,l);}
int main(){INITCOMMONCONTROLSEX x={sizeof x,0xffff};InitCommonControlsEx(&x);WNDCLASSA c={0};c.lpfnWndProc=P;c.lpszClassName="O";c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassA(&c);HWND f=CreateWindowA("O","d",WS_OVERLAPPEDWINDOW|WS_VISIBLE,0,0,1000,400,0,0,0,0);
 struct{const char*k;DWORD s;const char*n;}s[]={{"BUTTON",BS_PUSHBUTTON,"knop"},{"BUTTON",BS_AUTOCHECKBOX,"vakje"},{"BUTTON",BS_GROUPBOX,"groep"},{"BUTTON",BS_SPLITBUTTON,"splits"},{"BUTTON",BS_COMMANDLINK,"link"},{"EDIT",WS_BORDER,"edit"},{"LISTBOX",WS_BORDER,"lijst"},{"SysTabControl32",0,"tab"},{PROGRESS_CLASSA,0,"voortgang"},{"SysListView32",WS_BORDER,"lijst2"}};
 for(int t=0;t<10;t++)for(erase=1;erase>=0;erase--){HWND b=CreateWindowExA(t>4?WS_EX_CLIENTEDGE:0,s[t].k,"tekst",WS_CHILD|WS_VISIBLE|s[t].s,30,40,300,40,f,(HMENU)7,0,0);print=0;ox=oy=0;RedrawWindow(b,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_FRAME|RDW_UPDATENOW);printf("%-9s ouder tekent %d: printclient %d oorsprong %d,%d\n",s[t].n,erase,print,ox,oy);DestroyWindow(b);}return 0;}
