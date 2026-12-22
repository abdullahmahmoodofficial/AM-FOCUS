// AM FOCUS Setup - next-next installer by Abdullah Mahmood
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "assets.h"
#include "payload.h"

typedef struct { UINT32 GdiplusVersion; void *DebugEventCallback; BOOL SuppressBackgroundThread; BOOL SuppressExternalCodecs; } GdiplusStartupInput;
__declspec(dllimport) int __stdcall GdiplusStartup(ULONG_PTR*, const GdiplusStartupInput*, void*);
__declspec(dllimport) int __stdcall GdipCreateBitmapFromStream(void*, void**);
__declspec(dllimport) int __stdcall GdipCreateFromHDC(HDC, void**);
__declspec(dllimport) int __stdcall GdipDrawImageRectI(void*, void*, int, int, int, int);
__declspec(dllimport) int __stdcall GdipDeleteGraphics(void*);
__declspec(dllimport) int __stdcall GdipSetInterpolationMode(void*, int);
static void *g_logo;
static void* LoadPng(const unsigned char*d,unsigned int len){
  HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,len);if(!h)return NULL;
  void*m=GlobalLock(h);memcpy(m,d,len);GlobalUnlock(h);
  IStream*st=NULL;if(CreateStreamOnHGlobal(h,TRUE,&st)!=S_OK){GlobalFree(h);return NULL;}
  void*img=NULL;GdipCreateBitmapFromStream(st,&img);st->lpVtbl->Release(st);return img;
}
static void DrawPng(HDC dc,void*img,int x,int y,int w,int h){
  if(!img)return;void*g=NULL;if(GdipCreateFromHDC(dc,&g)!=0)return;
  GdipSetInterpolationMode(g,7);GdipDrawImageRectI(g,img,x,y,w,h);GdipDeleteGraphics(g);
}

#define COL_BG RGB(244,246,251)
#define COL_SIDE RGB(7,24,52)
#define COL_TEXT RGB(18,28,52)
#define COL_MUTED RGB(96,112,140)
#define COL_ACCENT RGB(46,204,143)
#define COL_BLUE RGB(0,110,255)
#define COL_GOLD RGB(176,138,24)
#define ID_NEXT 201
#define ID_BACK 202
#define ID_CANCEL 203
#define ID_OPT_SHORTCUT 204
#define ID_OPT_STARTUP 205
#define ID_OPT_LAUNCH 206

static HINSTANCE g_inst;static HWND g_wnd,hNext,hBack,hCancel,hOptShortcut,hOptStartup,hOptLaunch;
static HFONT fTitle,fBody,fSmall,fBtn,fHead;
static int g_page=0,g_progress=0;
static WCHAR g_installDir[MAX_PATH]=L"",g_exePath[MAX_PATH]=L"";
static BOOL g_installed=FALSE;

static HFONT MakeFont(int s,int w){return CreateFontW(-s,0,0,0,w,FALSE,FALSE,FALSE,
  DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
  DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");}
static void FillC(HDC dc,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
static void RoundC(HDC dc,RECT r,int rad,COLORREF f,COLORREF bd){
  HBRUSH b=CreateSolidBrush(f);HPEN p=CreatePen(PS_SOLID,1,bd);
  HGDIOBJ ob=SelectObject(dc,b),op=SelectObject(dc,p);
  RoundRect(dc,r.left,r.top,r.right,r.bottom,rad,rad);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);}
static void TextAt(HDC dc,const WCHAR*t,RECT r,HFONT f,COLORREF c,UINT fmt){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
  HGDIOBJ of=SelectObject(dc,f);DrawTextW(dc,t,-1,&r,fmt);SelectObject(dc,of);}

static void MakeShortcut(const WCHAR*dir){
  CoInitialize(NULL);
  const GUID CLSID_ShellLink={0x00021401,0,0,{0xC0,0,0,0,0,0,0,0x46}};
  const GUID IID_IShellLinkW={0x000214F9,0,0,{0xC0,0,0,0,0,0,0,0x46}};
  const GUID IID_IPersistFile={0x0000010B,0,0,{0xC0,0,0,0,0,0,0,0x46}};
  IShellLinkW*link=NULL;
  if(CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,
      &IID_IShellLinkW,(void**)&link)==S_OK&&link){
    link->lpVtbl->SetPath(link,g_exePath);
    link->lpVtbl->SetWorkingDirectory(link,g_installDir);
    link->lpVtbl->SetDescription(link,L"AM FOCUS - by Abdullah Mahmood");
    link->lpVtbl->SetIconLocation(link,g_exePath,0);
    IPersistFile*pf=NULL;
    if(link->lpVtbl->QueryInterface(link,&IID_IPersistFile,(void**)&pf)==S_OK&&pf){
      WCHAR lnk[MAX_PATH];swprintf(lnk,MAX_PATH,L"%s\\AM FOCUS.lnk",dir);
      pf->lpVtbl->Save(pf,lnk,TRUE);pf->lpVtbl->Release(pf);
    }
    link->lpVtbl->Release(link);
  }
  CoUninitialize();
}
static BOOL DoInstall(void){
  WCHAR local[MAX_PATH];
  if(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,local)!=S_OK)return FALSE;
  swprintf(g_installDir,MAX_PATH,L"%s\\AM FOCUS",local);
  CreateDirectoryW(g_installDir,NULL);
  swprintf(g_exePath,MAX_PATH,L"%s\\AM-FOCUS.exe",g_installDir);
  FILE*f=_wfopen(g_exePath,L"wb");if(!f)return FALSE;
  fwrite(PAYLOAD,1,PAYLOAD_len,f);fclose(f);
  if(SendMessageW(hOptShortcut,BM_GETCHECK,0,0)==BST_CHECKED){
    WCHAR dir[MAX_PATH];
    if(SHGetFolderPathW(NULL,CSIDL_DESKTOPDIRECTORY,NULL,0,dir)==S_OK)MakeShortcut(dir);
    if(SHGetFolderPathW(NULL,CSIDL_PROGRAMS,NULL,0,dir)==S_OK)MakeShortcut(dir);
  }
  if(SendMessageW(hOptStartup,BM_GETCHECK,0,0)==BST_CHECKED){
    HKEY key;
    if(RegOpenKeyExW(HKEY_CURRENT_USER,
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
      0,KEY_SET_VALUE,&key)==ERROR_SUCCESS){
      WCHAR val[MAX_PATH+4];swprintf(val,MAX_PATH+4,L"\"%s\"",g_exePath);
      RegSetValueExW(key,L"AMFocus",0,REG_SZ,(const BYTE*)val,
        (DWORD)((wcslen(val)+1)*sizeof(WCHAR)));
      RegCloseKey(key);
    }
  }
  // Uninstall entry (shows in Windows Settings > Apps)
  HKEY key;
  if(RegCreateKeyExW(HKEY_CURRENT_USER,
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AMFocus",
    0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){
    WCHAR un[MAX_PATH+16];
    swprintf(un,MAX_PATH+16,L"\"%s\" /uninstall",g_exePath);
    RegSetValueExW(key,L"DisplayName",0,REG_SZ,(const BYTE*)L"AM FOCUS",
      (DWORD)(sizeof(L"AM FOCUS")));
    RegSetValueExW(key,L"Publisher",0,REG_SZ,(const BYTE*)L"Abdullah Mahmood",
      (DWORD)(sizeof(L"Abdullah Mahmood")));
    RegSetValueExW(key,L"DisplayVersion",0,REG_SZ,(const BYTE*)L"9.0.0.0",
      (DWORD)(sizeof(L"9.0.0.0")));
    RegSetValueExW(key,L"DisplayIcon",0,REG_SZ,(const BYTE*)g_exePath,
      (DWORD)((wcslen(g_exePath)+1)*sizeof(WCHAR)));
    RegSetValueExW(key,L"UninstallString",0,REG_SZ,(const BYTE*)un,
      (DWORD)((wcslen(un)+1)*sizeof(WCHAR)));
    RegCloseKey(key);
  }
  return TRUE;
}
static void UpdatePage(void){
  ShowWindow(hOptShortcut,g_page==1?SW_SHOW:SW_HIDE);
  ShowWindow(hOptStartup,g_page==1?SW_SHOW:SW_HIDE);
  ShowWindow(hOptLaunch,g_page==3?SW_SHOW:SW_HIDE);
  EnableWindow(hBack,g_page==1);
  SetWindowTextW(hNext,g_page==0?L"Next  >":g_page==1?L"Install":
    g_page==2?L"Installing...":L"Finish");
  EnableWindow(hNext,g_page!=2);
  SetWindowTextW(hCancel,g_page==3?L"Close":L"Cancel");
  InvalidateRect(g_wnd,NULL,FALSE);
}
static void LayoutWizard(HWND hwnd){
  RECT r;GetClientRect(hwnd,&r);
  MoveWindow(hBack,r.right-430,r.bottom-68,120,44,TRUE);
  MoveWindow(hNext,r.right-296,r.bottom-68,140,44,TRUE);
  MoveWindow(hCancel,r.right-142,r.bottom-68,118,44,TRUE);
}
static LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
  case WM_SIZE:LayoutWizard(hwnd);InvalidateRect(hwnd,NULL,FALSE);return 0;
  case WM_ERASEBKGND:return 1;
  case WM_COMMAND:{
    int id=LOWORD(wp);
    if(id==ID_NEXT){
      if(g_page==0){g_page=1;UpdatePage();}
      else if(g_page==1){g_page=2;g_progress=0;UpdatePage();SetTimer(hwnd,1,60,NULL);}
      else if(g_page==3){
        if(SendMessageW(hOptLaunch,BM_GETCHECK,0,0)==BST_CHECKED)
          ShellExecuteW(NULL,L"open",g_exePath,NULL,g_installDir,SW_SHOWNORMAL);
        PostQuitMessage(0);
      }
    }else if(id==ID_BACK){if(g_page==1){g_page=0;UpdatePage();}}
    else if(id==ID_CANCEL)PostQuitMessage(0);
    return 0;}
  case WM_TIMER:{
    g_progress+=7;
    if(g_progress>=70&&!g_installed){g_installed=DoInstall();}
    if(g_progress>=100){KillTimer(hwnd,1);g_page=3;UpdatePage();}
    InvalidateRect(hwnd,NULL,FALSE);return 0;}
  case WM_CTLCOLORSTATIC:{
    HDC dc=(HDC)wp;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,COL_TEXT);
    static HBRUSH bg=NULL;if(!bg)bg=CreateSolidBrush(COL_BG);
    return (LRESULT)bg;}
  case WM_DRAWITEM:{
    DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lp;int id=GetDlgCtrlID(d->hwndItem);
    BOOL primary=id==ID_NEXT;
    BOOL hot=(d->itemState&ODS_HOTLIGHT)!=0;
    RoundC(d->hDC,d->rcItem,14,
      primary?(hot?RGB(0,90,215):COL_BLUE):(hot?RGB(238,242,249):RGB(255,255,255)),
      primary?COL_BLUE:RGB(205,216,235));
    WCHAR t[64];GetWindowTextW(d->hwndItem,t,64);
    TextAt(d->hDC,t,d->rcItem,fBtn,primary?RGB(255,255,255):COL_TEXT,
      DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    return TRUE;}
  case WM_PAINT:{
    PAINTSTRUCT ps;HDC dc0=BeginPaint(hwnd,&ps);
    RECT r;GetClientRect(hwnd,&r);
    HDC dc=CreateCompatibleDC(dc0);
    HBITMAP bmp=CreateCompatibleBitmap(dc0,r.right,r.bottom);
    HGDIOBJ old=SelectObject(dc,bmp);
    FillC(dc,r,COL_BG);
    for(int i=0;i<32;i++){RECT band={0,r.bottom*i/32,250,r.bottom*(i+1)/32+1};
      FillC(dc,band,RGB(7+i/2,24+i,52+i*2));}
    RECT contentCard={282,36,r.right-28,r.bottom-104};
    RoundC(dc,contentCard,24,RGB(255,255,255),RGB(220,228,242));
    RECT logoCard={52,40,198,186};
    RoundC(dc,logoCard,24,RGB(10,38,84),COL_GOLD);
    DrawPng(dc,g_logo,60,48,130,130);
    RECT brand={0,196,250,236};
    TextAt(dc,L"AM FOCUS",brand,fHead,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    RECT pub={0,240,250,300};
    TextAt(dc,L"by Abdullah Mahmood\nVersion 9.0",pub,fSmall,RGB(170,190,220),
      DT_CENTER|DT_TOP|DT_WORDBREAK);
    {const WCHAR*steps[]={L"Welcome",L"Options",L"Installing",L"Finish"};
     for(int i=0;i<4;i++){
       int cy=352+i*52;
       RECT cir={34,cy,70,cy+36};
       BOOL active=i==g_page,done=i<g_page;
       HBRUSH cb=CreateSolidBrush(done?COL_ACCENT:(active?COL_BLUE:RGB(20,48,92)));
       HPEN cp=CreatePen(PS_SOLID,1,done?COL_ACCENT:(active?COL_BLUE:RGB(60,90,140)));
       HGDIOBJ ob=SelectObject(dc,cb),op=SelectObject(dc,cp);
       Ellipse(dc,cir.left,cir.top,cir.right,cir.bottom);
       SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(cb);DeleteObject(cp);
       WCHAR num[8];swprintf(num,8,L"%d",i+1);
       TextAt(dc,done?L"\u2713":num,cir,fBody,RGB(255,255,255),
         DT_CENTER|DT_VCENTER|DT_SINGLELINE);
       RECT st={84,cy,240,cy+36};
       TextAt(dc,steps[i],st,active?fBtn:fBody,
         active?RGB(255,255,255):RGB(170,190,220),
         DT_LEFT|DT_VCENTER|DT_SINGLELINE);
     }}
    int x=300,w=r.right-x-44;
    if(g_page==0){
      RECT t={x,64,x+w,124};
      TextAt(dc,L"Welcome to AM FOCUS Setup",t,fTitle,COL_TEXT,DT_LEFT|DT_TOP|DT_WORDBREAK);
      RECT b={x,150,x+w,420};
      TextAt(dc,L"This will install AM FOCUS on your computer.\n\n"
        L"Your strict focus teacher: choose your mission, allowed apps "
        L"and websites, and stay productive.\n\n"
        L"100% private. No internet. No data leaves your PC.\n\n"
        L"Click Next to continue.",b,fBody,COL_MUTED,DT_LEFT|DT_TOP|DT_WORDBREAK);
    }else if(g_page==1){
      RECT t={x,64,x+w,124};
      TextAt(dc,L"Install options",t,fTitle,COL_TEXT,DT_LEFT|DT_TOP|DT_WORDBREAK);
      WCHAR buf[MAX_PATH+64];
      WCHAR local[MAX_PATH];SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA,NULL,0,local);
      swprintf(buf,MAX_PATH+64,L"Install location:\n%s\\AM FOCUS",local);
      RECT b={x,150,x+w,240};
      TextAt(dc,buf,b,fBody,COL_MUTED,DT_LEFT|DT_TOP|DT_WORDBREAK);
    }else if(g_page==2){
      RECT t={x,64,x+w,124};
      TextAt(dc,L"Installing AM FOCUS...",t,fTitle,COL_TEXT,DT_LEFT|DT_TOP|DT_WORDBREAK);
      RECT bar={x,220,x+w,248};
      RoundC(dc,bar,14,RGB(226,232,244),RGB(226,232,244));
      RECT fill={bar.left,bar.top,bar.left+(bar.right-bar.left)*g_progress/100,bar.bottom};
      if(fill.right>fill.left+8)RoundC(dc,fill,14,COL_ACCENT,COL_ACCENT);
      WCHAR buf[64];swprintf(buf,64,L"%d%%",g_progress);
      RECT pc={x,262,x+w,300};
      TextAt(dc,buf,pc,fBody,COL_MUTED,DT_LEFT|DT_TOP|DT_SINGLELINE);
    }else{
      RECT t={x,64,x+w,124};
      TextAt(dc,L"Installation complete!",t,fTitle,COL_TEXT,DT_LEFT|DT_TOP|DT_WORDBREAK);
      RECT b={x,150,x+w,300};
      TextAt(dc,L"AM FOCUS has been installed successfully.\n\n"
        L"Shortcut is on your Desktop and in the Start Menu.\n\n"
        L"Click Finish to start focusing.",b,fBody,COL_MUTED,
        DT_LEFT|DT_TOP|DT_WORDBREAK);
    }
    RECT foot={0,r.bottom-86,r.right,r.bottom};
    FillC(dc,foot,RGB(255,255,255));
    BitBlt(dc0,0,0,r.right,r.bottom,dc,0,0,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    EndPaint(hwnd,&ps);return 0;}
  case WM_CLOSE:PostQuitMessage(0);return 0;
  case WM_DESTROY:PostQuitMessage(0);return 0;
  }
  return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
  (void)prev;(void)cmd;g_inst=inst;SetProcessDPIAware();
  ULONG_PTR gp;GdiplusStartupInput gi={1,NULL,FALSE,FALSE};
  GdiplusStartup(&gp,&gi,NULL);
  g_logo=LoadPng(LOGO_PNG,LOGO_PNG_len);
  fTitle=MakeFont(30,FW_BOLD);fHead=MakeFont(26,FW_BOLD);
  fBody=MakeFont(17,FW_NORMAL);fSmall=MakeFont(14,FW_NORMAL);
  fBtn=MakeFont(16,FW_BOLD);
  WNDCLASSW wc={0};wc.lpfnWndProc=WndProc;wc.hInstance=inst;
  wc.lpszClassName=L"AMFocusSetupWizard";wc.hCursor=LoadCursor(NULL,IDC_ARROW);
  wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));
  wc.hbrBackground=CreateSolidBrush(COL_BG);
  RegisterClassW(&wc);
  int sw=GetSystemMetrics(SM_CXSCREEN),sh=GetSystemMetrics(SM_CYSCREEN);
  int W=880,H=640;
  g_wnd=CreateWindowExW(0,L"AMFocusSetupWizard",L"AM FOCUS Setup",
    WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN,
    (sw-W)/2,(sh-H)/2,W,H,NULL,NULL,inst,NULL);
  hOptShortcut=CreateWindowW(L"BUTTON",L"Create Desktop and Start Menu shortcuts",
    WS_CHILD|BS_AUTOCHECKBOX,300,262,480,32,g_wnd,(HMENU)ID_OPT_SHORTCUT,inst,NULL);
  hOptStartup=CreateWindowW(L"BUTTON",L"Start AM FOCUS when Windows starts",
    WS_CHILD|BS_AUTOCHECKBOX,300,306,480,32,g_wnd,(HMENU)ID_OPT_STARTUP,inst,NULL);
  hOptLaunch=CreateWindowW(L"BUTTON",L"Launch AM FOCUS now",
    WS_CHILD|BS_AUTOCHECKBOX,300,320,480,32,g_wnd,(HMENU)ID_OPT_LAUNCH,inst,NULL);
  HWND opts[3]={hOptShortcut,hOptStartup,hOptLaunch};
  for(int i=0;i<3;i++){SendMessageW(opts[i],WM_SETFONT,(WPARAM)fBody,TRUE);
    SendMessageW(opts[i],BM_SETCHECK,BST_CHECKED,0);}
  hBack=CreateWindowW(L"BUTTON",L"<  Back",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
    W-430,H-68,120,44,g_wnd,(HMENU)ID_BACK,inst,NULL);
  hNext=CreateWindowW(L"BUTTON",L"Next  >",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
    W-296,H-68,140,44,g_wnd,(HMENU)ID_NEXT,inst,NULL);
  hCancel=CreateWindowW(L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
    W-142,H-68,118,44,g_wnd,(HMENU)ID_CANCEL,inst,NULL);
  LayoutWizard(g_wnd);
  UpdatePage();
  ShowWindow(g_wnd,show);UpdateWindow(g_wnd);
  MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  return 0;
}
