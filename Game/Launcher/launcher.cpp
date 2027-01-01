// StayLit.exe in the game's folder: shows at once that the game is coming, starts StayLit\Binaries\Win64\StayLit.exe with
// the same arguments, and leaves when the game's own window draws. A second click never starts a second game.
// Before that it lets StayUpdate.exe look for a newer version and shows how far it is (Update below). No net, no answer
// within a few seconds, an error, Esc: the game that is here starts.
//   -LobbyServer -NullRHI -RenderOffscreen -unattended -nosplash   nothing is shown or guarded, only passed on
//   -LitInstalling=<pid>                                           the updater's copy: shows "Installing" until that process ends
//   -LitUpdated                                                    started by the updater: its own splash is still up, do not yield to it
//   -LitLaunchLog=<file>                                           writes what happened when, for testing
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <math.h>
#include <stdio.h>
#include <string>
#include <algorithm>
#include "version.h"
using std::wstring;using std::string;
static const wchar_t* const Class=L"StayLitSplash";
static const UINT Again=WM_APP+1;
static LARGE_INTEGER T0,Hz;static FILE* Log;
static double Now(){LARGE_INTEGER T;QueryPerformanceCounter(&T);return double(T.QuadPart-T0.QuadPart)/Hz.QuadPart;}
static void Say(const wchar_t* What,double V=0){if(Log){FILETIME C,E,K,U;SYSTEMTIME S;GetSystemTimePreciseAsFileTime(&U);FileTimeToSystemTime(&U,&S);GetProcessTimes(GetCurrentProcess(),&C,&E,&K,&E);
 const double Since=double((ULARGE_INTEGER{{U.dwLowDateTime,U.dwHighDateTime}}.QuadPart-ULARGE_INTEGER{{C.dwLowDateTime,C.dwHighDateTime}}.QuadPart))/1e4;fwprintf(Log,L"%8.0f ms  pid %lu  %s %g\n",Since,GetCurrentProcessId(),What,V);fflush(Log);}}
static float Clamp(float X,float A=0,float B=1){return X<A?A:X>B?B:X;}
static float Smooth(float A,float B,float X){X=Clamp((X-A)/(B-A));return X*X*(3-2*X);}

struct Splash{
 HWND W=0;HDC Dc=0;HBITMAP Bmp=0;BYTE* Px=nullptr;BYTE* Lit=nullptr;BYTE* Low=nullptr;int X=0,Y=0,w=0,h=0;float K=1;
 HFONT Text=0,Small=0,Head=0;bool Calm=false,Shown=false,Hidden=false,Installing=false;double Start=0,Poked=-99,Fade=-1;
 bool Updating=false,Skip=false;float Part=-1;double Since=0;wstring Line,More,Right;   // while it looks for an update, loads and unpacks it
};
static Splash S;

static float Noise(float X){const int I=int(floorf(X));const float F=X-I,U=F*F*(3-2*F);const auto H=[](int N){unsigned V=unsigned(N)*374761393u;V=(V^(V>>13))*1274126177u;return float((V^(V>>16))&0xffff)/65535.f;};return H(I)+(H(I+1)-H(I))*U;}
// The lantern: a slow breath, and now and then it sinks and comes back. Nothing quick enough to hurt anybody.
static float Lantern(float T){if(S.Calm)return .92f;const float Dip=Smooth(.62f,.86f,Noise(T*.55f+3));return Clamp(.80f+.20f*Noise(T*1.7f)-Dip*(.42f+.30f*Noise(T*3.1f+40)),.08f,1.f);}

static HGLOBAL Copy(int Id,DWORD* Size=nullptr){HRSRC R=FindResourceW(nullptr,MAKEINTRESOURCEW(Id),MAKEINTRESOURCEW(10));if(!R)return 0;const DWORD N=SizeofResource(nullptr,R);const void* P=LockResource(LoadResource(nullptr,R));if(!P||!N)return 0;
 HGLOBAL G=GlobalAlloc(GMEM_MOVEABLE,N);if(!G)return 0;if(void* D=GlobalLock(G)){memcpy(D,P,N);GlobalUnlock(G);}if(Size)*Size=N;return G;}
static BYTE* Picture(int Id){
 BYTE* Out=(BYTE*)malloc(size_t(S.w)*S.h*4);if(!Out)return nullptr;bool Ok=false;
 if(HGLOBAL G=Copy(Id)){IStream* In=nullptr;if(SUCCEEDED(CreateStreamOnHGlobal(G,TRUE,&In))){{Gdiplus::Bitmap Src(In);if(Src.GetLastStatus()==Gdiplus::Ok){
   Gdiplus::Bitmap Dst(S.w,S.h,S.w*4,PixelFormat32bppRGB,Out);Gdiplus::Graphics D(&Dst);D.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);D.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
   D.SetInterpolationMode(S.w*4<int(Src.GetWidth())*3?Gdiplus::InterpolationModeHighQualityBilinear:Gdiplus::InterpolationModeBilinear);
   Ok=D.DrawImage(&Src,Gdiplus::Rect(0,0,S.w,S.h),0,0,Src.GetWidth(),Src.GetHeight(),Gdiplus::UnitPixel)==Gdiplus::Ok;}}In->Release();}else GlobalFree(G);}
 if(!Ok){free(Out);return nullptr;}return Out;
}
static void Glow(float X,float Y,float R,float A,int r,int g,int b){   // light added in a soft disc
 const int x0=std::max(0,int(X-R)),x1=std::min(S.w-1,int(X+R)),y0=std::max(0,int(Y-R)),y1=std::min(S.h-1,int(Y+R));
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){const float D=1-((x-X)*(x-X)+(y-Y)*(y-Y))/(R*R);if(D<=0)continue;const int F=int(256*A*D*D);BYTE* P=S.Px+(size_t(y)*S.w+x)*4;P[0]=BYTE(std::min(255,P[0]+(b*F>>8)));P[1]=BYTE(std::min(255,P[1]+(g*F>>8)));P[2]=BYTE(std::min(255,P[2]+(r*F>>8)));}
}
static void Write(const wchar_t* T,HFONT F,float X,float Y,COLORREF C,UINT Align=DT_LEFT){SelectObject(S.Dc,F);SetBkMode(S.Dc,TRANSPARENT);RECT R{LONG(X*S.K),LONG(Y*S.K),LONG(X*S.K),LONG(Y*S.K)};
 if(Align==DT_LEFT)R.right=S.w;else R.left=0;R.bottom+=LONG(60*S.K);RECT Q=R;OffsetRect(&Q,1,1);SetTextColor(S.Dc,RGB(2,5,6));DrawTextW(S.Dc,T,-1,&Q,Align|DT_SINGLELINE|DT_NOPREFIX);SetTextColor(S.Dc,C);DrawTextW(S.Dc,T,-1,&R,Align|DT_SINGLELINE|DT_NOPREFIX);}
static void Paint(){
 if(!S.Px)return;const double Gone=Now()-S.Since;const float T=float(Now()-S.Start);const int F=int(256*Lantern(T));
 if(S.Lit&&S.Low){const BYTE *A=S.Low,*B=S.Lit;BYTE* P=S.Px;const size_t N=size_t(S.w)*S.h*4;for(size_t i=0;i<N;i++)P[i]=BYTE(A[i]+(((int(B[i])-A[i])*F)>>8));}
 else if(S.Lit||S.Low)memcpy(S.Px,S.Lit?S.Lit:S.Low,size_t(S.w)*S.h*4);
 else for(int y=0;y<S.h;y++)for(int x=0;x<S.w;x++){BYTE* P=S.Px+(size_t(y)*S.w+x)*4;P[0]=BYTE(13+8*x/S.w);P[1]=BYTE(10+8*x/S.w);P[2]=5;}
 GdiFlush();const float K=S.K;
 if(!S.Calm)for(int i=0;i<22;i++){const float Sp=.05f+.07f*Noise(i*9.7f),P=T*Sp+Noise(i*3.3f+1)*7,L=P-floorf(P);const int Turn=int(floorf(P));   // sparks off the lantern
  const float X=960-(30+430*Noise(i*5.1f+Turn*2.7f))*(.55f+.6f*L)+9*sinf(T*.9f+i*1.7f),Y=560-590*L,A=Smooth(0,.12f,L)*Smooth(1,.55f,L)*(.45f+.55f*Noise(T*2.2f+i*11));Glow(X*K,Y*K,(1.3f+1.7f*Noise(i*2.9f))*K+.6f,A*.95f,255,158,62);Glow(X*K,Y*K,7*K,A*.13f,255,120,40);}
 // the bar: how far an update is, or only that something is happening, for nobody can know how far a game is
 if(S.Updating&&S.Part>=0){const float x0=57*K,x1=460*K,y=474*K,H=std::max(2.f,2*K),xp=x0+(x1-x0)*Clamp(S.Part);for(int j=0;j<int(H);j++)for(int x=int(x0);x<int(x1);x++){BYTE* P=S.Px+(size_t(int(y)+j)*S.w+x)*4;const bool On=x<xp;P[0]=BYTE(P[0]*.45f+24);P[1]=BYTE(P[1]*.45f+26);P[2]=BYTE(P[2]*.45f+26);if(On){P[0]=58;P[1]=146;P[2]=246;}}
  if(S.Part>0)Glow(xp,y+H/2,14*K,.34f,255,140,50);}
 else{const float x0=57*K,x1=460*K,y=474*K,H=std::max(2.f,2*K);for(int j=0;j<int(H);j++)for(int x=int(x0);x<int(x1);x++){BYTE* P=S.Px+(size_t(int(y)+j)*S.w+x)*4;const float U=(x-x0)/(x1-x0),C=-.2f+1.4f*(.5f-.5f*cosf(float(fmod(T*.42,1.))*3.14159f)),D=fabsf(U-C)/.2f,A=S.Calm?.6f:D<1?(1-D)*(1-D)*(3-2*(1-D)):0;
   P[0]=BYTE(P[0]*.45f+40*(1-A)*.6f+58*A);P[1]=BYTE(P[1]*.45f+44*(1-A)*.6f+150*A*.95f);P[2]=BYTE(P[2]*.45f+44*(1-A)*.6f+250*A);}
  if(!S.Calm){const float C=-.2f+1.4f*(.5f-.5f*cosf(float(fmod(T*.42,1.))*3.14159f));if(C>0&&C<1)Glow(x0+(x1-x0)*C,y+H/2,16*K,.30f,255,140,50);}}
 GdiFlush();
 if(S.Updating){Write(S.Line.c_str(),S.Text,56,428,RGB(240,230,208));Write(S.More.c_str(),S.Small,56,488,RGB(150,142,126));Write(S.Right.c_str(),S.Text,460,428,RGB(246,146,62),DT_RIGHT);Write(L"v" LIT_VERSION_W,S.Small,928,506,RGB(128,121,109),DT_RIGHT);GdiFlush();return;}
 const wchar_t* Line=S.Installing?L"Installing the update...":Now()-S.Poked<5?L"Already starting. No need to click again.":Gone<4?L"Starting the game...":Gone<20?L"Loading...":L"Still loading. No need to click again.";
 const wchar_t* More=S.Installing?L"The game opens by itself when it is done.":Gone<4?L"":L"The first start after an update takes longer.";
 Write(Line,S.Text,56,428,RGB(240,230,208));if(Gone>=4||S.Installing)Write(More,S.Small,56,488,RGB(150,142,126));
 if(Gone>=4){wchar_t B[32];swprintf_s(B,L"%d:%02d",int(Gone)/60,int(Gone)%60);Write(B,S.Text,460,428,RGB(246,146,62),DT_RIGHT);}
 Write(L"v" LIT_VERSION_W,S.Small,928,506,RGB(128,121,109),DT_RIGHT);GdiFlush();
}
static void Show(){HDC D=GetDC(S.W);BitBlt(D,0,0,S.w,S.h,S.Dc,0,0,SRCCOPY);ReleaseDC(S.W,D);}
static LRESULT CALLBACK Proc(HWND W,UINT M,WPARAM A,LPARAM B){
 switch(M){
 case WM_PAINT:{PAINTSTRUCT P;HDC D=BeginPaint(W,&P);if(S.Dc)BitBlt(D,0,0,S.w,S.h,S.Dc,0,0,SRCCOPY);EndPaint(W,&P);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_NCHITTEST:return HTCAPTION;   // can be dragged out of the way
 case WM_NCLBUTTONDBLCLK:return 0;
 case WM_CLOSE:S.Hidden=true;ShowWindow(W,SW_HIDE);return 0; // the game still comes
 case WM_KEYDOWN:if(A==VK_ESCAPE)S.Skip=true;return 0;      // only Update asks for it
 case Again:S.Poked=Now();if(S.Hidden){S.Hidden=false;ShowWindow(W,SW_SHOW);}if(IsIconic(W))ShowWindow(W,SW_RESTORE);Say(L"poked");return 0;}
 return DefWindowProcW(W,M,A,B);
}
static bool Open(){
 WNDCLASSEXW C{sizeof C};C.lpfnWndProc=Proc;C.hInstance=GetModuleHandleW(nullptr);C.lpszClassName=Class;C.hCursor=LoadCursorW(nullptr,(LPCWSTR)IDC_APPSTARTING);C.style=CS_DROPSHADOW;
 C.hIcon=(HICON)LoadImageW(C.hInstance,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),0);C.hIconSm=(HICON)LoadImageW(C.hInstance,MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);RegisterClassExW(&C);
 MONITORINFO I{sizeof I};GetMonitorInfoW(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY),&I);   // where the game opens too
 const RECT& R=I.rcWork;
 S.W=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_LAYERED,Class,L"STAY LIT",WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,R.left+(R.right-R.left)/2,R.top+(R.bottom-R.top)/2,8,8,nullptr,nullptr,C.hInstance,nullptr);if(!S.W)return false;
 int Dpi=96;if(auto Get=(UINT(WINAPI*)(HWND))GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"))Dpi=Get(S.W);
 S.K=std::max(.5f,std::min(std::min(Dpi/96.f,(R.right-R.left)*.80f/960),(R.bottom-R.top)*.80f/540));S.w=int(960*S.K);S.h=int(540*S.K);S.X=(R.left+R.right-S.w)/2;S.Y=(R.top+R.bottom-S.h)/2;
 BOOL Move=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&Move,0);S.Calm=!Move;
 BITMAPINFO B{};B.bmiHeader={sizeof(BITMAPINFOHEADER),S.w,-S.h,1,32,BI_RGB};HDC D=GetDC(nullptr);S.Dc=CreateCompatibleDC(D);S.Bmp=CreateDIBSection(D,&B,DIB_RGB_COLORS,(void**)&S.Px,nullptr,0);ReleaseDC(nullptr,D);if(!S.Dc||!S.Bmp)return false;SelectObject(S.Dc,S.Bmp);
 DWORD N=0,Count;for(int Id:{20,21})if(HGLOBAL G=Copy(Id,&N)){if(void* F=GlobalLock(G)){AddFontMemResourceEx(F,N,nullptr,&Count);GlobalUnlock(G);}GlobalFree(G);}
 const auto Font=[](float Size,int Weight,const wchar_t* Face){return CreateFontW(-int(Size*S.K+.5f),0,0,0,Weight,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,Face);};
 S.Text=Font(20,700,L"Barlow");S.Small=Font(14,500,L"Barlow Medium");
 ULONG_PTR Token=0;Gdiplus::GdiplusStartupInput In;if(Gdiplus::GdiplusStartup(&Token,&In,nullptr)==Gdiplus::Ok)S.Lit=Picture(10);Say(L"picture ready");
 if(HMODULE M=LoadLibraryExW(L"dwmapi.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32))if(auto Set=(HRESULT(WINAPI*)(HWND,DWORD,LPCVOID,DWORD))GetProcAddress(M,"DwmSetWindowAttribute")){const int Round=2;Set(S.W,33,&Round,4);const COLORREF Edge=RGB(70,46,24);Set(S.W,34,&Edge,4);}
 S.Start=S.Since=Now();SetLayeredWindowAttributes(S.W,0,255,LWA_ALPHA);Paint();SetWindowPos(S.W,HWND_TOP,S.X,S.Y,S.w,S.h,SWP_SHOWWINDOW);SetForegroundWindow(S.W);UpdateWindow(S.W);S.Shown=true;Say(L"splash visible");
 if(Token){S.Low=Picture(11);Gdiplus::GdiplusShutdown(Token);}return true;   // the dark one can come a moment later
}
static void Pump(){MSG M;while(PeekMessageW(&M,nullptr,0,0,PM_REMOVE)){TranslateMessage(&M);DispatchMessageW(&M);}}
static void Close(bool Fade){
 if(!S.W)return;if(Fade&&!S.Hidden){const double A=Now();for(;;){const float F=float((Now()-A)/.28);if(F>=1)break;SetLayeredWindowAttributes(S.W,0,BYTE(255*(1-F)),LWA_ALPHA);Pump();Sleep(12);}}
 DestroyWindow(S.W);S.W=0;Pump();DeleteDC(S.Dc);DeleteObject(S.Bmp);free(S.Lit);free(S.Low);DeleteObject(S.Text);DeleteObject(S.Small);S.Px=S.Lit=S.Low=nullptr;S.Dc=0;SetProcessWorkingSetSize(GetCurrentProcess(),SIZE_T(-1),SIZE_T(-1));Say(L"splash gone");
}

static wstring Exe;   // the game's own program
struct Search{DWORD Pid;HWND Found;};
static bool Ours(DWORD Pid){if(HANDLE P=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,Pid)){wchar_t B[2048];DWORD N=2048;const bool Ok=QueryFullProcessImageNameW(P,0,B,&N)&&!_wcsicmp(B,Exe.c_str());CloseHandle(P);return Ok;}return false;}
// The game's window: this process's, or any copy started from this folder. Off-screen test runs have none.
static HWND GameWindow(DWORD Pid=0){Search Q{Pid,0};EnumWindows([](HWND W,LPARAM L)->BOOL{auto& Q=*(Search*)L;wchar_t C[64];RECT R;DWORD P=0;if(!IsWindowVisible(W)||!GetClassNameW(W,C,64)||wcscmp(C,L"UnrealWindow"))return TRUE;
  if(!IsIconic(W)&&(!GetWindowRect(W,&R)||R.right-R.left<200||R.bottom-R.top<150))return TRUE;GetWindowThreadProcessId(W,&P);if(P!=Q.Pid&&!Ours(P))return TRUE;Q.Found=W;return FALSE;},(LPARAM)&Q);return Q.Found;}
// Has it drawn anything? The window comes up black and stays so for a while. Only what is really its own on the screen counts;
// behind other windows there is nothing to see, so there it gets a few seconds.
static bool Drawing(HWND W,double For){
 RECT C;if(!GetClientRect(W,&C)||C.right<16)return false;MapWindowPoints(W,nullptr,(POINT*)&C,2);const int w=480,h=270,q=15;static DWORD P[w*h];
 HDC D=GetDC(nullptr),M=CreateCompatibleDC(D);BITMAPINFO B{};B.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};void* Bits=nullptr;HBITMAP H=CreateDIBSection(D,&B,DIB_RGB_COLORS,&Bits,nullptr,0);bool Any=false;
 if(M&&H){HGDIOBJ Old=SelectObject(M,H);SetStretchBltMode(M,COLORONCOLOR);if(StretchBlt(M,0,0,w,h,D,C.left,C.top,C.right-C.left,C.bottom-C.top,SRCCOPY)){GdiFlush();memcpy(P,Bits,sizeof P);RECT Me{};if(!S.Hidden&&S.W)GetWindowRect(S.W,&Me);InflateRect(&Me,(C.right-C.left)*q/(2*w)+10,(C.bottom-C.top)*q/(2*h)+10);int N=0,White=0,All=0;
   for(int ty=0;ty<h;ty+=q)for(int tx=0;tx<w;tx+=q){const POINT At{C.left+(C.right-C.left)*(2*tx+q)/(2*w),C.top+(C.bottom-C.top)*(2*ty+q)/(2*h)};if(PtInRect(&Me,At)||GetAncestor(WindowFromPoint(At),GA_ROOT)!=W)continue;
    for(int y=ty;y<ty+q;y++)for(int x=tx;x<tx+q;x++){const DWORD V=P[y*w+x];const int r=V>>16&255,g=V>>8&255,b=V&255;All++;N+=std::max(r,std::max(g,b))>56;White+=r+g+b>750;}}
   Any=All>w*h/25?N>=40&&White<All*9/10:For>6;   // the menu comes out of the dark: a line of its text is enough
   }SelectObject(M,Old);}
 if(H)DeleteObject(H);DeleteDC(M);ReleaseDC(nullptr,D);return Any;
}
static void Front(HWND W){if(IsIconic(W))ShowWindow(W,SW_RESTORE);SetForegroundWindow(W);}
static bool Has(const wchar_t* Args,const wchar_t* Flag){   // -Flag as a word of its own, outside quotes or not
 const size_t N=wcslen(Flag);for(const wchar_t* P=Args;*P;P++)if((*P==L'-'||*P==L'/')&&(P==Args||P[-1]==L' '||P[-1]==L'"'||P[-1]==L'\t')&&!_wcsnicmp(P+1,Flag,N)&&(!P[N+1]||wcschr(L" \t=\"",P[N+1])))return true;return false;}
static wstring Value(const wchar_t* Args,const wchar_t* Key){int N=0;wstring V;if(LPWSTR* A=CommandLineToArgvW(GetCommandLineW(),&N)){const size_t L=wcslen(Key);for(int i=1;i<N;i++)if(!_wcsnicmp(A[i],Key,L))V=A[i]+L;LocalFree(A);}return V;}
static int Tell(const wstring& T,UINT K=MB_ICONERROR){return MessageBoxW(nullptr,T.c_str(),L"STAY LIT",K|MB_SETFOREGROUND);}
static wstring Hex(DWORD C){wchar_t B[64];swprintf_s(B,C>0xffff?L"0x%08X":L"%u",C);return B;}

static int Wait(DWORD Pid){   // the updater's copy of this program, run from a temporary folder while the game's files are replaced
 HANDLE P=OpenProcess(SYNCHRONIZE,FALSE,Pid);S.Installing=true;if(!P||!Open()){if(P)CloseHandle(P);return 0;}SetPropW(S.W,L"StayLitInstalling",HANDLE(1));
 while(MsgWaitForMultipleObjects(1,&P,FALSE,40,QS_ALLINPUT)!=WAIT_OBJECT_0){Pump();if(!S.Hidden){Paint();Show();}Sleep(12);}
 for(double A=Now();Now()-A<.5;Sleep(20)){Pump();Paint();Show();}Close(true);CloseHandle(P);return 0;
}
// The splash of an earlier click on this copy, or the one that stands while an update is put in.
static HWND OtherSplash(const wstring& Key,bool Updated){HWND W=nullptr;while((W=FindWindowExW(nullptr,W,Class,nullptr))!=nullptr)if(W!=S.W&&(GetPropW(W,Key.c_str())||(!Updated&&GetPropW(W,L"StayLitInstalling"))))return W;return nullptr;}

static bool There(const wstring& P){return GetFileAttributesW(P.c_str())!=INVALID_FILE_ATTRIBUTES;}
static wstring Thousands(long long N){wstring T=std::to_wstring(N);for(int i=int(T.size())-3;i>0;i-=3)T.insert(size_t(i),L",");return T;}
static ITaskbarList3* Bar=nullptr;
// Only for somebody who starts the game to play it: never in tests, never without the updater in this copy.
static bool MayUpdate(const wstring& Dir){
 int N=0;bool Ok=true;if(LPWSTR* A=CommandLineToArgvW(GetCommandLineW(),&N)){for(int i=1;i<N;i++)for(auto F:{L"Lit",L"Arena",L"userdir",L"abslog"})if((*A[i]==L'-'||*A[i]==L'/')&&!_wcsnicmp(A[i]+1,F,wcslen(F))&&_wcsnicmp(A[i]+1,L"LitLaunchLog=",13))Ok=false;LocalFree(A);}
 return Ok&&(There(Dir+L"StayLit\\Binaries\\Win64\\Tools\\StayUpdate.exe")||There(Dir+L".update\\journal.json"));}
// Lets the updater work and shows what it says. True: the new version is going in and starts by itself, this program has to leave.
static bool Update(const wstring& Dir,const wchar_t* Args){
 const wstring Up=Dir+L".update",Me=Up+L"\\StayUpdate.exe",Tool=Dir+L"StayLit\\Binaries\\Win64\\Tools\\StayUpdate.exe";CreateDirectoryW(Up.c_str(),nullptr);SetFileAttributesW(Up.c_str(),FILE_ATTRIBUTE_HIDDEN);
 const bool Cut=There(Up+L"\\journal.json");   // the power went while files changed places: the copy from then finishes it
 if(!(Cut&&There(Me))&&!CopyFileW(Tool.c_str(),Me.c_str(),FALSE)){Say(L"no updater",GetLastError());return false;}
 SECURITY_ATTRIBUTES Sa{sizeof Sa,nullptr,TRUE};HANDLE In=0,Out=0;if(!CreatePipe(&In,&Out,&Sa,0))return false;SetHandleInformation(In,HANDLE_FLAG_INHERIT,0);
 wstring Root=Dir;while(!Root.empty()&&Root.back()==L'\\')Root.pop_back();
 wstring Line=L"\""+Me+L"\" -launch "+std::to_wstring(GetCurrentProcessId())+L" \""+Root+L"\" "+Args;STARTUPINFOW U{sizeof U};U.dwFlags=STARTF_USESTDHANDLES;U.hStdOutput=Out;PROCESS_INFORMATION P{};
 const bool Ok=CreateProcessW(Me.c_str(),&Line[0],nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,Up.c_str(),&U,&P);CloseHandle(Out);if(!Ok){Say(L"updater does not start",GetLastError());CloseHandle(In);return false;}
 CloseHandle(P.hThread);AllowSetForegroundWindow(P.dwProcessId);Say(L"looking for an update");if(Cut)S.Line=L"Finishing the update...";
 string Text;bool Leave=false,Stop=false,Going=false;double Heard=Now();
 while(!Leave&&!Stop){
  MsgWaitForMultipleObjects(0,nullptr,FALSE,25,QS_ALLINPUT);Pump();if(!S.Hidden&&!IsIconic(S.W)){Paint();Show();}
  DWORD N=0;const bool Open=PeekNamedPipe(In,nullptr,0,nullptr,&N,nullptr)!=FALSE;
  if(Open&&N){char B[4096];DWORD R=0;if(ReadFile(In,B,std::min<DWORD>(N,sizeof B),&R,nullptr))Text.append(B,R);Heard=Now();}
  for(size_t E;!Leave&&!Stop&&(E=Text.find('\n'))!=string::npos;Text.erase(0,E+1)){
   char W[16]="",V[32]="";long long A=0,Z=1;sscanf_s(Text.substr(0,E).c_str(),"%15s %lld %lld %31s",W,16,&A,&Z,V,32);const string K=W;const int Pct=int(A*100/std::max(1ll,Z));const wstring Of=Thousands(A/1000000)+L" of "+Thousands(Z/1000000)+L" MB";
   static string Was;if(K!=Was){Was=K;Say((L"updater: "+wstring(K.begin(),K.end())).c_str());}
   if(K=="GET"){Going=true;if(*V)S.Line=L"Downloading "+wstring(V,V+strlen(V));S.Part=Z>1?float(double(A)/Z):0;S.Right=Z>1?std::to_wstring(Pct)+L"%":L"";S.More=Z>1?Of+L"    /    Esc plays the version you have":L"";}
   else if(K=="VERIFY"){Going=true;S.Line=L"Checking the download...";S.Part=-1;S.Right=S.More=L"";}
   else if(K=="UNPACK"){Going=true;S.Line=L"Unpacking the update";S.Part=float(double(A)/std::max(1ll,Z));S.Right=std::to_wstring(Pct)+L"%";S.More=L"The game opens by itself when it is done.";}
   else if(K=="SWAP")Leave=true;
   else if(K=="NONE"||K=="BUSY"||K=="FAIL")Stop=true;
   if(Bar){if(S.Part>=0&&Going)Bar->SetProgressValue(S.W,ULONGLONG(S.Part*1000),1000);else Bar->SetProgressState(S.W,TBPF_INDETERMINATE);}
  }
  if(!Open&&!Leave)Stop=true;                                                                 // it ended without a word
  if(S.Skip&&!Leave&&!Stop){Say(L"Esc");Stop=true;TerminateProcess(P.hProcess,1);}             // what is loaded so far stays for the next time
  if(!Leave&&!Stop&&Now()-Heard>(Going?150:5)){Say(L"updater does not answer");Stop=true;TerminateProcess(P.hProcess,1);}
 }
 CloseHandle(In);CloseHandle(P.hProcess);
 if(Leave){S.Line=L"Installing the update...";S.More=L"The game opens by itself when it is done.";S.Right=L"";S.Part=-1;AllowSetForegroundWindow(ASFW_ANY);   // the updater's own splash takes over
  for(double A=Now();Now()-A<2;Sleep(10)){Pump();Paint();Show();HWND W=nullptr;while((W=FindWindowExW(nullptr,W,Class,nullptr))!=nullptr)if(W!=S.W&&IsWindowVisible(W)&&GetPropW(W,L"StayLitInstalling"))break;if(W)break;}
  Say(L"left to the updater");return true;}
 S.Updating=S.Skip=false;S.Part=-1;S.Since=Now();Paint();Show();return false;
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
 QueryPerformanceFrequency(&Hz);QueryPerformanceCounter(&T0);SetDllDirectoryW(L"");
 const wchar_t* Args=GetCommandLineW();{bool Q=false;while(*Args&&(Q||(*Args!=L' '&&*Args!=L'\t'))){if(*Args==L'"')Q=!Q;Args++;}while(*Args==L' '||*Args==L'\t')Args++;}
 if(wstring F=Value(Args,L"-LitLaunchLog=");!F.empty())Log=_wfsopen(F.c_str(),L"a",_SH_DENYNO);
 if(wstring I=Value(Args,L"-LitInstalling=");!I.empty())return Wait(wcstoul(I.c_str(),nullptr,10));
 wstring Dir(4096,0);Dir.resize(GetModuleFileNameW(nullptr,&Dir[0],4096));Dir.resize(Dir.find_last_of(L'\\')+1);Exe=Dir+L"StayLit\\Binaries\\Win64\\StayLit.exe";
 bool Quiet=false;for(auto F:{L"LobbyServer",L"NullRHI",L"RenderOffscreen",L"unattended",L"nosplash"})Quiet|=Has(Args,F);
 HANDLE Mine=nullptr;wstring Key;
 if(!Quiet){
  unsigned long long H=14695981039346656037ull;for(wchar_t C:Dir)H=(H^towlower(C))*1099511628211ull;wchar_t B[64];swprintf_s(B,L"StayLit-%016llx",H);Key=B;
  Mine=CreateMutexW(nullptr,FALSE,(L"Local\\"+Key).c_str());
  // Somebody was first: bring what they started to the front. Neither splash nor window means it is just closing: wait for that.
  for(double A=Now();;){const DWORD R=Mine?WaitForSingleObject(Mine,0):WAIT_OBJECT_0;
   if(HWND W=OtherSplash(Key,Has(Args,L"LitUpdated"))){DWORD P;GetWindowThreadProcessId(W,&P);AllowSetForegroundWindow(P);DWORD_PTR X;SendMessageTimeoutW(W,Again,0,0,SMTO_ABORTIFHUNG,500,&X);SetForegroundWindow(W);Say(L"second start: splash brought to the front");return 0;}
   if(HWND W=GameWindow()){Front(W);Say(L"second start: game brought to the front");return 0;}
   if(R==WAIT_OBJECT_0||R==WAIT_ABANDONED)break;
   if(Now()-A>20){Tell(L"Stay Lit is still closing. Wait a moment, then start it again.",MB_ICONINFORMATION);return 0;}Sleep(60);}
  S.Updating=MayUpdate(Dir);S.Line=L"Checking for updates...";
  if(!Open())Say(L"no splash");else{SetPropW(S.W,Key.c_str(),HANDLE(1));
   if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))&&SUCCEEDED(CoCreateInstance(CLSID_TaskbarList,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&Bar))))Bar->SetProgressState(S.W,TBPF_INDETERMINATE);
   if(S.Updating&&Update(Dir,Args)){Close(false);return 0;}}
  // What Unreal itself needs and Windows may lack
  for(auto Dll:{L"VCRUNTIME140.dll",L"VCRUNTIME140_1.dll",L"MSVCP140.dll"}){HMODULE M=LoadLibraryExW(Dll,nullptr,LOAD_LIBRARY_AS_DATAFILE|LOAD_LIBRARY_SEARCH_SYSTEM32);if(M){FreeLibrary(M);continue;}
   Close(false);if(Tell(L"Stay Lit needs the Microsoft Visual C++ runtime, and this PC does not have it.\n\nOpen Microsoft's download now? Install it, then start the game again.",MB_ICONINFORMATION|MB_OKCANCEL)==IDOK)ShellExecuteW(nullptr,L"open",L"https://aka.ms/vs/17/release/vc_redist.x64.exe",nullptr,nullptr,SW_SHOWNORMAL);return 1;}
 }
 // Same line as Unreal's own starter: the program, the project, then whatever we were given. Our splash stands in for Unreal's.
 wstring Line=L"\""+Exe+L"\" StayLit "+(S.W?L"-nosplash ":L"")+Args;STARTUPINFOW U{sizeof U};PROCESS_INFORMATION P{};
 if(!CreateProcessW(Exe.c_str(),&Line[0],nullptr,nullptr,FALSE,0,nullptr,nullptr,&U,&P)){const DWORD E=GetLastError();Close(false);Say(L"no start",E);
  if(!Quiet){wchar_t* M=nullptr;FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,E,0,(LPWSTR)&M,0,nullptr);Tell(L"The game could not be started.\n\n"+wstring(M?M:L"")+L"\n"+Exe+L"\n\nIf the file is missing, a virus scanner may have taken it. Install Stay Lit again from github.com/jthy10/stay-lit/releases.");}return int(E?E:1);}
 CloseHandle(P.hThread);AllowSetForegroundWindow(P.dwProcessId);Say(L"game started",P.dwProcessId);
 if(S.W){
  if(Bar)Bar->SetProgressState(S.W,TBPF_INDETERMINATE);
  double Seen=-1,Look=0,Busy=0;int Drawn=0;bool Ended=false;
  while(!Ended){
   Ended=MsgWaitForMultipleObjects(1,&P.hProcess,FALSE,30,QS_ALLINPUT)==WAIT_OBJECT_0;Pump();if(Ended)break;
   if(!S.Hidden&&!IsIconic(S.W)){Paint();Show();}
   if(Now()>Look){Look=Now()+(Seen<0?.03:.1);
    if(HWND W=GameWindow(P.dwProcessId)){
     if(Seen<0){Seen=Now();Say(L"game window");}
     HWND F=GetForegroundWindow();DWORD Pid=0;if(F)GetWindowThreadProcessId(F,&Pid);const bool Here=!F||F==S.W||Pid==P.dwProcessId;
     // Stay above it while it is black: it goes full screen in its own time, so ask again and again. Not over anything else the player went to.
     {const BOOL Ok=SetWindowPos(S.W,Here?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);if(Here)SetWindowPos(S.W,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
     if(Log){static int Was=-1;RECT Q;GetWindowRect(S.W,&Q);const int Is=(WindowFromPoint({(Q.left+Q.right)/2,(Q.top+Q.bottom)/2})==S.W)|(Ok?2:0)|(GetWindowLongW(W,GWL_EXSTYLE)&WS_EX_TOPMOST?4:0)|(Here?8:0)|(IsHungAppWindow(W)?16:0);if(Is!=Was)Say(L"on top 1, set 2, game topmost 4, here 8, hung 16:",Was=Is);}}
     // three looks in a row, and not the first moment, when the screen still holds what was there before
     Drawn=Now()-Seen>.4&&Drawing(W,Now()-Seen)?Drawn+1:0;if(IsHungAppWindow(W))Busy=Now();   // still loading hard, however long that takes
     if(Drawn>=3||Now()-std::max(Seen,Busy)>20){Say(L"game draws",Now()-Seen);if(Here)Front(W);break;}}}
   Sleep(8);
  }
  if(Bar){Bar->SetProgressState(S.W,TBPF_NOPROGRESS);Bar->Release();}Close(!Ended);
  if(Ended){DWORD C=0;GetExitCodeProcess(P.hProcess,&C);Say(L"game ended while starting",C);
   if(C){wstring Tale=Dir+L"StayLit\\Saved\\Logs\\StayLit.log";Tell(L"Stay Lit closed while it was starting (code "+Hex(C)+L").\n\nStart it once more. If it happens again, update the driver of your graphics card and restart the PC."+(GetFileAttributesW(Tale.c_str())==INVALID_FILE_ATTRIBUTES?L"":L"\n\nWhat went wrong is written in\n"+Tale));}
   return int(C);}
 }
 WaitForSingleObject(P.hProcess,INFINITE);DWORD C=0;GetExitCodeProcess(P.hProcess,&C);Say(L"game ended",C);return int(C);
}
