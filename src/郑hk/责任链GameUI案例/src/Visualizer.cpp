// 原生 Windows 窗口。绘制和离线 PNG 导出共用 draw()，事件由 C++ 责任链处理。
#include <windows.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <vector>
#include "Experiments.h"

namespace {
using namespace Gdiplus;
using namespace gameui;
constexpr int CW=960, CH=700;
constexpr int PRESET=100, ESCAPE=110, F2=111, WRONG=112, NOSTOP=113, TRACE=114;
UIState live{true,true,false,false};
ChainOrder order=normalOrder();
DispatchReport last;
bool hasReport=false, wrong=false, noStop=false, showTrace=false;
int pressCount=0;
HFONT controlFont=nullptr;
std::vector<HWND> controls;
HWND statusLabel=nullptr;

std::wstring wide(const std::string& s) {
    if(s.empty()) return {};
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);
    std::wstring r(n,L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),r.data(),n);
    return r;
}
void box(Graphics& g,float x,float y,float w,float h,Color fill,Color stroke=Color(0,0,0,0)) {
    SolidBrush b(fill); g.FillRectangle(&b,x,y,w,h);
    if(stroke.GetA()) { Pen p(stroke,1.0f);g.DrawRectangle(&p,x,y,w,h); }
}
void text(Graphics& g,const std::wstring& s,float x,float y,float w,float h,
          float size=20,Color color=Color(29,45,69),bool bold=false,bool center=false) {
    FontFamily ff(L"Microsoft YaHei");
    Font font(&ff,size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush brush(color);
    StringFormat format;
    format.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    g.DrawString(s.c_str(),-1,&font,RectF(x,y,w,h),&format,&brush);
}
void line(Graphics& g,float x1,float y1,float x2,float y2,Color color,float width=2) {
    Pen pen(color,width);g.DrawLine(&pen,x1,y1,x2,y2);
}
#include "VisualizerView.h"
void updateTitle(HWND h) {
    SetWindowTextW(h,L"GameUI");
    if(statusLabel) {
        std::wstring status=L"按键 × "+std::to_wstring(pressCount);
        SetWindowTextW(statusLabel,status.c_str());
    }
    InvalidateRect(h,nullptr,FALSE);
}
void send(HWND h,Key key) {
    last=noStop ? dispatchWithoutStop(order,{key},live):dispatch(order,{key},live);
    hasReport=true;++pressCount;updateTitle(h);
}
HWND button(HWND h,const wchar_t* label,int id,int x,int y,int w,DWORD style=BS_PUSHBUTTON) {
    auto b=CreateWindowW(L"BUTTON",label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,x,y,w,37,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);
    SendMessageW(b,WM_SETFONT,reinterpret_cast<WPARAM>(controlFont),TRUE);controls.push_back(b);return b;
}
void layout(HWND h) {
    RECT r;GetClientRect(h,&r);const int y=r.bottom-110;
    const int widths[]={140,110,110,100,100};
    int x=18;
    for(int i=0;i<5;++i) {MoveWindow(controls[i],x,y,widths[i],37,TRUE);x+=widths[i]+10;}
    MoveWindow(controls[5],r.right-238,y,108,37,TRUE);MoveWindow(controls[6],r.right-120,y,102,37,TRUE);
    MoveWindow(controls[7],18,y+50,195,37,TRUE);MoveWindow(controls[8],230,y+50,210,37,TRUE);
    MoveWindow(controls[9],455,y+50,145,37,TRUE);
    MoveWindow(statusLabel,650,y+48,std::max(200,static_cast<int>(r.right)-675),40,TRUE);
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        controlFont=CreateFontW(-18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei");
        button(h,L"弹窗与背包",PRESET,0,0,140);
        button(h,L"背包",PRESET+1,0,0,110);
        button(h,L"游戏",PRESET+2,0,0,110);
        button(h,L"暂停",PRESET+3,0,0,100);
        button(h,L"地图",PRESET+4,0,0,100);
        button(h,L"Esc",ESCAPE,0,0,108);button(h,L"F2",F2,0,0,102);
        button(h,L"交换优先级",WRONG,0,0,195,BS_AUTOCHECKBOX);
        button(h,L"处理后继续",NOSTOP,0,0,210,BS_AUTOCHECKBOX);
        button(h,L"调用记录",TRACE,0,0,145,BS_AUTOCHECKBOX);
        statusLabel=CreateWindowW(L"STATIC",L"",WS_VISIBLE|WS_CHILD,0,0,500,40,h,nullptr,nullptr,nullptr);
        SendMessageW(statusLabel,WM_SETFONT,reinterpret_cast<WPARAM>(controlFont),TRUE);
        layout(h);updateTitle(h);return 0;
    case WM_COMMAND: {
        const int id=LOWORD(wp);
        if(id>=PRESET && id<PRESET+5) {
            const UIState presets[]={{true,true,false,false},{false,true,false,false},{},{false,false,true,false},{false,false,false,true}};
            live=presets[id-PRESET];wrong=false;noStop=false;hasReport=false;pressCount=0;
            order=id==PRESET+4?mapOrder():normalOrder();
            SendMessageW(controls[7],BM_SETCHECK,BST_UNCHECKED,0);SendMessageW(controls[8],BM_SETCHECK,BST_UNCHECKED,0);
        } else if(id==ESCAPE) {send(h,Key::Escape);return 0;}
        else if(id==F2) {send(h,Key::F2);return 0;}
        else if(id==TRACE) {
            showTrace=SendMessageW(controls[9],BM_GETCHECK,0,0)==BST_CHECKED;
        } else if(id==WRONG || id==NOSTOP) {
            wrong=SendMessageW(controls[7],BM_GETCHECK,0,0)==BST_CHECKED;
            noStop=SendMessageW(controls[8],BM_GETCHECK,0,0)==BST_CHECKED;
            // 更改对照模式保留 UI 状态，但清除旧轨迹；重置场景可保证公平对照。
            const bool hasMap=std::find(order.begin(),order.end(),HandlerKind::Map)!=order.end();
            order=hasMap?mapOrder():normalOrder();
            if(wrong) std::swap(order[0],order[1]);
            hasReport=false;
        }
        updateTitle(h);return 0;
    }
    case WM_SIZE: if(!controls.empty()) layout(h);InvalidateRect(h,nullptr,FALSE);return 0;
    case WM_GETMINMAXINFO: {
        auto m=reinterpret_cast<MINMAXINFO*>(lp);m->ptMinTrackSize={916,750};return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
        HDC mem=CreateCompatibleDC(dc);HBITMAP bmp=CreateCompatibleBitmap(dc,r.right,r.bottom);
        auto old=SelectObject(mem,bmp);
        {
            Graphics g(mem);g.Clear(Color(244,244,244));
            float designWidth=showTrace?1280.0f:960.0f;
            float scale=std::min(r.right/designWidth,static_cast<float>(r.bottom-126)/CH);
            g.TranslateTransform((r.right-designWidth*scale)/2,((r.bottom-126)-CH*scale)/2);
            g.ScaleTransform(scale,scale);
            draw(g,live,order,hasReport?&last:nullptr,L"",noStop,wrong,showTrace);
        }
        BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,SRCCOPY);
        SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);EndPaint(h,&ps);return 0;
    }
    case WM_DESTROY: DeleteObject(controlFont);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
CLSID pngEncoder() {
    UINT count=0,size=0;GetImageEncodersSize(&count,&size);
    std::vector<unsigned char> buffer(size);auto info=reinterpret_cast<ImageCodecInfo*>(buffer.data());
    GetImageEncoders(count,size,info);
    for(UINT i=0;i<count;++i) if(std::wstring(info[i].MimeType)==L"image/png") return info[i].Clsid;
    throw std::runtime_error("PNG encoder unavailable");
}
void exportScenes(const std::filesystem::path& dir) {
    std::filesystem::create_directories(dir);const auto codec=pngEncoder();
    for(const auto& e:runExperiments()) for(bool before:{true,false}) {
        Bitmap bmp(960*2,700*2,PixelFormat32bppARGB);Graphics g(&bmp);g.ScaleTransform(2,2);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
        scene(g,before?e.report.before:e.report.after);
        const auto path=dir/(e.id+(before?"-before.png":"-after.png"));
        if(bmp.Save(path.c_str(),&codec,nullptr)!=Ok) throw std::runtime_error("PNG export failed");
    }
    Bitmap map(646*2,450*2,PixelFormat32bppARGB);Graphics g(&map);
    g.Clear(Color(0,0,0,0));g.ScaleTransform(2,2);g.TranslateTransform(-157,-126);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);dungeonMap(g);
    const auto detail=dir/"map-window.png";
    if(map.Save(detail.c_str(),&codec,nullptr)!=Ok) throw std::runtime_error("Map detail export failed");
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    GdiplusStartupInput input;ULONG_PTR token=0;if(GdiplusStartup(&token,&input,nullptr)!=Ok) return 1;
    int code=0,argc=0;wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    try {
        if(argc>1 && std::wstring(argv[1])==L"--export-scenes") {
            exportScenes(argc>2?std::filesystem::path(argv[2]):std::filesystem::path(L"pictures/results"));
        } else {
            SetProcessDPIAware();
            WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=L"GameUIChainDemo";
            wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
            RegisterClassW(&wc);
            RECT size{0,0,CW,CH+126};AdjustWindowRect(&size,WS_OVERLAPPEDWINDOW,FALSE);
            HWND h=CreateWindowW(wc.lpszClassName,L"GameUI 责任链演示",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
                CW_USEDEFAULT,CW_USEDEFAULT,size.right-size.left,size.bottom-size.top,nullptr,nullptr,instance,nullptr);
            if(!h) throw std::runtime_error("Cannot create window");
            ShowWindow(h,show);UpdateWindow(h);
            MSG msg;
            while(GetMessageW(&msg,nullptr,0,0)>0) {
                if(msg.message==WM_KEYDOWN && (msg.wParam==VK_ESCAPE || msg.wParam==VK_F2)) {
                    if(!(msg.lParam&(1LL<<30))) send(h,msg.wParam==VK_ESCAPE?Key::Escape:Key::F2);
                    continue; // 一次物理按下产生一个事件，忽略长按自动重复。
                }
                if(!IsDialogMessageW(h,&msg)) {TranslateMessage(&msg);DispatchMessageW(&msg);}
            }
            code=static_cast<int>(msg.wParam);
        }
    } catch(const std::exception&) {code=1;}
    LocalFree(argv);GdiplusShutdown(token);return code;
}
