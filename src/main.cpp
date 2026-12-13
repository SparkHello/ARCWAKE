#include "paint.hpp"

namespace {
Draw draw;
Audio sound;
Recorder rec;
Game game(sound,rec);
bool running=true,large=false,wantCapture=false;
RECT smallRect{};
HWND window=nullptr;
void resizeWindow(HWND w){
    MONITORINFO info{sizeof(MONITORINFO)};
    GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&info);
    RECT r=info.rcMonitor;
    if(!large){
        GetWindowRect(w,&smallRect);
        int size=min((r.right-r.left)/16,(r.bottom-r.top)/9);
        int x=r.left+(r.right-r.left-size*16)/2,y=r.top+(r.bottom-r.top-size*9)/2;
        SetWindowLongPtrW(w,GWL_STYLE,WS_POPUP|WS_VISIBLE);
        SetWindowPos(w,nullptr,x,y,size*16,size*9,SWP_FRAMECHANGED|SWP_NOZORDER);
    }else{
        SetWindowLongPtrW(w,GWL_STYLE,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_VISIBLE);
        auto& r=smallRect;SetWindowPos(w,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOZORDER);
    }
    large=!large;
}
void pointMouse(HWND w,LPARAM l){
    RECT r{};GetClientRect(w,&r);
    game.input.mouse={GET_X_LPARAM(l)*W/max(1L,r.right),GET_Y_LPARAM(l)*H/max(1L,r.bottom)};
}
LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM k,LPARAM l){
    switch(msg){
        case WM_CLOSE:running=false;return 0;
        case WM_DESTROY:running=false;PostQuitMessage(0);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_KILLFOCUS:
            game.focus=false;game.input.clear();game.pause();rec.log("blur");return 0;
        case WM_SETFOCUS:game.focus=true;rec.log("focus");return 0;
        case WM_KEYDOWN:
            if(l&0x40000000)return 0;
            if(k==VK_F9)wantCapture=true;
            else if(k==VK_F11)resizeWindow(w);
            else if(k==VK_ESCAPE&&game.scene==Scene::Title)running=false;
            else game.press(int(k));
            return 0;
        case WM_KEYUP:if(k<256)game.input.held[k]=false;return 0;
        case WM_MOUSEMOVE:
            pointMouse(w,l);
            if(game.scene==Scene::Play)game.aimMouse=true;
            return 0;
        case WM_LBUTTONDOWN:
            pointMouse(w,l);game.click(false);if(game.input.mouseHeld)SetCapture(w);return 0;
        case WM_LBUTTONUP:game.input.mouseHeld=false;if(GetCapture()==w)ReleaseCapture();return 0;
        case WM_RBUTTONDOWN:pointMouse(w,l);game.click(true);return 0;
        case WM_CAPTURECHANGED:game.input.mouseHeld=false;return 0;
        case WM_SETCURSOR:
            if(LOWORD(l)==HTCLIENT){
                if(game.scene==Scene::Play&&!game.hover())SetCursor(nullptr);
                else SetCursor(LoadCursorW(nullptr,game.hover()?IDC_HAND:IDC_ARROW));
                return TRUE;}
            break;
    }
    return DefWindowProcW(w,msg,k,l);
}
struct FramePacer{
    HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_ALL_ACCESS);
    ~FramePacer(){if(timer)CloseHandle(timer);}
    void until(double target){
        double remaining=target-clockSec();
        if(remaining>.0006&&timer){
            LARGE_INTEGER t;t.QuadPart=-LONGLONG((remaining-.00036)*1e7);
            SetWaitableTimer(timer,&t,0,nullptr,nullptr,FALSE);
            WaitForSingleObject(timer,48);
        }else if(remaining>.002)std::this_thread::sleep_for(std::chrono::duration<double>(remaining-.001));
        while(clockSec()<target)YieldProcessor();
    }
};
void initWindow(HINSTANCE instance){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.hInstance=instance;wc.lpfnWndProc=procedure;
    wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpszClassName=L"ArcwakeGameWnd";
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));wc.hIconSm=wc.hIcon;
    if(!RegisterClassExW(&wc))throw std::runtime_error("Window class failed");
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    const DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    int areaWidth=work.right-work.left,areaHeight=work.bottom-work.top;
    int scale=clamp(min((areaWidth-56)/16,(areaHeight-110)/9),40,120);
    if(scale>=80&&scale<100)scale=80;
    if(scale>=100&&scale<120)scale=100;
    RECT r{0,0,scale*16,scale*9};AdjustWindowRectExForDpi(&r,style,FALSE,0,GetDpiForSystem());
    int w=r.right-r.left,h=r.bottom-r.top;
    window=CreateWindowExW(0,wc.lpszClassName,L"ARCWAKE  |  弧光潮汐",style,
        work.left+(areaWidth-w)/2,work.top+(areaHeight-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if(!window)throw std::runtime_error("CreateWindowEx");
    // This window contains no text fields. Keep game bindings out of IME composition.
    ImmAssociateContext(window,nullptr);
    draw.init(window);sound.init();
    Art(draw,game).render();rec.present(draw,0,int(game.scene));
    ShowWindow(window,SW_SHOWNORMAL);UpdateWindow(window);
}
void loop(){
    FramePacer pace;
    double last=clockSec(),deadline=last,caption=0,accum=0;
    constexpr double step=1./120.;
    wstring title;
    while(running){
        MSG m{};
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_QUIT)running=false;
            TranslateMessage(&m);DispatchMessageW(&m);}
        if(!running)break;
        if(wantCapture){
            wantCapture=false;
            if(rec.on){
                bool ok=rec.stop(draw,sound);
                game.say(ok?L"录像已保存":L"封装失败，检查录制日志");
            }else if(!rec.start(draw,sound))game.say(L"无法启动录制，检查 FFmpeg");
            deadline=last=clockSec();caption=0;
        }
        double now=clockSec(),realStep=now-last;last=now;
        accum+=min(.10,realStep);
        while(accum>=step){game.tick(float(step));accum-=step;}
        if(now>=caption){
            auto s=game.status();
            if(s!=title){title=s;SetWindowTextW(window,title.c_str());}
            caption=now+.21;}
        if(!IsIconic(window)||rec.on){
            Art(draw,game).render();rec.present(draw,float(realStep),int(game.scene));}
        bool idle=IsIconic(window)||!game.focus;
        double hz=idle&&!rec.on?24:(draw.software?60:(game.scene==Scene::Play||rec.on?120:60));
        deadline+=1./hz;
        if(clockSec()>deadline+.022)deadline=clockSec();
        pace.until(deadline);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    wchar_t exeName[32768];GetModuleFileNameW(nullptr,exeName,DWORD(std::size(exeName)));
    fs::current_path(fs::path(exeName).parent_path());
    int argc=0;wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    for(int i=1;i<argc;i++)if(wstring(argv[i])==L"--take"&&i+1<argc){
        wstring s=argv[++i];
        for(auto ch:s)if(iswalnum(ch)||ch==L'_'||ch==L'-')rec.tag+=ch;
        rec.tag=rec.tag.substr(0,64);}
    LocalFree(argv);
    int code=0;
    try{
        fs::create_directories("build");
        note("ARCWAKE startup");initWindow(instance);loop();
        game.save();
    }catch(const std::exception& e){
        note(string("Fatal: ")+e.what());code=1;
        MessageBoxA(window,e.what(),"ARCWAKE",MB_ICONERROR);
    }
    if(rec.on)rec.stop(draw,sound);
    sound.shutdown();
    if(window)DestroyWindow(window);
    note("ARCWAKE exit");return code;
}
