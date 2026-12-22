// AM FOCUS v3 - Professional fullscreen focus guard for Windows
// English UI, all installed apps with multi-select, history, Urdu sher overlay.
// 100% offline: no network code, all data stays on this PC.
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
#include <wctype.h>
#include <math.h>
#include "assets.h"

// GDI+ flat API
typedef struct { UINT32 GdiplusVersion; void *DebugEventCallback; BOOL SuppressBackgroundThread; BOOL SuppressExternalCodecs; } GdiplusStartupInput;
__declspec(dllimport) int __stdcall GdiplusStartup(ULONG_PTR*, const GdiplusStartupInput*, void*);
__declspec(dllimport) void __stdcall GdiplusShutdown(ULONG_PTR);
__declspec(dllimport) int __stdcall GdipCreateBitmapFromStream(void*, void**);
__declspec(dllimport) int __stdcall GdipCreateFromHDC(HDC, void**);
__declspec(dllimport) int __stdcall GdipDrawImageRectI(void*, void*, int, int, int, int);
__declspec(dllimport) int __stdcall GdipDeleteGraphics(void*);
__declspec(dllimport) int __stdcall GdipDisposeImage(void*);
__declspec(dllimport) int __stdcall GdipSetInterpolationMode(void*, int);
__declspec(dllimport) int __stdcall GdipSetSmoothingMode(void*, int);
__declspec(dllimport) int __stdcall GdipCreateSolidFill(unsigned int, void**);
__declspec(dllimport) int __stdcall GdipFillRectangleI(void*, void*, int, int, int, int);
__declspec(dllimport) int __stdcall GdipDeleteBrush(void*);
static void FillC(HDC,RECT,COLORREF);
static HBITMAP g_blurBmp=NULL;
static void CaptureScreenBlur(void){
  int x=GetSystemMetrics(SM_XVIRTUALSCREEN),y=GetSystemMetrics(SM_YVIRTUALSCREEN);
  int w=GetSystemMetrics(SM_CXVIRTUALSCREEN),h=GetSystemMetrics(SM_CYVIRTUALSCREEN);
  HDC screen=GetDC(NULL);HDC mem=CreateCompatibleDC(screen);
  if(g_blurBmp)DeleteObject(g_blurBmp);
  g_blurBmp=CreateCompatibleBitmap(screen,w,h);
  HGDIOBJ old=SelectObject(mem,g_blurBmp);
  BitBlt(mem,0,0,w,h,screen,x,y,SRCCOPY);
  SelectObject(mem,old);DeleteDC(mem);ReleaseDC(NULL,screen);
}
static void DrawBlurred(HDC dc,int W,int H){
  if(!g_blurBmp){FillC(dc,(RECT){0,0,W,H},RGB(244,246,251));return;}
  HDC src=CreateCompatibleDC(dc);HGDIOBJ old=SelectObject(src,g_blurBmp);
  int sw=W/18>0?W/18:1,sh=H/18>0?H/18:1;
  HDC small=CreateCompatibleDC(dc);HBITMAP sb=CreateCompatibleBitmap(dc,sw,sh);
  HGDIOBJ old2=SelectObject(small,sb);
  SetStretchBltMode(small,HALFTONE);
  StretchBlt(small,0,0,sw,sh,src,0,0,W,H,SRCCOPY);
  SetStretchBltMode(dc,HALFTONE);
  StretchBlt(dc,0,0,W,H,small,0,0,sw,sh,SRCCOPY);
  SelectObject(small,old2);DeleteObject(sb);DeleteDC(small);
  SelectObject(src,old);DeleteDC(src);
  void*g=NULL;if(GdipCreateFromHDC(dc,&g)==0){
    void*brush=NULL;GdipCreateSolidFill(0xB8FFFFFF,&brush);
    if(brush){GdipFillRectangleI(g,brush,0,0,W,H);GdipDeleteBrush(brush);}
    GdipDeleteGraphics(g);
  }
}
static ULONG_PTR g_gdiplus; static void *g_logoImg, *g_mascotImg, *g_rocketImg, *g_bgImg;
static int g_pulse=0;
static void* LoadPng(const unsigned char *data, unsigned int len){
  HGLOBAL h=GlobalAlloc(GMEM_MOVEABLE,len); if(!h) return NULL;
  void *mem=GlobalLock(h); memcpy(mem,data,len); GlobalUnlock(h);
  IStream *stream=NULL;
  if(CreateStreamOnHGlobal(h,TRUE,&stream)!=S_OK){GlobalFree(h);return NULL;}
  void *img=NULL; GdipCreateBitmapFromStream(stream,&img);
  stream->lpVtbl->Release(stream);
  return img;
}
static void DrawPng(HDC dc, void *img, int x,int y,int w,int h){
  if(!img) return; void *g=NULL; if(GdipCreateFromHDC(dc,&g)!=0) return;
  GdipSetInterpolationMode(g,7); GdipSetSmoothingMode(g,4);
  GdipDrawImageRectI(g,img,x,y,w,h); GdipDeleteGraphics(g);
}

#define COL_BG      RGB(241, 245, 252)
#define COL_SIDE    RGB(7, 24, 52)
#define COL_CARD    RGB(255, 255, 255)
#define COL_FIELD   RGB(238, 242, 249)
#define COL_TEXT    RGB(16, 38, 77)
#define COL_MUTED   RGB(96, 112, 140)
#define COL_ACCENT  RGB(16, 201, 129)
#define COL_BLUE    RGB(8, 102, 233)
#define COL_DANGER  RGB(255, 71, 87)
#define COL_GOLD    RGB(176, 138, 24)
#define COL_WARN    RGB(255, 190, 60)

#define ID_TASK 101
#define ID_MINUTES 104
#define ID_STARTUP 105
#define ID_START 106
#define ID_FREE 107
#define ID_RETURN 108
#define ID_WEBSITE 109
#define ID_SEARCH 110
#define ID_PRESET 200
#define ID_WINMIN 120
#define ID_WINMAX 121
#define ID_WINCLOSE 122
#define ID_SELECTALL 123
#define ID_DESELECTALL 124
#define ID_NAV 300
#define ID_THEME 310
#define ID_RESET 311
#define ID_FOLDER 312

static HINSTANCE g_inst;
static HWND g_setup, g_widget, g_overlay, g_appsBox;
static HWND hTask, hMinutes, hStartup, hStartBtn, hFreeBtn, hReturnBtn, hWebsite, hSearch;
static HWND hPreset[5];
static HWND hWinMin,hWinMax,hWinClose,hSelectAll,hDeselectAll;
static BOOL g_maximized=TRUE;
static BOOL g_startupOn=TRUE;
static int g_nav=0;static BOOL g_dark=FALSE;
static HWND hNav[5],hThemeBtn,hResetBtn,hFolderBtn;
static HFONT fTitle,fSub,fLabel,fBody,fSmall,fBig,fHuge,fBtn,fSher,fSide;
static HBRUSH brBg, brField, brSide;

static BOOL g_session=FALSE, g_overlayOn=FALSE;
static DWORD g_sessionEnd=0, g_graceUntil=0;
static int g_totalSeconds=600, g_anim=0;
static WCHAR g_task[256]=L"Make my presentation";
static WCHAR g_website[128]=L"";
static WCHAR g_currentApp[128]=L"-";
static WCHAR g_setupMsg[256]=L"What is your mission today?";
static int g_distractions=0, g_statSessions=0, g_statMinutes=0, g_statDistract=0;
static WCHAR g_iniPath[MAX_PATH]=L"", g_histPath[MAX_PATH]=L"";
static WCHAR g_history[4096]=L"No sessions yet. Your history will appear here.";

// Installed apps
typedef struct { WCHAR name[128]; WCHAR exe[128]; WCHAR path[MAX_PATH]; HWND check; HICON icon; BOOL selected; } AppEntry;
static AppEntry g_apps[400]; static int g_appCount=0;
static int g_scrollPos=0;
static WCHAR g_allowedExes[64][128]; static int g_allowedCount=0;
static WCHAR g_firstAllowedName[128]=L"your work";

static HFONT MakeFont(int size,int weight,const WCHAR*face){
  return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
    OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
    DEFAULT_PITCH|FF_DONTCARE,face);
}
static void FillC(HDC dc,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);}
static void RoundC(HDC dc,RECT r,int rad,COLORREF fill,COLORREF border){
  HBRUSH b=CreateSolidBrush(fill);HPEN p=CreatePen(PS_SOLID,1,border);
  HGDIOBJ ob=SelectObject(dc,b),op=SelectObject(dc,p);
  RoundRect(dc,r.left,r.top,r.right,r.bottom,rad,rad);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(b);DeleteObject(p);
}
static void TextAt(HDC dc,const WCHAR*t,RECT r,HFONT f,COLORREF c,UINT fmt){
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
  HGDIOBJ of=SelectObject(dc,f);DrawTextW(dc,t,-1,&r,fmt);SelectObject(dc,of);
}
typedef struct{PAINTSTRUCT ps;HDC dc;HDC mem;HBITMAP bmp;HGDIOBJ old;RECT r;} DBuf;
static HDC DBufBegin(HWND hwnd,DBuf*b){
  b->dc=BeginPaint(hwnd,&b->ps);GetClientRect(hwnd,&b->r);
  b->mem=CreateCompatibleDC(b->dc);
  b->bmp=CreateCompatibleBitmap(b->dc,b->r.right>0?b->r.right:1,b->r.bottom>0?b->r.bottom:1);
  b->old=SelectObject(b->mem,b->bmp);
  return b->mem;
}
static void DBufEnd(HWND hwnd,DBuf*b){
  BitBlt(b->dc,0,0,b->r.right,b->r.bottom,b->mem,0,0,SRCCOPY);
  SelectObject(b->mem,b->old);DeleteObject(b->bmp);DeleteDC(b->mem);
  EndPaint(hwnd,&b->ps);
}
static int RamPercent(void){MEMORYSTATUSEX ms;ms.dwLength=sizeof(ms);
  return GlobalMemoryStatusEx(&ms)?(int)ms.dwMemoryLoad:0;}
static int CpuPercent(void){
  static ULONGLONG pI=0,pK=0,pU=0;static int last=0;
  FILETIME fi,fk,fu;if(!GetSystemTimes(&fi,&fk,&fu))return last;
  ULONGLONG i=((ULONGLONG)fi.dwHighDateTime<<32)|fi.dwLowDateTime;
  ULONGLONG k=((ULONGLONG)fk.dwHighDateTime<<32)|fk.dwLowDateTime;
  ULONGLONG u=((ULONGLONG)fu.dwHighDateTime<<32)|fu.dwLowDateTime;
  if(pK){ULONGLONG tot=(k-pK)+(u-pU),idl=i-pI;
    if(tot)last=(int)(100-idl*100/tot);if(last<0)last=0;if(last>100)last=100;}
  pI=i;pK=k;pU=u;return last;
}
static void FormatUptime(WCHAR*out,size_t n){
  ULONGLONG sec=GetTickCount64()/1000;int h=(int)(sec/3600),m=(int)((sec%3600)/60);
  if(h>0)swprintf(out,n,L"%dh %02dm",h,m);else swprintf(out,n,L"%dm",m);
}
static int RemainingSeconds(void){int d=(int)(g_sessionEnd-GetTickCount());return d>0?d/1000:0;}
static int FocusScore(void){int s=100-g_distractions*12;return s<5?5:s;}

static void InitPaths(void){
  WCHAR dir[MAX_PATH];
  if(SHGetFolderPathW(NULL,CSIDL_APPDATA,NULL,0,dir)==S_OK){
    wcscat(dir,L"\\AMFocus");CreateDirectoryW(dir,NULL);
    swprintf(g_iniPath,MAX_PATH,L"%s\\settings.ini",dir);
    swprintf(g_histPath,MAX_PATH,L"%s\\history.txt",dir);
  }
  g_statSessions=GetPrivateProfileIntW(L"Stats",L"Sessions",0,g_iniPath);
  g_statMinutes=GetPrivateProfileIntW(L"Stats",L"FocusMinutes",0,g_iniPath);
  g_statDistract=GetPrivateProfileIntW(L"Stats",L"Distractions",0,g_iniPath);
}
static void SaveStats(void){WCHAR b[32];
  swprintf(b,32,L"%d",g_statSessions);WritePrivateProfileStringW(L"Stats",L"Sessions",b,g_iniPath);
  swprintf(b,32,L"%d",g_statMinutes);WritePrivateProfileStringW(L"Stats",L"FocusMinutes",b,g_iniPath);
  swprintf(b,32,L"%d",g_statDistract);WritePrivateProfileStringW(L"Stats",L"Distractions",b,g_iniPath);
}
static void LoadHistory(void){
  FILE*f=_wfopen(g_histPath,L"r, ccs=UTF-8");
  if(!f)return;
  WCHAR lines[64][256];int n=0;
  while(n<64&&fgetws(lines[n],256,f)){lines[n][wcscspn(lines[n],L"\r\n")]=0;if(lines[n][0])n++;}
  fclose(f);
  if(!n)return;
  g_history[0]=0;
  int start=n>9?n-9:0;
  for(int i=n-1;i>=start;i--){wcscat(g_history,lines[i]);wcscat(g_history,L"\n\n");}
}
static void AppendHistory(void){
  SYSTEMTIME st;GetLocalTime(&st);
  FILE*f=_wfopen(g_histPath,L"a, ccs=UTF-8");if(!f)return;
  fwprintf(f,L"%04d-%02d-%02d %02d:%02d | %s | %d min | %d distractions | score %d\n",
    st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,g_task,
    g_totalSeconds/60,g_distractions,FocusScore());
  fclose(f);LoadHistory();
}

static void ParseWeek(int out[7]){
  for(int i=0;i<7;i++)out[i]=0;
  FILE*f=_wfopen(g_histPath,L"r, ccs=UTF-8");if(!f)return;
  SYSTEMTIME now;GetLocalTime(&now);
  FILETIME nowFt;SystemTimeToFileTime(&now,&nowFt);
  ULARGE_INTEGER nowU;nowU.LowPart=nowFt.dwLowDateTime;nowU.HighPart=nowFt.dwHighDateTime;
  WCHAR line[512];
  while(fgetws(line,512,f)){
    int y,mo,d,h,mi,mins;
    if(swscanf(line,L"%d-%d-%d %d:%d",&y,&mo,&d,&h,&mi)!=5)continue;
    WCHAR*mp=wcsstr(line,L" | ");int found=0;
    // minutes: find " min"
    WCHAR*minp=wcsstr(line,L" min");
    if(minp){WCHAR*q=minp-1;while(q>line&&iswdigit(*q))q--;mins=_wtoi(q+1);found=1;}
    if(!found)continue;(void)mp;
    SYSTEMTIME st={0};st.wYear=y;st.wMonth=mo;st.wDay=d;st.wHour=h;st.wMinute=mi;
    FILETIME ft;if(!SystemTimeToFileTime(&st,&ft))continue;
    ULARGE_INTEGER u;u.LowPart=ft.dwLowDateTime;u.HighPart=ft.dwHighDateTime;
    long long diffDays=(long long)((nowU.QuadPart-u.QuadPart)/(24ULL*3600*10000000ULL));
    if(diffDays>=0&&diffDays<7)out[6-diffDays]+=mins;
  }
  fclose(f);
}
// ---- Installed apps scan ----
static WCHAR g_nextAppPath[MAX_PATH]=L"";
static void AddApp(const WCHAR*name,const WCHAR*exe){
  if(!name[0]||!exe[0]||g_appCount>=400)return;
  if(wcsstr(name,L"Uninstall")||wcsstr(name,L"uninstall"))return;
  for(int i=0;i<g_appCount;i++)if(_wcsicmp(g_apps[i].exe,exe)==0)return;
  wcsncpy(g_apps[g_appCount].name,name,127);
  wcsncpy(g_apps[g_appCount].exe,exe,127);
  wcsncpy(g_apps[g_appCount].path,g_nextAppPath,MAX_PATH-1);
  g_apps[g_appCount].check=NULL;g_apps[g_appCount].icon=NULL;
  g_apps[g_appCount].selected=FALSE;g_appCount++;
  g_nextAppPath[0]=0;
}
static BOOL ExeFromIcon(const WCHAR*icon,WCHAR*out,size_t n){
  WCHAR buf[MAX_PATH];wcsncpy(buf,icon,MAX_PATH-1);buf[MAX_PATH-1]=0;
  WCHAR*p=buf;if(*p==L'"')p++;
  WCHAR*dot=NULL,*q=p;
  while((q=wcsstr(q,L".exe"))!=NULL){dot=q;q+=4;}
  if(!dot){q=p;while((q=wcsstr(q,L".EXE"))!=NULL){dot=q;q+=4;}}
  if(!dot)return FALSE;
  dot[4]=0;
  WCHAR*base=wcsrchr(p,L'\\');base=base?base+1:p;
  if(!base[0])return FALSE;
  wcsncpy(out,base,n-1);out[n-1]=0;
  wcsncpy(g_nextAppPath,p,MAX_PATH-1);
  return TRUE;
}
static void ScanUninstall(HKEY root,REGSAM flags){
  HKEY key;
  if(RegOpenKeyExW(root,L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall",
      0,KEY_READ|flags,&key)!=ERROR_SUCCESS)return;
  WCHAR sub[256];DWORD idx=0,sz;
  while((sz=256),RegEnumKeyExW(key,idx++,sub,&sz,NULL,NULL,NULL,NULL)==ERROR_SUCCESS){
    HKEY sk;if(RegOpenKeyExW(key,sub,0,KEY_READ|flags,&sk)!=ERROR_SUCCESS)continue;
    WCHAR name[256]=L"",icon[MAX_PATH]=L"";DWORD t,s2;
    s2=sizeof(name);RegQueryValueExW(sk,L"DisplayName",NULL,&t,(BYTE*)name,&s2);
    s2=sizeof(icon);RegQueryValueExW(sk,L"DisplayIcon",NULL,&t,(BYTE*)icon,&s2);
    DWORD sys=0;s2=sizeof(sys);
    RegQueryValueExW(sk,L"SystemComponent",NULL,&t,(BYTE*)&sys,&s2);
    WCHAR exe[128];
    if(name[0]&&!sys&&icon[0]&&ExeFromIcon(icon,exe,128))AddApp(name,exe);
    RegCloseKey(sk);
  }
  RegCloseKey(key);
}
static int CmpApp(const void*a,const void*b){
  return _wcsicmp(((AppEntry*)a)->name,((AppEntry*)b)->name);
}
static void ScanInstalledApps(void){
  // Well-known apps first (nice names)
  static const WCHAR*known[][2]={
    {L"Microsoft PowerPoint",L"POWERPNT.EXE"},{L"Microsoft Word",L"WINWORD.EXE"},
    {L"Microsoft Excel",L"EXCEL.EXE"},{L"Microsoft Outlook",L"OUTLOOK.EXE"},
    {L"Google Chrome",L"chrome.exe"},{L"Microsoft Edge",L"msedge.exe"},
    {L"Visual Studio Code",L"Code.exe"},{L"Notepad",L"notepad.exe"},
    {L"File Explorer",L"explorer.exe"},{L"WhatsApp",L"WhatsApp.exe"},
    {L"Android Studio",L"studio64.exe"},{L"Paint",L"mspaint.exe"},
    {L"Calculator",L"CalculatorApp.exe"},{L"Microsoft Teams",L"ms-teams.exe"},
    {L"Zoom",L"Zoom.exe"},{L"Adobe Acrobat",L"Acrobat.exe"},
    {NULL,NULL}};
  for(int i=0;known[i][0];i++)AddApp(known[i][0],known[i][1]);
  ScanUninstall(HKEY_LOCAL_MACHINE,KEY_WOW64_64KEY);
  ScanUninstall(HKEY_LOCAL_MACHINE,KEY_WOW64_32KEY);
  ScanUninstall(HKEY_CURRENT_USER,0);
  qsort(g_apps,g_appCount,sizeof(AppEntry),CmpApp);
  for(int i=0;i<g_appCount;i++){
    if(!g_apps[i].path[0]){
      WCHAR sub[256];swprintf(sub,256,
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\%s",g_apps[i].exe);
      HKEY k;
      if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,sub,0,KEY_READ,&k)==ERROR_SUCCESS){
        DWORD sz=sizeof(g_apps[i].path);
        RegQueryValueExW(k,NULL,NULL,NULL,(BYTE*)g_apps[i].path,&sz);
        RegCloseKey(k);
      }
    }
    if(g_apps[i].path[0]){
      HICON large=NULL,small=NULL;
      if(ExtractIconExW(g_apps[i].path,0,&large,&small,1)>0){
        g_apps[i].icon=small?small:large;
        if(small&&large)DestroyIcon(large);
      }
    }
  }
}
static BOOL IsAllowedExe(const WCHAR*exe){
  for(int i=0;i<g_allowedCount;i++)if(_wcsicmp(exe,g_allowedExes[i])==0)return TRUE;
  return FALSE;
}
static BOOL IsBrowserExe(const WCHAR*exe){
  static const WCHAR*b[]={L"chrome.exe",L"msedge.exe",L"firefox.exe",
    L"brave.exe",L"opera.exe",L"vivaldi.exe",L"arc.exe",NULL};
  for(int i=0;b[i];i++)if(_wcsicmp(exe,b[i])==0)return TRUE;
  return FALSE;
}
static BOOL BrowserSelected(void){
  for(int i=0;i<g_appCount;i++)
    if(g_apps[i].selected&&IsBrowserExe(g_apps[i].exe))return TRUE;
  return FALSE;
}
static void ProcessBaseName(DWORD pid,WCHAR*out,size_t n){
  out[0]=0;HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  if(!h)return;WCHAR path[MAX_PATH];DWORD sz=MAX_PATH;
  if(QueryFullProcessImageNameW(h,0,path,&sz)){
    const WCHAR*b=wcsrchr(path,L'\\');wcsncpy(out,b?b+1:path,n-1);out[n-1]=0;
  }
  CloseHandle(h);
}
static BOOL IsSystemShell(const WCHAR*exe,HWND fg){
  static const WCHAR*sys[]={L"SearchHost.exe",L"StartMenuExperienceHost.exe",
    L"ShellExperienceHost.exe",L"TextInputHost.exe",L"LockApp.exe",
    L"ApplicationFrameHost.exe",NULL};
  for(int i=0;sys[i];i++)if(_wcsicmp(exe,sys[i])==0)return TRUE;
  if(_wcsicmp(exe,L"explorer.exe")==0&&fg&&!IsAllowedExe(exe)){
    WCHAR cls[128];GetClassNameW(fg,cls,128);
    if(!_wcsicmp(cls,L"Progman")||!_wcsicmp(cls,L"WorkerW")||
       !_wcsicmp(cls,L"Shell_TrayWnd")||!_wcsicmp(cls,L"NotifyIconOverflowWindow"))
      return TRUE;
  }
  return FALSE;
}
static void SetStartup(BOOL on){
  HKEY key;
  if(RegOpenKeyExW(HKEY_CURRENT_USER,
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
    0,KEY_SET_VALUE,&key)!=ERROR_SUCCESS)return;
  if(on){WCHAR path[MAX_PATH],val[MAX_PATH+4];
    GetModuleFileNameW(NULL,path,MAX_PATH);
    swprintf(val,MAX_PATH+4,L"\"%s\"",path);
    RegSetValueExW(key,L"AMFocus",0,REG_SZ,(const BYTE*)val,
      (DWORD)((wcslen(val)+1)*sizeof(WCHAR)));
  }else RegDeleteValueW(key,L"AMFocus");
  RegCloseKey(key);
}
static BOOL StartupEnabled(void){
  HKEY key;BOOL f=FALSE;
  if(RegOpenKeyExW(HKEY_CURRENT_USER,
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
    0,KEY_QUERY_VALUE,&key)==ERROR_SUCCESS){
    f=RegQueryValueExW(key,L"AMFocus",NULL,NULL,NULL,NULL)==ERROR_SUCCESS;
    RegCloseKey(key);
  }
  return f;
}
static void CreateShortcuts(void){
  CoInitialize(NULL);
  WCHAR exePath[MAX_PATH];GetModuleFileNameW(NULL,exePath,MAX_PATH);
  WCHAR exeDir[MAX_PATH];wcsncpy(exeDir,exePath,MAX_PATH-1);
  WCHAR*slash=wcsrchr(exeDir,L'\\');if(slash)*slash=0;
  const GUID CLSID_ShellLink={0x00021401,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
  const GUID IID_IShellLinkW={0x000214F9,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
  const GUID IID_IPersistFile={0x0000010B,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
  int folders[2]={CSIDL_DESKTOPDIRECTORY,CSIDL_PROGRAMS};
  for(int i=0;i<2;i++){
    WCHAR dir[MAX_PATH];
    if(SHGetFolderPathW(NULL,folders[i],NULL,0,dir)!=S_OK)continue;
    IShellLinkW*link=NULL;
    if(CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,
        &IID_IShellLinkW,(void**)&link)!=S_OK||!link)continue;
    link->lpVtbl->SetPath(link,exePath);
    link->lpVtbl->SetWorkingDirectory(link,exeDir);
    link->lpVtbl->SetDescription(link,L"AM FOCUS - by Abdullah Mahmood");
    link->lpVtbl->SetIconLocation(link,exePath,0);
    IPersistFile*pf=NULL;
    if(link->lpVtbl->QueryInterface(link,&IID_IPersistFile,(void**)&pf)==S_OK&&pf){
      WCHAR lnk[MAX_PATH];swprintf(lnk,MAX_PATH,L"%s\\AM FOCUS.lnk",dir);
      pf->lpVtbl->Save(pf,lnk,TRUE);
      pf->lpVtbl->Release(pf);
    }
    link->lpVtbl->Release(link);
  }
  CoUninitialize();
}
static HWND g_foundWnd;
static BOOL CALLBACK FindAllowedProc(HWND hwnd,LPARAM lp){(void)lp;
  if(!IsWindowVisible(hwnd)||GetWindowTextLengthW(hwnd)==0)return TRUE;
  DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);
  WCHAR exe[128];ProcessBaseName(pid,exe,128);
  if(IsAllowedExe(exe)){g_foundWnd=hwnd;return FALSE;}
  return TRUE;
}
static void BringAllowedToFront(void){
  g_foundWnd=NULL;EnumWindows(FindAllowedProc,0);
  if(g_foundWnd){
    if(IsIconic(g_foundWnd))ShowWindow(g_foundWnd,SW_RESTORE);
    DWORD fgT=GetWindowThreadProcessId(GetForegroundWindow(),NULL);
    DWORD myT=GetCurrentThreadId();
    if(fgT!=myT)AttachThreadInput(myT,fgT,TRUE);
    SetForegroundWindow(g_foundWnd);BringWindowToTop(g_foundWnd);
    if(fgT!=myT)AttachThreadInput(myT,fgT,FALSE);
  }else if(g_allowedCount>0){
    ShellExecuteW(NULL,L"open",g_allowedExes[0],NULL,NULL,SW_SHOWNORMAL);
  }
  g_graceUntil=GetTickCount()+4000;
}

// ---- Overlay ----
static const WCHAR *SHERS[]={
  L"محنت کی راہوں میں جو چلتا ہے تنہا\nمنزل بھی اسی کو گلے لگاتی ہے",
  L"وقت گزر جائے تو لوٹ کر نہیں آتا\nجو آج سنبھل جائے، وہی کل سنورتا ہے",
  L"بھٹکنے سے ملتی نہیں منزل کبھی\nجو خود کو سنبھالے، وہی کامیاب ہوتا ہے",
  L"تھک کر بیٹھ جانا منزل نہیں ہوتی\nحوصلہ رکھ، تیری محنت رنگ لائے گی",
  L"ماں باپ کی دعائیں تیرے ساتھ ہیں\nمحنت کر، تیرا کل تیرا انتظار کر رہا ہے",
};
static void ShowOverlay(BOOL show){
  if(show==g_overlayOn)return;g_overlayOn=show;
  if(show){
    CaptureScreenBlur();
    g_distractions++;g_statDistract++;SaveStats();
    MessageBeep(MB_ICONEXCLAMATION);
    int x=GetSystemMetrics(SM_XVIRTUALSCREEN),y=GetSystemMetrics(SM_YVIRTUALSCREEN);
    int w=GetSystemMetrics(SM_CXVIRTUALSCREEN),h=GetSystemMetrics(SM_CYVIRTUALSCREEN);
    SetWindowPos(g_overlay,HWND_TOPMOST,x,y,w,h,SWP_SHOWWINDOW|SWP_NOACTIVATE);
    MoveWindow(hReturnBtn,w/2-560,h/2+228,1120,64,TRUE);
    SetTimer(g_overlay,2,50,NULL);
  }else{KillTimer(g_overlay,2);ShowWindow(g_overlay,SW_HIDE);}
}
static LRESULT CALLBACK OverlayProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
  case WM_TIMER:g_anim++;InvalidateRect(hwnd,NULL,FALSE);return 0;
  case WM_COMMAND:
    if(LOWORD(wp)==ID_RETURN){ShowOverlay(FALSE);BringAllowedToFront();}
    return 0;
  case WM_DRAWITEM:{
    DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lp;
    RoundC(d->hDC,d->rcItem,18,COL_ACCENT,COL_ACCENT);
    WCHAR t[128];GetWindowTextW(d->hwndItem,t,128);
    TextAt(d->hDC,t,d->rcItem,fBtn,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    return TRUE;}
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{
    DBuf db;HDC dc=DBufBegin(hwnd,&db);
    RECT r=db.r;int W=r.right,H=r.bottom;
    DrawBlurred(dc,W,H);
    RECT panel={W/2-760,H/2-330,W/2+760,H/2+330};
    if(panel.left<180)panel.left=180;if(panel.right>W-40)panel.right=W-40;
    RoundC(dc,panel,32,RGB(255,255,255),RGB(226,232,244));
    int shake=(g_anim%6<3)?5:-5;
    // header: logo + blocked pill
    DrawPng(dc,g_logoImg,panel.left+36,panel.top+26,64,64);
    RECT brand2={panel.left+112,panel.top+30,panel.left+420,panel.top+72};
    TextAt(dc,L"AM FOCUS",brand2,fBig,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT tag2={panel.left+112,panel.top+70,panel.left+460,panel.top+96};
    TextAt(dc,L"STAY DISCIPLINED - STAY PRODUCTIVE",tag2,fSmall,COL_MUTED,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT pill={panel.right-360,panel.top+34,panel.right-36,panel.top+82};
    RoundC(dc,pill,24,RGB(253,232,234),RGB(248,180,190));
    TextAt(dc,L"\u25CF  DISTRACTION BLOCKED",pill,fBody,COL_DANGER,
      DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    int mh=300,mw=240;
    DrawPng(dc,g_mascotImg,panel.right-mw-30+shake,panel.top+96,mw,mh);
    RECT t1={panel.left+40+shake,panel.top+118,panel.right-260,panel.top+196};
    TextAt(dc,L"STOP! Back to your mission",t1,fHuge,COL_TEXT,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    WCHAR line[320];
    swprintf(line,320,L"%s is not allowed during your focus session",g_currentApp);
    RECT t3={panel.left+42,panel.top+200,panel.right-280,panel.top+240};
    TextAt(dc,line,t3,fBody,COL_MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT sherCard={panel.left+40,panel.top+258,panel.right-40,panel.top+412};
    RoundC(dc,sherCard,20,RGB(240,248,244),RGB(190,225,205));
    RECT sher={sherCard.left+30,sherCard.top+10,sherCard.right-30,sherCard.bottom-10};
    TextAt(dc,SHERS[(g_distractions-1<0?0:g_distractions-1)%5],sher,fSher,RGB(11,27,58),
      DT_CENTER|DT_VCENTER|DT_WORDBREAK|DT_RTLREADING);
    int rem=RemainingSeconds();
    RECT timer={panel.left+40,panel.top+428,panel.left+430,panel.top+500};
    RoundC(dc,timer,16,RGB(11,27,58),RGB(11,27,58));
    swprintf(line,320,L"%02d:%02d remaining",rem/60,rem%60);
    TextAt(dc,line,timer,fBig,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    RECT mission={panel.left+454,panel.top+428,panel.right-40,panel.top+500};
    RoundC(dc,mission,16,RGB(241,245,252),RGB(215,227,245));
    swprintf(line,320,L"CURRENT MISSION:  %s",g_task);
    RECT mt2={mission.left+24,mission.top,mission.right-24,mission.bottom};
    TextAt(dc,line,mt2,fBody,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT foot={panel.left+40,panel.bottom-44,panel.right-40,panel.bottom-12};
    TextAt(dc,L"Protected by AM FOCUS   |   Publisher: Abdullah Mahmood",
      foot,fSmall,COL_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    DBufEnd(hwnd,&db);return 0;}
  case WM_CLOSE:return 0;
  }
  return DefWindowProcW(hwnd,msg,wp,lp);
}

// ---- Widget ----
static LRESULT CALLBACK WidgetProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
  case WM_NCHITTEST:{LRESULT h=DefWindowProcW(hwnd,msg,wp,lp);
    return h==HTCLIENT?HTCAPTION:h;}
  case WM_TIMER:{
    if(!g_session)return 0;
    if((int)(g_sessionEnd-GetTickCount())<=0){
      g_session=FALSE;g_statSessions++;g_statMinutes+=g_totalSeconds/60;
      SaveStats();AppendHistory();
      ShowOverlay(FALSE);ShowWindow(g_widget,SW_HIDE);KillTimer(hwnd,1);
      wcsncpy(g_setupMsg,L"Session complete. Great work! Set your next mission.",255);
      ShowWindow(g_setup,SW_SHOW);SetForegroundWindow(g_setup);
      InvalidateRect(g_setup,NULL,TRUE);return 0;
    }
    HWND fg=GetForegroundWindow();DWORD pid=0;
    if(fg)GetWindowThreadProcessId(fg,&pid);
    WCHAR exe[128]=L"";if(pid)ProcessBaseName(pid,exe,128);
    if(exe[0])wcsncpy(g_currentApp,exe,127);
    BOOL ok=TRUE;
    if(pid&&pid!=GetCurrentProcessId()&&exe[0]){
      if(!IsAllowedExe(exe)&&!IsSystemShell(exe,fg))ok=FALSE;
      if(ok&&g_website[0]&&IsBrowserExe(exe)){
        WCHAR title[512],lt[512];
        GetWindowTextW(fg,title,512);
        wcsncpy(lt,title,511);lt[511]=0;
        for(WCHAR*q=lt;*q;q++)*q=towlower(*q);
        WCHAR list[512];wcsncpy(list,g_website,511);list[511]=0;
        BOOL match=FALSE;
        WCHAR*ctx=NULL;WCHAR*tok=wcstok(list,L",;",&ctx);
        while(tok){
          while(*tok==L' ')tok++;
          WCHAR lw[128];wcsncpy(lw,tok,127);lw[127]=0;
          int len=wcslen(lw);while(len>0&&lw[len-1]==L' ')lw[--len]=0;
          for(WCHAR*q=lw;*q;q++)*q=towlower(*q);
          if(lw[0]&&wcsstr(lt,lw))match=TRUE;
          tok=wcstok(NULL,L",;",&ctx);
        }
        if(!match)ok=FALSE;
      }
    }
    if((int)(g_graceUntil-GetTickCount())>0)ok=TRUE;
    ShowOverlay(!ok);
    InvalidateRect(hwnd,NULL,FALSE);return 0;}
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{
    DBuf db;HDC dc=DBufBegin(hwnd,&db);
    RECT r=db.r;
    FillC(dc,r,COL_BG);
    RoundC(dc,r,22,COL_CARD,RGB(212,222,238));
    DrawPng(dc,g_logoImg,12,8,44,44);
    int rem=RemainingSeconds();WCHAR buf[256];
    RECT row={64,12,r.right-120,40};
    TextAt(dc,L"AM FOCUS",row,fLabel,COL_GOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    swprintf(buf,256,L"%02d:%02d",rem/60,rem%60);
    RECT clock={r.right-118,8,r.right-16,44};
    TextAt(dc,buf,clock,fBig,COL_TEXT,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    RECT bar={18,56,r.right-18,66};
    RoundC(dc,bar,8,COL_FIELD,COL_FIELD);
    int total=g_totalSeconds>0?g_totalSeconds:1;
    int doneW=(bar.right-bar.left)*(total-rem)/total;
    if(doneW>4){RECT f={bar.left,bar.top,bar.left+doneW,bar.bottom};
      RoundC(dc,f,8,COL_ACCENT,COL_ACCENT);}
    swprintf(buf,256,L"Mission: %s",g_task);
    RECT r1={18,72,r.right-18,98};
    TextAt(dc,buf,r1,fBody,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    WCHAR up[64];FormatUptime(up,64);
    swprintf(buf,256,L"Uptime: %s   CPU: %d%%   RAM: %d%%",up,CpuPercent(),RamPercent());
    RECT r2={18,100,r.right-18,124};
    TextAt(dc,buf,r2,fSmall,COL_MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    swprintf(buf,256,L"Score: %d/100   Distractions: %d",FocusScore(),g_distractions);
    RECT r3={18,124,r.right-18,148};
    TextAt(dc,buf,r3,fSmall,COL_GOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    swprintf(buf,256,L"Now: %s",g_currentApp);
    RECT r4={18,148,r.right-18,174};
    TextAt(dc,buf,r4,fSmall,COL_MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    DBufEnd(hwnd,&db);return 0;}
  case WM_CLOSE:return 0;
  }
  return DefWindowProcW(hwnd,msg,wp,lp);
}

// ---- Apps checkbox panel ----
static int SelectedCount(void){int n=0;
  for(int i=0;i<g_appCount;i++)
    if(g_apps[i].selected)n++;
  return n;
}
static void LayoutApps(void){
  if(!g_appsBox)return;
  RECT r;GetClientRect(g_appsBox,&r);
  WCHAR filter[128]=L"";if(hSearch)GetWindowTextW(hSearch,filter,128);
  WCHAR lf[128];wcsncpy(lf,filter,127);lf[127]=0;
  for(WCHAR*q=lf;*q;q++)*q=towlower(*q);
  int colW=(r.right-36)/2,rowH=46,visible=0;
  HDWP hdwp=BeginDeferWindowPos(g_appCount>0?g_appCount:1);
  for(int i=0;i<g_appCount;i++){
    if(!g_apps[i].check)continue;
    WCHAR ln[128];wcsncpy(ln,g_apps[i].name,127);ln[127]=0;
    for(WCHAR*q=ln;*q;q++)*q=towlower(*q);
    BOOL show=!lf[0]||wcsstr(ln,lf)!=NULL;
    if(show){
      int col=visible%2,row=visible/2;
      if(hdwp)hdwp=DeferWindowPos(hdwp,g_apps[i].check,NULL,
        14+col*colW,6+row*rowH-g_scrollPos,colW-8,42,
        SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
      visible++;
    }else if(hdwp)hdwp=DeferWindowPos(hdwp,g_apps[i].check,NULL,0,0,0,0,
        SWP_NOZORDER|SWP_NOACTIVATE|SWP_HIDEWINDOW|SWP_NOMOVE|SWP_NOSIZE);
  }
  if(hdwp)EndDeferWindowPos(hdwp);
  int contentH=((visible+1)/2)*rowH+16;
  SCROLLINFO si={sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS,0,contentH,(UINT)r.bottom,g_scrollPos,0};
  SetScrollInfo(g_appsBox,SB_VERT,&si,TRUE);
  InvalidateRect(g_appsBox,NULL,FALSE);
  if(g_setup)InvalidateRect(g_setup,NULL,FALSE);
}
static LRESULT CALLBACK AppsBoxProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
  case WM_COMMAND:{
    int id=LOWORD(wp);
    if(HIWORD(wp)==BN_CLICKED&&id>=1000&&id<1000+g_appCount){
      g_apps[id-1000].selected=!g_apps[id-1000].selected;
      InvalidateRect(g_apps[id-1000].check,NULL,TRUE);
      if(g_setup)InvalidateRect(g_setup,NULL,FALSE);
    }
    return 0;}
  case WM_DRAWITEM:{
    DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lp;
    int idx=GetDlgCtrlID(d->hwndItem)-1000;
    if(idx<0||idx>=g_appCount)return TRUE;
    AppEntry*a=&g_apps[idx];
    FillC(d->hDC,d->rcItem,RGB(255,255,255));
    if(a->selected){
      RECT hl={d->rcItem.left+4,d->rcItem.top+2,d->rcItem.right-4,d->rcItem.bottom-2};
      RoundC(d->hDC,hl,10,RGB(219,234,254),RGB(219,234,254));
    }
    RECT box={d->rcItem.right-36,d->rcItem.top+9,d->rcItem.right-12,d->rcItem.top+33};
    RoundC(d->hDC,box,6,a->selected?RGB(8,102,233):RGB(255,255,255),
      a->selected?RGB(8,102,233):RGB(160,175,200));
    if(a->selected)
      TextAt(d->hDC,L"\u2713",box,fBody,RGB(255,255,255),
        DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if(a->icon)
      DrawIconEx(d->hDC,d->rcItem.left+14,d->rcItem.top+7,a->icon,28,28,0,NULL,DI_NORMAL);
    else{
      RECT cir={d->rcItem.left+14,d->rcItem.top+7,d->rcItem.left+42,d->rcItem.top+35};
      HBRUSH cb=CreateSolidBrush(RGB(16,201,129));HPEN cp=CreatePen(PS_SOLID,1,RGB(16,201,129));
      HGDIOBJ ob=SelectObject(d->hDC,cb),op=SelectObject(d->hDC,cp);
      Ellipse(d->hDC,cir.left,cir.top,cir.right,cir.bottom);
      SelectObject(d->hDC,ob);SelectObject(d->hDC,op);DeleteObject(cb);DeleteObject(cp);
      WCHAR first[2]={a->name[0],0};
      TextAt(d->hDC,first,cir,fBody,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    RECT tr={d->rcItem.left+54,d->rcItem.top,d->rcItem.right-44,d->rcItem.bottom};
    TextAt(d->hDC,a->name,tr,fBody,COL_TEXT,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    return TRUE;}
  case WM_CTLCOLORSTATIC:{
    HDC dc=(HDC)wp;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,COL_TEXT);
    static HBRUSH white=NULL,sel=NULL;
    if(!white){white=CreateSolidBrush(RGB(255,255,255));
      sel=CreateSolidBrush(RGB(219,234,254));}
    return (LRESULT)(SendMessageW((HWND)lp,BM_GETCHECK,0,0)==BST_CHECKED?sel:white);}
  case WM_VSCROLL:{
    RECT r;GetClientRect(hwnd,&r);
    int old=g_scrollPos;
    switch(LOWORD(wp)){
      case SB_LINEUP:g_scrollPos-=34;break;
      case SB_LINEDOWN:g_scrollPos+=34;break;
      case SB_PAGEUP:g_scrollPos-=r.bottom;break;
      case SB_PAGEDOWN:g_scrollPos+=r.bottom;break;
      case SB_THUMBTRACK:g_scrollPos=HIWORD(wp);break;
    }
    if(g_scrollPos<0)g_scrollPos=0;
    if(g_scrollPos!=old)LayoutApps();
    return 0;}
  case WM_MOUSEWHEEL:{
    int delta=GET_WHEEL_DELTA_WPARAM(wp);
    g_scrollPos-=delta/4;if(g_scrollPos<0)g_scrollPos=0;
    LayoutApps();return 0;}
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{
    DBuf db;HDC dc=DBufBegin(hwnd,&db);
    FillC(dc,db.r,RGB(255,255,255));
    RECT div={db.r.right/2-1,10,db.r.right/2,db.r.bottom-10};
    FillC(dc,div,RGB(215,227,245));
    DBufEnd(hwnd,&db);return 0;}
  }
  return DefWindowProcW(hwnd,msg,wp,lp);
}

// ---- Setup (fullscreen) ----
#define SIDE_W 400
static void ApplyTheme(HWND hwnd){
  // Recreate brushes for light/dark
  if(brBg)DeleteObject(brBg);if(brField)DeleteObject(brField);
  brBg=CreateSolidBrush(g_dark?RGB(13,20,38):COL_BG);
  brField=CreateSolidBrush(g_dark?RGB(24,34,58):COL_FIELD);
  InvalidateRect(hwnd,NULL,TRUE);
}
static void UpdateNavPage(HWND hwnd){
  BOOL form=(g_nav==0||g_nav==1);
  HWND formCtrls[]={hTask,hMinutes,hWebsite,hSearch,g_appsBox,hStartup,
    hStartBtn,hSelectAll,hDeselectAll,hPreset[0],hPreset[1],hPreset[2],hPreset[3],hPreset[4]};
  for(int i=0;i<14;i++)if(formCtrls[i])ShowWindow(formCtrls[i],form?SW_SHOW:SW_HIDE);
  BOOL settings=g_nav==3;
  if(hThemeBtn)ShowWindow(hThemeBtn,settings?SW_SHOW:SW_HIDE);
  if(hResetBtn)ShowWindow(hResetBtn,settings?SW_SHOW:SW_HIDE);
  if(hFolderBtn)ShowWindow(hFolderBtn,settings?SW_SHOW:SW_HIDE);
  for(int i=0;i<5;i++)if(hNav[i])InvalidateRect(hNav[i],NULL,TRUE);
  InvalidateRect(hwnd,NULL,FALSE);
}
static void LayoutSetup(HWND hwnd){
  RECT r;GetClientRect(hwnd,&r);int W=r.right,H=r.bottom;
  int x=SIDE_W+56,w=W-x-56;if(w>1050)w=1050;
  MoveWindow(hFreeBtn,W-216-156,28,160,44,TRUE);
  for(int i=0;i<5;i++)if(hNav[i])MoveWindow(hNav[i],18,262+i*54,SIDE_W-36,46,TRUE);
  {int x2=SIDE_W+56;
   if(hThemeBtn)MoveWindow(hThemeBtn,x2,240,420,54,TRUE);
   if(hResetBtn)MoveWindow(hResetBtn,x2,316,420,54,TRUE);
   if(hFolderBtn)MoveWindow(hFolderBtn,x2,392,420,54,TRUE);}
  MoveWindow(hWinMin,W-156,0,52,40,TRUE);
  MoveWindow(hWinMax,W-104,0,52,40,TRUE);
  MoveWindow(hWinClose,W-52,0,52,40,TRUE);
  MoveWindow(hTask,x,168,w,54,TRUE);
  MoveWindow(hMinutes,x,282,110,48,TRUE);
  for(int i=0;i<5;i++)MoveWindow(hPreset[i],x+130+i*116,282,104,48,TRUE);
  MoveWindow(hWebsite,x,392,w,48,TRUE);
  MoveWindow(hSearch,x,502,w-356,44,TRUE);
  MoveWindow(hSelectAll,x+w-344,502,164,44,TRUE);
  MoveWindow(hDeselectAll,x+w-168,502,168,44,TRUE);
  int appsH=H-502-44-150;if(appsH<120)appsH=120;
  MoveWindow(g_appsBox,x,556,w,appsH,TRUE);
  MoveWindow(hStartup,x,H-142,w,48,TRUE);
  MoveWindow(hStartBtn,x,H-92,w,62,TRUE);
  LayoutApps();
}
static void StartSession(void){
  GetWindowTextW(hTask,g_task,256);
  if(!g_task[0])wcsncpy(g_task,L"Focus session",255);
  GetWindowTextW(hWebsite,g_website,128);
  g_allowedCount=0;g_firstAllowedName[0]=0;
  WCHAR saved[2048]=L"";
  for(int i=0;i<g_appCount&&g_allowedCount<64;i++){
    if(g_apps[i].selected){
      wcsncpy(g_allowedExes[g_allowedCount],g_apps[i].exe,127);
      if(!g_firstAllowedName[0])wcsncpy(g_firstAllowedName,g_apps[i].name,127);
      wcscat(saved,g_apps[i].exe);wcscat(saved,L",");
      g_allowedCount++;
    }
  }
  if(g_allowedCount==0){
    MessageBoxW(g_setup,L"Please select at least one allowed app.",
      L"AM FOCUS",MB_OK|MB_ICONINFORMATION);
    return;
  }
  WCHAR mins[16];GetWindowTextW(hMinutes,mins,16);
  int m=_wtoi(mins);if(m<1)m=10;if(m>600)m=600;
  g_totalSeconds=m*60;g_distractions=0;
  SetStartup(g_startupOn);
  WritePrivateProfileStringW(L"Settings",L"Task",g_task,g_iniPath);
  WritePrivateProfileStringW(L"Settings",L"Website",g_website,g_iniPath);
  WritePrivateProfileStringW(L"Settings",L"Minutes",mins,g_iniPath);
  WritePrivateProfileStringW(L"Settings",L"AllowedApps",saved,g_iniPath);
  g_session=TRUE;
  g_sessionEnd=GetTickCount()+(DWORD)g_totalSeconds*1000;
  g_graceUntil=GetTickCount()+8000;
  wcsncpy(g_currentApp,L"-",127);
  ShowWindow(g_setup,SW_HIDE);
  RECT wa;SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);
  SetWindowPos(g_widget,HWND_TOPMOST,wa.right-356,wa.top+16,340,186,
    SWP_SHOWWINDOW|SWP_NOACTIVATE);
  HRGN rgn=CreateRoundRectRgn(0,0,341,187,22,22);
  SetWindowRgn(g_widget,rgn,TRUE);
  SetTimer(g_widget,1,500,NULL);
  BringAllowedToFront();
  g_graceUntil=GetTickCount()+8000;
}
static LRESULT CALLBACK SetupProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
  switch(msg){
  case WM_SIZE:LayoutSetup(hwnd);return 0;
  case WM_COMMAND:{
    int id=LOWORD(wp);
    if(id>=ID_NAV&&id<ID_NAV+5){g_nav=id-ID_NAV;UpdateNavPage(hwnd);}
    else if(id==ID_THEME){g_dark=!g_dark;ApplyTheme(hwnd);}
    else if(id==ID_RESET){
      g_statSessions=g_statMinutes=g_statDistract=0;SaveStats();
      DeleteFileW(g_histPath);wcsncpy(g_history,L"No sessions yet. Your history will appear here.",4095);
      InvalidateRect(hwnd,NULL,FALSE);
    }
    else if(id==ID_FOLDER){
      WCHAR dir[MAX_PATH];wcsncpy(dir,g_iniPath,MAX_PATH-1);
      WCHAR*sl=wcsrchr(dir,L'\\');if(sl)*sl=0;
      ShellExecuteW(NULL,L"open",dir,NULL,NULL,SW_SHOWNORMAL);
    }
    else if(id==ID_WINMIN)ShowWindow(hwnd,SW_MINIMIZE);
    else if(id==ID_WINMAX){
      if(g_maximized){
        int sw2=GetSystemMetrics(SM_CXSCREEN),sh2=GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(hwnd,NULL,(sw2-1320)/2,(sh2-840)/2,1320,840,SWP_NOZORDER);
        g_maximized=FALSE;
      }else{
        RECT wa;SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);
        SetWindowPos(hwnd,NULL,wa.left,wa.top,wa.right-wa.left,
          wa.bottom-wa.top,SWP_NOZORDER);
        g_maximized=TRUE;
      }
      InvalidateRect(hwnd,NULL,FALSE);
    }
    else if(id==ID_WINCLOSE){
      SetStartup(g_startupOn);
      PostQuitMessage(0);
    }
    else if(id==ID_SELECTALL||id==ID_DESELECTALL){
      for(int i=0;i<g_appCount;i++){
        g_apps[i].selected=(id==ID_SELECTALL);
        if(g_apps[i].check)InvalidateRect(g_apps[i].check,NULL,TRUE);
      }
      InvalidateRect(hwnd,NULL,FALSE);
    }
    else if(id==ID_STARTUP){g_startupOn=!g_startupOn;InvalidateRect(hStartup,NULL,TRUE);}
    else if(id==ID_START)StartSession();
    else if(id==ID_FREE){
      SetStartup(g_startupOn);
      PostQuitMessage(0);
    }else if(id>=ID_PRESET&&id<ID_PRESET+5){
      static const WCHAR*vals[]={L"1",L"10",L"25",L"45",L"60"};
      SetWindowTextW(hMinutes,vals[id-ID_PRESET]);
    }else if(id==ID_MINUTES&&HIWORD(wp)==EN_CHANGE){
      for(int i=0;i<5;i++)InvalidateRect(hPreset[i],NULL,TRUE);
    }else if(id==ID_SEARCH&&HIWORD(wp)==EN_CHANGE){
      g_scrollPos=0;LayoutApps();
    }
    return 0;}
  case WM_CTLCOLORSTATIC:{
    HDC dc=(HDC)wp;SetBkMode(dc,TRANSPARENT);SetTextColor(dc,COL_TEXT);
    return (LRESULT)brBg;}
  case WM_CTLCOLOREDIT:{
    HDC dc=(HDC)wp;SetBkColor(dc,COL_FIELD);SetTextColor(dc,COL_TEXT);
    return (LRESULT)brField;}
  case WM_DRAWITEM:{
    DRAWITEMSTRUCT*d=(DRAWITEMSTRUCT*)lp;
    int id=GetDlgCtrlID(d->hwndItem);
    if(id>=ID_NAV&&id<ID_NAV+5){
      BOOL active=(id-ID_NAV)==g_nav;
      FillC(d->hDC,d->rcItem,RGB(10,32,70));
      if(active)RoundC(d->hDC,d->rcItem,12,RGB(8,102,233),RGB(8,102,233));
      WCHAR t[64];GetWindowTextW(d->hwndItem,t,64);
      RECT tr={d->rcItem.left+26,d->rcItem.top,d->rcItem.right,d->rcItem.bottom};
      TextAt(d->hDC,t,tr,active?fBtn:fBody,
        active?RGB(255,255,255):RGB(200,214,238),DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      return TRUE;
    }
    if(id==ID_THEME||id==ID_RESET||id==ID_FOLDER){
      RoundC(d->hDC,d->rcItem,14,RGB(255,255,255),RGB(205,216,235));
      WCHAR t[96];GetWindowTextW(d->hwndItem,t,96);
      TextAt(d->hDC,t,d->rcItem,fBody,COL_TEXT,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
      return TRUE;
    }
    if(id==ID_STARTUP){
      RoundC(d->hDC,d->rcItem,16,RGB(241,245,252),RGB(215,227,245));
      // Windows logo squares
      for(int i=0;i<4;i++){
        RECT sq={d->rcItem.left+18+(i%2)*17,d->rcItem.top+8+(i/2)*17,
                 d->rcItem.left+33+(i%2)*17,d->rcItem.top+23+(i/2)*17};
        FillC(d->hDC,sq,RGB(10,38,84));
      }
      RECT pill={d->rcItem.right-76,d->rcItem.top+9,d->rcItem.right-18,d->rcItem.top+39};
      RoundC(d->hDC,pill,30,g_startupOn?RGB(8,102,233):RGB(203,213,225),
        g_startupOn?RGB(8,102,233):RGB(203,213,225));
      int kx=g_startupOn?pill.right-28:pill.left+4;
      HBRUSH kb=CreateSolidBrush(RGB(255,255,255));
      HPEN kp=CreatePen(PS_SOLID,1,RGB(255,255,255));
      HGDIOBJ ob=SelectObject(d->hDC,kb),op=SelectObject(d->hDC,kp);
      Ellipse(d->hDC,kx,pill.top+3,kx+24,pill.bottom-3);
      SelectObject(d->hDC,ob);SelectObject(d->hDC,op);
      DeleteObject(kb);DeleteObject(kp);
      WCHAR t[128];GetWindowTextW(d->hwndItem,t,128);
      RECT tr={d->rcItem.left+64,d->rcItem.top-4,d->rcItem.right,d->rcItem.top+24};
      TextAt(d->hDC,t,tr,fLabel,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      RECT dr={d->rcItem.left+64,d->rcItem.top+22,d->rcItem.right,d->rcItem.bottom+8};
      TextAt(d->hDC,L"AM FOCUS will run automatically in the background.",
        dr,fSmall,COL_MUTED,DT_LEFT|DT_TOP|DT_SINGLELINE);
      return TRUE;
    }
    if(id>=ID_WINMIN&&id<=ID_WINCLOSE){
      FillC(d->hDC,d->rcItem,id==ID_WINCLOSE?RGB(253,232,234):RGB(244,246,251));
      WCHAR t[8];GetWindowTextW(d->hwndItem,t,8);
      TextAt(d->hDC,t,d->rcItem,fBody,id==ID_WINCLOSE?COL_DANGER:COL_TEXT,
        DT_CENTER|DT_VCENTER|DT_SINGLELINE);
      return TRUE;
    }
    BOOL primary=id==ID_START,preset=id>=ID_PRESET&&id<ID_PRESET+5;
    BOOL presetSel=FALSE;
    if(preset&&hMinutes){static const WCHAR*vals[]={L"1",L"10",L"25",L"45",L"60"};
      WCHAR cur[16];GetWindowTextW(hMinutes,cur,16);
      presetSel=_wcsicmp(cur,vals[id-ID_PRESET])==0;}
    if(id==ID_FREE){
      RoundC(d->hDC,d->rcItem,40,RGB(255,255,255),RGB(205,216,235));
      HBRUSH gb=CreateSolidBrush(COL_ACCENT);HPEN gp=CreatePen(PS_SOLID,1,COL_ACCENT);
      HGDIOBJ ob=SelectObject(d->hDC,gb),op=SelectObject(d->hDC,gp);
      Ellipse(d->hDC,d->rcItem.left+18,d->rcItem.top+16,d->rcItem.left+32,d->rcItem.top+30);
      SelectObject(d->hDC,ob);SelectObject(d->hDC,op);DeleteObject(gb);DeleteObject(gp);
      WCHAR t[64];GetWindowTextW(d->hwndItem,t,64);
      RECT tr={d->rcItem.left+38,d->rcItem.top,d->rcItem.right,d->rcItem.bottom};
      TextAt(d->hDC,t,tr,fBody,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      return TRUE;
    }
    RoundC(d->hDC,d->rcItem,preset?46:16,
      primary?COL_ACCENT:(presetSel?RGB(0,110,255):(preset?COL_CARD:COL_CARD)),
      primary?COL_ACCENT:(presetSel?RGB(0,110,255):RGB(205,216,235)));
    WCHAR t[128];GetWindowTextW(d->hwndItem,t,128);
    TextAt(d->hDC,t,d->rcItem,primary?fBtn:fBody,
      primary?RGB(8,30,20):(presetSel?RGB(255,255,255):COL_TEXT),
      DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    return TRUE;}
  case WM_TIMER:g_pulse++;InvalidateRect(hwnd,NULL,FALSE);return 0;
  case WM_ERASEBKGND:return 1;
  case WM_PAINT:{
    DBuf db;HDC dc=DBufBegin(hwnd,&db);
    RECT r=db.r;int W=r.right,H=r.bottom;
    for(int i=0;i<32;i++){RECT band={0,H*i/32,W,H*(i+1)/32+1};
      FillC(dc,band,g_dark?RGB(13+i/3,20+i/2,38+i):RGB(244-i/4,246-i/4,251-i/3));}
    for(int i=0;i<32;i++){RECT band={0,H*i/32,SIDE_W,H*(i+1)/32+1};
      FillC(dc,band,RGB(7+i/2,24+i,52+i*2));}
    if(g_bgImg)DrawPng(dc,g_bgImg,0,0,SIDE_W,H);
    RECT gold={SIDE_W,0,SIDE_W+3,H};FillC(dc,gold,COL_GOLD);
    DrawPng(dc,g_logoImg,140,28,120,120);
    RECT brand={0,156,SIDE_W,198};
    TextAt(dc,L"AM FOCUS",brand,fTitle,RGB(255,255,255),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    RECT tag={0,200,SIDE_W,246};
    TextAt(dc,L"Turning hours\ninto achievements",tag,fSmall,RGB(170,190,220),
      DT_CENTER|DT_TOP|DT_WORDBREAK);
    // today's snapshot cards (mockup 1)
    WCHAR buf[256];
    RECT snap={32,548,SIDE_W-32,576};
    TextAt(dc,L"TODAY'S SNAPSHOT",snap,fSmall,RGB(140,170,215),
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT sc1={28,580,SIDE_W-28,664};
    RoundC(dc,sc1,16,RGB(13,38,74),RGB(30,62,110));
    swprintf(buf,256,L"Focus Time\n%dh %02dm",g_statMinutes/60,g_statMinutes%60);
    RECT sv1={52,592,SIDE_W-52,652};
    TextAt(dc,buf,sv1,fBig,RGB(255,255,255),DT_LEFT|DT_TOP|DT_WORDBREAK);
    RECT sc2={28,676,SIDE_W-28,760};
    RoundC(dc,sc2,16,RGB(13,38,74),RGB(30,62,110));
    swprintf(buf,256,L"Sessions Done\n%d",g_statSessions);
    RECT sv2={52,688,SIDE_W-52,748};
    TextAt(dc,buf,sv2,fBig,RGB(255,255,255),DT_LEFT|DT_TOP|DT_WORDBREAK);
    RECT sc3={28,772,SIDE_W-28,840};
    RoundC(dc,sc3,16,RGB(10,52,44),COL_ACCENT);
    RECT sv3={52,784,SIDE_W-52,830};
    TextAt(dc,L"Keep the momentum going.",sv3,fBody,RGB(190,245,220),
      DT_LEFT|DT_VCENTER|DT_WORDBREAK);
    RECT priv={32,H-64,SIDE_W-32,H-24};
    TextAt(dc,L"\u25CF  AM FOCUS v9.0  |  100% private, no internet",
      priv,fSmall,RGB(140,220,180),DT_LEFT|DT_TOP|DT_WORDBREAK);
    if(g_nav==2||g_nav==3||g_nav==4){
      int px=SIDE_W+56,pw=W-px-56;if(pw>1050)pw=1050;
      const WCHAR*title=g_nav==2?L"Analytics":g_nav==3?L"Settings":L"About AM FOCUS";
      RECT pt={px,44,px+pw,100};
      TextAt(dc,title,pt,fTitle,g_dark?RGB(240,244,255):COL_TEXT,
        DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      RECT card={px,130,px+pw,H-60};
      RoundC(dc,card,24,g_dark?RGB(20,30,54):RGB(255,255,255),RGB(215,227,245));
      if(g_nav==2){
        WCHAR buf2[256];
        int score=g_statSessions?100-(g_statDistract*100/(g_statSessions*4+4)):100;
        if(score<5)score=5;if(score>100)score=100;
        const WCHAR*labels2[4]={L"Total Sessions",L"Focus Minutes",L"Distractions",L"Focus Score"};
        int vals2[4]={g_statSessions,g_statMinutes,g_statDistract,score};
        for(int i=0;i<4;i++){
          int cw=(pw-72-54)/4;
          RECT c2={px+36+i*(cw+18),160,px+36+i*(cw+18)+cw,282};
          RoundC(dc,c2,18,g_dark?RGB(24,38,68):RGB(241,245,252),RGB(215,227,245));
          RECT l2={c2.left+18,176,c2.right-10,206};
          TextAt(dc,labels2[i],l2,fBody,g_dark?RGB(200,214,238):COL_MUTED,
            DT_LEFT|DT_VCENTER|DT_SINGLELINE);
          if(i==3)swprintf(buf2,256,L"%d%%",vals2[i]);
          else swprintf(buf2,256,L"%d",vals2[i]);
          RECT v2={c2.left+18,208,c2.right-10,268};
          TextAt(dc,buf2,v2,fHuge,i==2?COL_DANGER:(i==3?COL_BLUE:COL_ACCENT),
            DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        }
        // weekly bar chart (real history)
        int week[7];ParseWeek(week);
        int maxv=60;for(int i=0;i<7;i++)if(week[i]>maxv)maxv=week[i];
        RECT chart={px+36,306,px+36+(pw-72)*62/100,560};
        RoundC(dc,chart,18,g_dark?RGB(24,38,68):RGB(248,250,253),RGB(215,227,245));
        RECT ct={chart.left+22,320,chart.right-22,352};
        TextAt(dc,L"Focus minutes - last 7 days",ct,fLabel,COL_TEXT,
          DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        const WCHAR*days[7]={L"6d ago",L"5d",L"4d",L"3d",L"2d",L"Yesterday",L"Today"};
        int bw=(chart.right-chart.left-80)/7;
        for(int i=0;i<7;i++){
          int bh=week[i]*150/maxv;if(week[i]>0&&bh<8)bh=8;
          RECT bar={chart.left+40+i*bw,500-bh,chart.left+40+i*bw+bw-22,500};
          RoundC(dc,bar,8,i==6?COL_ACCENT:COL_BLUE,i==6?COL_ACCENT:COL_BLUE);
          swprintf(buf2,256,L"%d",week[i]);
          RECT bv={bar.left-8,500-bh-30,bar.right+8,500-bh-4};
          TextAt(dc,buf2,bv,fSmall,COL_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
          RECT dl={bar.left-14,506,bar.right+14,534};
          TextAt(dc,days[i],dl,fSmall,COL_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
        // donut score
        RECT dn={chart.right+24,306,px+pw-36,560};
        RoundC(dc,dn,18,g_dark?RGB(24,38,68):RGB(248,250,253),RGB(215,227,245));
        RECT dt={dn.left+22,320,dn.right-22,352};
        TextAt(dc,L"Productivity",dt,fLabel,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        int cx=(dn.left+dn.right)/2,cy=452,rad=78;
        HPEN ring=CreatePen(PS_SOLID,22,RGB(226,232,244));
        HGDIOBJ op=SelectObject(dc,ring);
        HBRUSH nb=GetStockObject(NULL_BRUSH);HGDIOBJ ob=SelectObject(dc,nb);
        Ellipse(dc,cx-rad,cy-rad,cx+rad,cy+rad);
        HPEN arc=CreatePen(PS_SOLID,22,COL_BLUE);SelectObject(dc,arc);
        double ang=score*3.6*3.14159265/180.0;
        int ex=cx+(int)(rad*sin(ang)),ey=cy-(int)(rad*cos(ang));
        Arc(dc,cx-rad,cy-rad,cx+rad,cy+rad,cx,cy-rad,ex,ey);
        SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(ring);DeleteObject(arc);
        swprintf(buf2,256,L"%d%%",score);
        RECT sv={cx-70,cy-34,cx+70,cy+10};
        TextAt(dc,buf2,sv,fHuge,COL_TEXT,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        RECT sl={cx-70,cy+12,cx+70,cy+40};
        TextAt(dc,L"Focus Score",sl,fSmall,COL_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        // history + privacy strip
        RECT hh2={px+36,584,px+pw-36,618};
        TextAt(dc,L"Recent history",hh2,fLabel,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT hist2={px+36,622,px+pw-36,H-170};
        TextAt(dc,g_history,hist2,fBody,g_dark?RGB(200,214,238):COL_MUTED,
          DT_LEFT|DT_TOP|DT_WORDBREAK);
        RECT priv2={px+36,H-156,px+pw-36,H-84};
        RoundC(dc,priv2,16,RGB(11,27,58),RGB(11,27,58));
        RECT pv={priv2.left+26,priv2.top+10,priv2.right-26,priv2.bottom-10};
        TextAt(dc,L"100% Private  -  No internet, no tracking, data stays on your PC. Your data. Your control.",
          pv,fBody,RGB(220,235,255),DT_LEFT|DT_VCENTER|DT_WORDBREAK);
      }else if(g_nav==3){
        RECT b1={px+36,170,px+pw-36,230};
        TextAt(dc,g_dark?L"Theme: Dark mode is ON":L"Theme: Light mode is ON",
          b1,fBody,g_dark?RGB(240,244,255):COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
        RECT b2={px+36,470,px+pw-36,560};
        TextAt(dc,L"Startup, shortcuts and your data stay on this PC.\nNo internet, no tracking.",
          b2,fBody,g_dark?RGB(200,214,238):COL_MUTED,DT_LEFT|DT_TOP|DT_WORDBREAK);
      }else{
        DrawPng(dc,g_logoImg,px+36,170,150,150);
        RECT ab={px+220,180,px+pw-36,520};
        TextAt(dc,L"AM FOCUS v9.0\n\nPublisher: Abdullah Mahmood\n\n"
          L"Your strict focus teacher. Choose your mission, allowed apps "
          L"and websites, and stay productive.\n\n"
          L"100% private. No internet. No data leaves your PC.\n\n"
          L"SECURITY\n"
          L"- No network code: the app cannot send your data anywhere.\n"
          L"- Settings, stats and history stay in your Windows profile.\n"
          L"- Single-instance protection and a strict session lock.\n"
          L"- Publisher: Abdullah Mahmood (see file properties).",
          ab,fBody,g_dark?RGB(200,214,238):COL_MUTED,DT_LEFT|DT_TOP|DT_WORDBREAK);
      }
      DBufEnd(hwnd,&db);return 0;
    }
    // main headings
    int x=SIDE_W+56,w=W-x-56;if(w>1050)w=1050;
    if(W-x-w>360&&g_rocketImg){
      int bob=(g_pulse%40<20)?g_pulse%20:20-(g_pulse%20);
      DrawPng(dc,g_rocketImg,x+w+40,150-bob,340,340);
      RECT tip={x+w+40,510,x+w+380,640};
      RoundC(dc,tip,18,RGB(255,255,255),RGB(215,227,245));
      RECT tt={tip.left+22,tip.top+14,tip.right-22,tip.bottom-14};
      TextAt(dc,L"Focus Tip\nShort focused sessions with a clear mission improve concentration.",
        tt,fBody,COL_TEXT,DT_LEFT|DT_TOP|DT_WORDBREAK);
    }
    RECT sh1={x-20,122,x+w+28,244};RoundC(dc,sh1,20,RGB(226,232,244),RGB(226,232,244));
    RECT sh2={x-20,452,x+w+28,H-136};RoundC(dc,sh2,20,RGB(226,232,244),RGB(226,232,244));
    RECT card1={x-24,116,x+w+24,238};RoundC(dc,card1,20,COL_CARD,RGB(220,228,242));
    RECT card2={x-24,446,x+w+24,H-142};RoundC(dc,card2,20,COL_CARD,RGB(220,228,242));
    RECT bar1={x-24,116,x-18,238};FillC(dc,bar1,COL_GOLD);
    RECT bar2={x-24,446,x-18,H-142};FillC(dc,bar2,COL_ACCENT);
    RECT mt={x,36,x+w,92};
    RECT sub={x,92,x+w,120};
    TextAt(dc,L"Set your goal, choose focus time and allowed apps to stay productive.",
      sub,fSub,COL_MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    {const WCHAR*icons[]={L"\u25CE",L"\u25F7",L"\u25CE",L"\u26E8"};
     int iy[4]={124,236,346,454};
     for(int i=0;i<4;i++){
       RECT cir={x-58,iy[i],x-14,iy[i]+44};
       HBRUSH cb=CreateSolidBrush(RGB(10,38,84));HPEN cp=CreatePen(PS_SOLID,1,RGB(10,38,84));
       HGDIOBJ ob=SelectObject(dc,cb),op=SelectObject(dc,cp);
       Ellipse(dc,cir.left,cir.top,cir.right,cir.bottom);
       SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(cb);DeleteObject(cp);
       TextAt(dc,icons[i],cir,fBody,RGB(120,220,190),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
     }}
    if(wcscmp(g_setupMsg,L"What is your mission today?")==0){
      HGDIOBJ of=SelectObject(dc,fTitle);SIZE sz1,sz2;
      GetTextExtentPoint32W(dc,L"What is your ",13,&sz1);
      GetTextExtentPoint32W(dc,L"mission",7,&sz2);
      SelectObject(dc,of);
      RECT p1={x,36,x+sz1.cx,92};
      TextAt(dc,L"What is your ",p1,fTitle,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      RECT p2={x+sz1.cx,36,x+sz1.cx+sz2.cx,92};
      TextAt(dc,L"mission",p2,fTitle,COL_BLUE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
      RECT p3={x+sz1.cx+sz2.cx,36,x+w,92};
      TextAt(dc,L" today?",p3,fTitle,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }else
      TextAt(dc,g_setupMsg,mt,fTitle,COL_TEXT,
        DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    RECT l1={x,128,x+w,162};
    TextAt(dc,L"Your mission",l1,fLabel,COL_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT l2={x,240,x+w,274};
    TextAt(dc,L"Focus time (minutes)",l2,fLabel,COL_TEXT,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT l3={x,350,x+w,384};
    TextAt(dc,BrowserSelected()?
      L"Which websites will you use? (comma separated, e.g. MCUT, YouTube, Gmail)":
      L"Allowed websites (select a browser above to use this)",
      l3,fLabel,BrowserSelected()?COL_ACCENT:COL_GOLD,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    RECT l4={x,458,x+w,494};
    TextAt(dc,L"Allowed Apps  -  Select one or more",l4,fLabel,COL_TEXT,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    {HGDIOBJ of=SelectObject(dc,fLabel);SIZE sz;
     GetTextExtentPoint32W(dc,L"Allowed Apps  -  Select one or more  ",37,&sz);
     SelectObject(dc,of);
     swprintf(buf,256,L"(%d selected, %d installed found)",SelectedCount(),g_appCount);
     RECT l5={x+sz.cx,458,x+w,494};
     TextAt(dc,buf,l5,fLabel,COL_ACCENT,DT_LEFT|DT_VCENTER|DT_SINGLELINE);}
    DBufEnd(hwnd,&db);return 0;}
  case WM_CLOSE:if(!g_session)PostQuitMessage(0);return 0;
  case WM_DESTROY:PostQuitMessage(0);return 0;
  }
  return DefWindowProcW(hwnd,msg,wp,lp);
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
  (void)prev;(void)cmd;(void)show;g_inst=inst;
  HANDLE mutex=CreateMutexW(NULL,TRUE,L"AMFocusSingleInstance");
  if(GetLastError()==ERROR_ALREADY_EXISTS)return 0;(void)mutex;
  SetProcessDPIAware();
  if(cmd&&wcsstr(cmd,L"/uninstall")){
    SetStartup(FALSE);
    WCHAR dir[MAX_PATH];
    if(SHGetFolderPathW(NULL,CSIDL_DESKTOPDIRECTORY,NULL,0,dir)==S_OK){
      WCHAR lnk[MAX_PATH];swprintf(lnk,MAX_PATH,L"%s\\AM FOCUS.lnk",dir);
      DeleteFileW(lnk);}
    if(SHGetFolderPathW(NULL,CSIDL_PROGRAMS,NULL,0,dir)==S_OK){
      WCHAR lnk[MAX_PATH];swprintf(lnk,MAX_PATH,L"%s\\AM FOCUS.lnk",dir);
      DeleteFileW(lnk);}
    RegDeleteKeyW(HKEY_CURRENT_USER,
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AMFocus");
    MessageBoxW(NULL,L"AM FOCUS has been removed from startup and shortcuts.\nYou can now delete the AM FOCUS folder.",
      L"AM FOCUS",MB_OK|MB_ICONINFORMATION);
    return 0;
  }
  {GdiplusStartupInput gi={1,NULL,FALSE,FALSE};GdiplusStartup(&g_gdiplus,&gi,NULL);}
  g_logoImg=LoadPng(LOGO_PNG,LOGO_PNG_len);
  g_mascotImg=LoadPng(MASCOT_PNG,MASCOT_PNG_len);
  g_rocketImg=LoadPng(ROCKET_PNG,ROCKET_PNG_len);
  g_bgImg=LoadPng(BG_PNG,BG_PNG_len);
  InitPaths();LoadHistory();ScanInstalledApps();CreateShortcuts();
  GetPrivateProfileStringW(L"Settings",L"Task",g_task,g_task,256,g_iniPath);

  fTitle=MakeFont(38,FW_BOLD,L"Segoe UI");
  fSub=MakeFont(17,FW_NORMAL,L"Segoe UI");
  fLabel=MakeFont(17,FW_SEMIBOLD,L"Segoe UI");
  fBody=MakeFont(17,FW_NORMAL,L"Segoe UI");
  fSmall=MakeFont(14,FW_NORMAL,L"Segoe UI");
  fBig=MakeFont(28,FW_BOLD,L"Segoe UI");
  fHuge=MakeFont(84,FW_BOLD,L"Segoe UI");
  fBtn=MakeFont(20,FW_BOLD,L"Segoe UI");
  fSher=MakeFont(56,FW_BOLD,L"Segoe UI");
  fSide=MakeFont(15,FW_NORMAL,L"Segoe UI");
  brBg=CreateSolidBrush(COL_BG);brField=CreateSolidBrush(COL_FIELD);
  brSide=CreateSolidBrush(COL_SIDE);

  WNDCLASSW wc={0};
  wc.lpfnWndProc=SetupProc;wc.hInstance=inst;wc.lpszClassName=L"AMFocusSetup";
  wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=brBg;
  wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));
  RegisterClassW(&wc);
  wc.lpfnWndProc=WidgetProc;wc.lpszClassName=L"AMFocusWidget";RegisterClassW(&wc);
  wc.lpfnWndProc=OverlayProc;wc.lpszClassName=L"AMFocusOverlay";RegisterClassW(&wc);
  wc.lpfnWndProc=AppsBoxProc;wc.lpszClassName=L"AMFocusApps";wc.hbrBackground=brField;
  RegisterClassW(&wc);

  int sw=GetSystemMetrics(SM_CXSCREEN),sh=GetSystemMetrics(SM_CYSCREEN);
  RECT wa0;SystemParametersInfoW(SPI_GETWORKAREA,0,&wa0,0);
  g_setup=CreateWindowExW(0,L"AMFocusSetup",L"AM FOCUS",
    WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN,wa0.left,wa0.top,
    wa0.right-wa0.left,wa0.bottom-wa0.top,NULL,NULL,inst,NULL);

  hTask=CreateWindowExW(0,L"EDIT",g_task,
    WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,
    0,0,100,54,g_setup,(HMENU)ID_TASK,inst,NULL);
  SendMessageW(hTask,WM_SETFONT,(WPARAM)fBody,TRUE);
  WCHAR savedMin[16];
  GetPrivateProfileStringW(L"Settings",L"Minutes",L"10",savedMin,16,g_iniPath);
  hMinutes=CreateWindowExW(0,L"EDIT",savedMin,
    WS_CHILD|WS_VISIBLE|WS_BORDER|ES_NUMBER|ES_CENTER,
    0,0,110,48,g_setup,(HMENU)ID_MINUTES,inst,NULL);
  SendMessageW(hMinutes,WM_SETFONT,(WPARAM)fBody,TRUE);
  static const WCHAR*presetTxt[]={L"1 min",L"10 min",L"25 min",L"45 min",L"60 min"};
  for(int i=0;i<5;i++)
    hPreset[i]=CreateWindowW(L"BUTTON",presetTxt[i],
      WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,92,48,g_setup,
      (HMENU)(INT_PTR)(ID_PRESET+i),inst,NULL);
  hWebsite=CreateWindowExW(0,L"EDIT",L"",
    WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,
    0,0,100,48,g_setup,(HMENU)ID_WEBSITE,inst,NULL);
  SendMessageW(hWebsite,WM_SETFONT,(WPARAM)fBody,TRUE);
  {WCHAR wb[128];GetPrivateProfileStringW(L"Settings",L"Website",L"",wb,128,g_iniPath);
   SetWindowTextW(hWebsite,wb);}
  hSearch=CreateWindowExW(0,L"EDIT",L"",
    WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,
    0,0,100,44,g_setup,(HMENU)ID_SEARCH,inst,NULL);
  SendMessageW(hSearch,WM_SETFONT,(WPARAM)fBody,TRUE);
  SendMessageW(hSearch,EM_SETCUEBANNER,TRUE,(LPARAM)L"Search apps... (e.g. Chrome, VS Code)");

  g_appsBox=CreateWindowExW(WS_EX_CLIENTEDGE,L"AMFocusApps",NULL,
    WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_CLIPCHILDREN,0,0,100,200,g_setup,NULL,inst,NULL);
  WCHAR savedApps[2048];
  GetPrivateProfileStringW(L"Settings",L"AllowedApps",L"",savedApps,2048,g_iniPath);
  for(int i=0;i<g_appCount;i++){
    WCHAR label[280];
    swprintf(label,280,L"%s",g_apps[i].name);
    g_apps[i].check=CreateWindowW(L"BUTTON",label,
      WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
      0,0,200,40,g_appsBox,(HMENU)(INT_PTR)(1000+i),inst,NULL);
    // restore selection; default PowerPoint if nothing saved
    BOOL sel=FALSE;
    if(savedApps[0]){
      WCHAR needle[140];swprintf(needle,140,L"%s,",g_apps[i].exe);
      // case-insensitive search (simple lower)
      WCHAR lowS[2048],lowN[140];
      wcsncpy(lowS,savedApps,2047);lowS[2047]=0;
      wcsncpy(lowN,needle,139);lowN[139]=0;
      for(WCHAR*q=lowS;*q;q++)*q=towlower(*q);
      for(WCHAR*q=lowN;*q;q++)*q=towlower(*q);
      sel=wcsstr(lowS,lowN)!=NULL;
    }else sel=_wcsicmp(g_apps[i].exe,L"POWERPNT.EXE")==0;
    g_apps[i].selected=sel;
  }
  hStartup=CreateWindowW(L"BUTTON",
    L"Start automatically when Windows starts",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,520,36,
    g_setup,(HMENU)ID_STARTUP,inst,NULL);
  (void)StartupEnabled;
  hStartBtn=CreateWindowW(L"BUTTON",L"START FOCUS SESSION",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,400,62,
    g_setup,(HMENU)ID_START,inst,NULL);
  hSelectAll=CreateWindowW(L"BUTTON",L"\u2713 Select All",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,164,44,g_setup,(HMENU)ID_SELECTALL,inst,NULL);
  hDeselectAll=CreateWindowW(L"BUTTON",L"\u2296 Deselect All",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,168,44,g_setup,(HMENU)ID_DESELECTALL,inst,NULL);
  hWinMin=CreateWindowW(L"BUTTON",L"\u2013",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,52,40,g_setup,(HMENU)ID_WINMIN,inst,NULL);
  hWinMax=CreateWindowW(L"BUTTON",L"\u25A1",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,52,40,g_setup,(HMENU)ID_WINMAX,inst,NULL);
  hWinClose=CreateWindowW(L"BUTTON",L"\u2715",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,52,40,g_setup,(HMENU)ID_WINCLOSE,inst,NULL);
  hFreeBtn=CreateWindowW(L"BUTTON",L"Free use",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,0,0,160,44,
    g_setup,(HMENU)ID_FREE,inst,NULL);

  g_widget=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,
    L"AMFocusWidget",L"AM FOCUS Widget",WS_POPUP,0,0,340,186,NULL,NULL,inst,NULL);
  g_overlay=CreateWindowExW(
    WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,
    L"AMFocusOverlay",L"AM FOCUS",WS_POPUP,0,0,sw,sh,NULL,NULL,inst,NULL);
  SetLayeredWindowAttributes(g_overlay,0,248,LWA_ALPHA);
  hReturnBtn=CreateWindowW(L"BUTTON",L"Return to Work",
    WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,sw/2-180,sh/2+210,360,62,
    g_overlay,(HMENU)ID_RETURN,inst,NULL);

  {const WCHAR*navTxt[]={L"\u2302   Home",L"\u25CE   Focus Session",
     L"\u25A6   Analytics",L"\u2699   Settings",L"\u24D8   About"};
   for(int i=0;i<5;i++)
     hNav[i]=CreateWindowW(L"BUTTON",navTxt[i],
       WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,18,262+i*54,SIDE_W-36,46,
       g_setup,(HMENU)(INT_PTR)(ID_NAV+i),inst,NULL);}
  hThemeBtn=CreateWindowW(L"BUTTON",L"Toggle Light / Dark Theme",
    WS_CHILD|BS_OWNERDRAW,0,0,420,54,g_setup,(HMENU)ID_THEME,inst,NULL);
  hResetBtn=CreateWindowW(L"BUTTON",L"Reset Statistics and History",
    WS_CHILD|BS_OWNERDRAW,0,0,420,54,g_setup,(HMENU)ID_RESET,inst,NULL);
  hFolderBtn=CreateWindowW(L"BUTTON",L"Open My Data Folder",
    WS_CHILD|BS_OWNERDRAW,0,0,420,54,g_setup,(HMENU)ID_FOLDER,inst,NULL);
  LayoutSetup(g_setup);
  UpdateNavPage(g_setup);
  SetTimer(g_setup,7,90,NULL);
  ShowWindow(g_setup,SW_SHOW);UpdateWindow(g_setup);
  SetForegroundWindow(g_setup);
  MSG msg;
  while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
  return 0;
}
