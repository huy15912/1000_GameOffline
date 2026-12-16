#pragma once
#include "../native.hpp"
#include "engine.hpp"

namespace rush {
// Tổng hợp các gói đến giữa hai khung hình. Chỉ giữ phần chưa cấp cho tick nào,
// không giữ phần đã cấp nhưng bị tường hoặc đĩa cản.
struct LabMotion{
    V pending{};
    int percent=60;
    void add(float dx,float dy){pending=pending+V{dx,dy};}
    V take(int remaining){
        V part=pending*(1.f/remaining);
        pending=remaining>1?pending-part:V{};
        return part;
    }
    static V target(V pad,V raw,int gain){
        return pad+raw*(gain/100.f);
    }
};

struct LabMouse{
    LabMotion motion;
    bool active=false,absoluteReady=false;
    POINT saved{},absolute{};
    RECT lock{};
    bool setup(HWND hwnd){
        // Chỉ nhận dữ liệu khi cửa sổ ở phía trước. Vẫn dùng thông điệp nút chuột thông thường.
        RAWINPUTDEVICE mouse{1,2,0,hwnd};
        return RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=FALSE;
    }
    void clear(){motion.pending={};absoluteReady=false;}
    bool center(HWND hwnd){
        if(GetForegroundWindow()!=hwnd||IsIconic(hwnd))return false;
        RECT r{};
        if(!GetClientRect(hwnd,&r)||r.right<=0||r.bottom<=0)return false;
        POINT p{r.right/2,r.bottom/2};
        if(!ClientToScreen(hwnd,&p))return false;
        RECT area{p.x,p.y,p.x+1,p.y+1};
        if(!ClipCursor(&area))return false;
        lock=area;
        SetCursor(nullptr);
        return true;
    }
    bool capture(HWND hwnd){
        if(active)return true;
        clear();
        if(!GetCursorPos(&saved)||!center(hwnd))return false;
        active=true;
        return true;
    }
    void release(HWND hwnd,bool restore){
        clear();
        if(!active)return;
        active=false;
        RECT current{};
        if(!GetClipCursor(&current)||EqualRect(&current,&lock)){
            ClipCursor(nullptr);
            if(restore&&GetForegroundWindow()==hwnd)SetCursorPos(saved.x,saved.y);
        }
        SetCursor(LoadCursorW(nullptr,IDC_ARROW));
    }
    ~LabMouse(){release(nullptr,false);}
    void packet(const RAWMOUSE& m){
        if(!active)return;
        if(!(m.usFlags&MOUSE_MOVE_ABSOLUTE)){
            absoluteReady=false;
            motion.add(float(m.lLastX),float(m.lLastY));
            return;
        }
        // Thiết bị báo tọa độ tuyệt đối cần hai mẫu trước khi tính được độ dời.
        bool multi=(m.usFlags&MOUSE_VIRTUAL_DESKTOP)!=0;
        POINT p{MulDiv(m.lLastX,GetSystemMetrics(multi?SM_CXVIRTUALSCREEN:SM_CXSCREEN),65535),
                MulDiv(m.lLastY,GetSystemMetrics(multi?SM_CYVIRTUALSCREEN:SM_CYSCREEN),65535)};
        if(absoluteReady)motion.add(float(p.x-absolute.x),float(p.y-absolute.y));
        absolute=p;absoluteReady=true;
    }
    void read(LPARAM data){
        if(!active)return;
        RAWINPUT input{};UINT size=sizeof(input);
        UINT n=GetRawInputData(reinterpret_cast<HRAWINPUT>(data),RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER));
        if(n!=UINT(-1)&&n>=sizeof(RAWINPUTHEADER)+sizeof(RAWMOUSE)&&input.header.dwType==RIM_TYPEMOUSE)
            packet(input.data.mouse);
    }
};
}
