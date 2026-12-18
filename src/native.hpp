#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#define NTDDI_VERSION 0x0A000004
#include <windows.h>
#include <windowsx.h>
#include <d2d1.h>
#include <dwrite.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Microsoft::WRL::ComPtr;
using std::wstring;
using std::to_wstring;
using std::vector;
using std::clamp;
using Rect = D2D1_RECT_F;
using Point = D2D1_POINT_2F;
using Clock = std::chrono::steady_clock;
using Color = unsigned;
constexpr auto center = DWRITE_TEXT_ALIGNMENT_CENTER;
constexpr auto left = DWRITE_TEXT_ALIGNMENT_LEADING;
constexpr auto right = DWRITE_TEXT_ALIGNMENT_TRAILING;

inline Rect box(float x, float y, float width, float height) { return {x, y, x+width, y+height}; }
inline bool inside(Rect r, Point p) {
    return p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom;
}
inline Rect inset(Rect r, float d) { return {r.left+d, r.top+d, r.right-d, r.bottom-d}; }
inline Point middle(Rect r) { return {(r.left+r.right)/2, (r.top+r.bottom)/2}; }
inline fs::path appFolder() {
    wchar_t path[32768]{};
    GetModuleFileNameW(nullptr, path, std::size(path));
    return fs::path(path).parent_path();
}

inline fs::path dataFolder() {
    wchar_t local[MAX_PATH]{};
    DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA",local,MAX_PATH);
    if ((!size || size>=MAX_PATH) && FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, local))) return appFolder();
    auto folder = fs::path(local) / L"PixelDeck";
    std::error_code error;
    fs::create_directories(folder, error);
    return folder;
}

struct Preferences {
    fs::path path = dataFolder() / L"native.ini";
    const wchar_t* section;
    explicit Preferences(const wchar_t* name) : section(name) {}
    int read(const wchar_t* name, int fallback = 0) const {
        return GetPrivateProfileIntW(section, name, fallback, path.c_str());
    }
    bool save(const wchar_t* name, int value) const {
        return WritePrivateProfileStringW(section, name, to_wstring(value).c_str(), path.c_str());
    }
};

// Tài nguyên Direct2D gắn với cửa sổ, chỉ tạo lại khi thiết bị thay đổi.
class Window {
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1HwndRenderTarget> surface;
    ComPtr<IDWriteFactory> textFactory;
    ComPtr<ID2D1SolidColorBrush> brush;
    std::map<std::pair<Color,Color>,ComPtr<ID2D1LinearGradientBrush>> gradients;
    std::map<std::pair<int,int>,ComPtr<IDWriteTextFormat>> fonts;
    WINDOWPLACEMENT placement{};
    DWORD oldStyle = 0;
    bool mouseTracked = false;
    int minWidth = 740, minHeight = 510;
    bool begin() {
        if (surface) return true;
        RECT area{};
        GetClientRect(hwnd, &area);
        auto props = D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(area.right, area.bottom),
            vsync ? D2D1_PRESENT_OPTIONS_NONE : D2D1_PRESENT_OPTIONS_IMMEDIATELY);
        hardware = true;
        auto options = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE, D2D1::PixelFormat(),96,96);
        if (FAILED(factory->CreateHwndRenderTarget(options, props, &surface))) {
            hardware = false;
            options.type = D2D1_RENDER_TARGET_TYPE_DEFAULT;
            if (FAILED(factory->CreateHwndRenderTarget(options, props, &surface))) return false;
        }
        target=surface.Get();
        return SUCCEEDED(target->CreateSolidColorBrush(D2D1::ColorF(0u), &brush));
    }

    static LRESULT CALLBACK route(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
        auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            self->hwnd = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProcW(window, msg, wp, lp);
        return self->dispatch(msg,wp,lp);
    }
    LRESULT dispatch(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_GETMINMAXINFO: {
            int dpi = GetDpiForWindow(hwnd);
            reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {MulDiv(minWidth,dpi,96),MulDiv(minHeight,dpi,96)};
            return 0;
        }
        case WM_DPICHANGED: {
            RECT r = *reinterpret_cast<RECT*>(lp);
            SetWindowPos(hwnd, nullptr, r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE|SWP_NOZORDER);
            resize();
            return 0;
        }
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) resize();
            break;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd,&ps);
            if (!IsIconic(hwnd) && width > 0) render();
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            pointer = {GET_X_LPARAM(lp)/scale,GET_Y_LPARAM(lp)/scale};
            if (!mouseTracked) {
                TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT),TME_LEAVE,hwnd,0};
                mouseTracked = TrackMouseEvent(&tracking);
            }
            break;
        case WM_MOUSELEAVE:
            pointer = {-1,-1};
            mouseTracked = false;
            repaint();
            break;
        case WM_KEYDOWN:
            if (wp == VK_F11 && !customF11()) {
                if (!(lp & (1LL<<30))) toggleFullscreen();
                return 0;
            }
            break;
        case WM_SETCURSOR:
            if (LOWORD(lp)==HTCLIENT) {
                SetCursor(hidePointer() ? nullptr : LoadCursorW(nullptr, clickable() ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_DESTROY:
            running = false;
            PostQuitMessage(0);
            return 0;
        }
        return handle(msg,wp,lp);
    }
    void resize() {
        RECT rect{};
        GetClientRect(hwnd,&rect);
        if (rect.right <= 0 || rect.bottom <= 0) return;
        scale = logicalScale(float(rect.right),float(rect.bottom));
        width = rect.right/scale;
        height = rect.bottom/scale;
        if (surface && FAILED(surface->Resize(D2D1::SizeU(rect.right,rect.bottom)))) resetDevice();
        resized();
        repaint();
    }
protected:
    // Dùng trên một đối tượng vẽ riêng khi kết xuất menu lên bề mặt DXGI của trailer.
    bool attachOffscreen(ID2D1RenderTarget* canvas) {
        if (hwnd || !canvas) return false;
        target=canvas;
        return SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                       reinterpret_cast<IUnknown**>(textFactory.GetAddressOf()))) &&
               SUCCEEDED(canvas->CreateSolidColorBrush(D2D1::ColorF(0u),&brush));
    }
    IDWriteFactory* typeFactory() const { return textFactory.Get(); }
    ID2D1RenderTarget* target=nullptr;
    Point pointer{-1,-1};
    float width=0,height=0,scale=1;
    bool vsync=true, hardware=false, fullscreen=false;

    virtual float logicalScale(float, float) const { return GetDpiForWindow(hwnd)/96.f; }
    virtual void resized() {}
    virtual void discardImages() {}
    virtual bool clickable() const { return false; }
    virtual bool customF11() const { return false; }
    virtual bool hidePointer() const { return false; }
    virtual LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    virtual void draw() = 0;

    void resetDevice() {
        discardImages();
        gradients.clear();
        brush.Reset();
        target=nullptr;
        surface.Reset();
    }
    ID2D1SolidColorBrush* ink(Color color, float alpha=1) {
        brush->SetColor(D2D1::ColorF(color,alpha));
        return brush.Get();
    }
    void fill(Rect r, Color color, float radius=0, float alpha=1) {
        if (radius) target->FillRoundedRectangle(D2D1::RoundedRect(r,radius,radius), ink(color,alpha));
        else target->FillRectangle(r,ink(color,alpha));
    }
    void border(Rect r, Color color, float radius, float weight=1, float alpha=1) {
        target->DrawRoundedRectangle(D2D1::RoundedRect(r,radius,radius),ink(color,alpha),weight);
    }
    void line(Point from, Point to, Color color, float weight=1, float alpha=1) {
        target->DrawLine(from,to,ink(color,alpha),weight);
    }
    void circle(Point p, float radius, Color color, float alpha=1) {
        target->FillEllipse(D2D1::Ellipse(p,radius,radius),ink(color,alpha));
    }
    void gradient(Rect r, Color a, Color b, float radius=0, bool horizontal=false) {
        auto& paint = gradients[{a,b}];
        if (!paint) {
            D2D1_GRADIENT_STOP stops[] = {{0,D2D1::ColorF(a)},{1,D2D1::ColorF(b)}};
            ComPtr<ID2D1GradientStopCollection> colors;
            if (FAILED(target->CreateGradientStopCollection(stops,2,&colors)) ||
                FAILED(target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0,0},{0,1}),colors.Get(),&paint))) {
                fill(r,a,radius);
                return;
            }
        }
        paint->SetStartPoint({r.left,r.top});
        paint->SetEndPoint(horizontal ? Point{r.right,r.top} : Point{r.left,r.bottom});
        target->FillRoundedRectangle(D2D1::RoundedRect(r,radius,radius),paint.Get());
    }
    void text(Rect r, const wstring& label, int size, Color color, int weight=500,
              DWRITE_TEXT_ALIGNMENT align=center, float alpha=1) {
        if (label.empty()) return;
        auto& font = fonts[{size,weight}];
        if (!font) {
            const bool isSymbol = weight == 401;
            if (FAILED(textFactory->CreateTextFormat(isSymbol ? L"Segoe MDL2 Assets" : L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT(weight),
                    DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,float(size),L"vi-VN",&font))) return;
            font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER,0,0};
            ComPtr<IDWriteInlineObject> dots;
            textFactory->CreateEllipsisTrimmingSign(font.Get(),&dots);
            font->SetTrimming(&trimming,dots.Get());
        }
        font->SetTextAlignment(align);
        target->DrawText(label.data(),UINT32(label.size()),font.Get(),r,ink(color,alpha),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void icon(Rect r, wchar_t glyph, int size, Color color) {
        text(r,wstring(1,glyph),size,color,401);
    }
    void repaint() { if (hwnd) InvalidateRect(hwnd,nullptr,FALSE); }
    void toggleFullscreen() {
        if (!fullscreen) {
            placement.length = sizeof(placement);
            GetWindowPlacement(hwnd,&placement);
            MONITORINFO info{};
            info.cbSize = sizeof(info);
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST),&info);
            auto bounds = info.rcMonitor;
            oldStyle = GetWindowLongW(hwnd,GWL_STYLE);
            fullscreen = true;
            SetWindowLongW(hwnd,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN);
            SetWindowPos(hwnd,HWND_TOP,bounds.left,bounds.top,bounds.right-bounds.left,
                         bounds.bottom-bounds.top,SWP_FRAMECHANGED);
        } else {
            fullscreen=false;
            SetWindowLongW(hwnd,GWL_STYLE,oldStyle);
            SetWindowPlacement(hwnd,&placement);
            SetWindowPos(hwnd,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
        }
    }
public:
    HWND hwnd=nullptr;
    bool running=true;
    virtual ~Window() = default;
    bool open(const wchar_t* className, const wchar_t* title, int preferredWidth,int preferredHeight,
              int minimumWidth, int minimumHeight, int displayMode) {
        minWidth=minimumWidth;
        minHeight=minimumHeight;
        if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())) ||
            FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                reinterpret_cast<IUnknown**>(textFactory.GetAddressOf())))) return false;
        WNDCLASSW wc{};
        wc.lpszClassName=className;
        wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpfnWndProc=route;
        wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(1));
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        if (!RegisterClassW(&wc)) return false;
        RECT area{};
        SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int dpi=GetDpiForSystem();
        int w=std::min<int>(area.right-area.left,MulDiv(preferredWidth,dpi,96));
        int h=std::min<int>(area.bottom-area.top,MulDiv(preferredHeight,dpi,96));
        if (!CreateWindowW(className,title,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
                (area.left+area.right-w)/2,(area.top+area.bottom-h)/2,w,h,
                nullptr,nullptr,wc.hInstance,this)) return false;
        BOOL dark=TRUE;
        DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        COLORREF top=RGB(13,15,26);
        DwmSetWindowAttribute(hwnd,35,&top,sizeof(top));
        resize();
        ShowWindow(hwnd,displayMode);
        return true;
    }
    void render() {
        if (!begin()) {
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            return;
        }
        target->BeginDraw();
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale));
        target->Clear(D2D1::ColorF(0x0c0d16u));
        draw();
        if (FAILED(target->EndDraw())) {
            resetDevice();
            repaint();
        }
    }
};
