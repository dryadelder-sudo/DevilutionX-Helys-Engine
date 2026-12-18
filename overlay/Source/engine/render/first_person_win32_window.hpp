#pragma once

// SDL owns the host window/event loop. Vulkan targets a disabled, input-transparent
// native child, so CPU SDL and the Vulkan swapchain never target the same HWND.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <SDL_syswm.h>

namespace devilution::first_person {

class Win32DirectWindow {
public:
    HWND Get(SDL_Window *host)
    {
        if (!host) return nullptr;
        SDL_SysWMinfo info{};
        SDL_VERSION(&info.version);
        if (!SDL_GetWindowWMInfo(host, &info) || info.subsystem != SDL_SYSWM_WINDOWS) return nullptr;
        HWND parent=info.info.win.window;
        if (!IsWindow(parent) || IsIconic(parent) || !IsWindowVisible(parent)) return nullptr;
        // The caller must retire Vulkan before destroying/reparenting its HWND.
        // On host loss return no window; the caller resets the native context.
        if (child_ && (parent != parent_ || !IsWindow(child_))) return nullptr;
        RECT bounds{};
        if (!GetClientRect(parent, &bounds)) return nullptr;
        const int w=bounds.right-bounds.left, h=bounds.bottom-bounds.top;
        if (w<=0 || h<=0) return nullptr;
        if (!child_) {
            if (!Register()) return nullptr;
            child_=CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_NOPARENTNOTIFY,
                ClassName(), L"", WS_CHILD | WS_DISABLED | WS_CLIPSIBLINGS,
                0,0,w,h,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
            if (!child_) return nullptr;
            parent_=parent; width_=w; height_=h;
            ShowWindow(child_,SW_SHOWNOACTIVATE);
        } else if (w!=width_ || h!=height_) {
            if (!SetWindowPos(child_, HWND_TOP, 0,0,w,h,SWP_NOACTIVATE | SWP_NOOWNERZORDER))
                return nullptr;
            width_=w;height_=h;
        }
        return child_;
    }

    bool HostLost(SDL_Window *host) const
    {
        if (!child_) return false;
        if (!IsWindow(child_) || !host) return true;
        SDL_SysWMinfo info{};
        SDL_VERSION(&info.version);
        return !SDL_GetWindowWMInfo(host,&info) || info.subsystem != SDL_SYSWM_WINDOWS
            || info.info.win.window != parent_;
    }

    void Destroy()
    {
        if (child_ && IsWindow(child_)) DestroyWindow(child_);
        child_=parent_=nullptr;width_=height_=0;
    }
private:
    HWND child_=nullptr,parent_=nullptr;
    int width_=0,height_=0;
    static constexpr const wchar_t *ClassName() { return L"HelysVulkanDirectChild"; }
    static LRESULT CALLBACK Proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)
    {
        switch (msg) {
        case WM_NCHITTEST: return HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: ValidateRect(hwnd,nullptr); return 0;
        default: return DefWindowProcW(hwnd,msg,wp,lp);
        }
    }
    static bool Register()
    {
        WNDCLASSEXW wc{};
        wc.cbSize=sizeof(wc);wc.lpfnWndProc=Proc;wc.hInstance=GetModuleHandleW(nullptr);
        wc.lpszClassName=ClassName();
        return RegisterClassExW(&wc)!=0 || GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
    }
};

} // namespace devilution::first_person
