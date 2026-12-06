#define _WIN32_WINNT 0x0601
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <windowsx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>
#include "QuickSort.h"

using namespace Gdiplus;

class Player {
    HWND window{};
    std::mt19937 random{std::random_device{}()};
    std::vector<int> initial, bars;
    std::vector<SortStep> trace;
    size_t frame{};
    float progress{};
    bool playing{}, single{};
    int speed = 1;
    ULONGLONG last{};
    static constexpr float width = 1100, height = 660;
    static constexpr std::array<int,4> duration{950, 500, 220, 90};
    const SortStep* current() const { return frame < trace.size() ? &trace[frame] : nullptr; }

    void reset(bool generate) {
        if (generate) {
            initial.resize(20);
            for (int& value : initial) value = std::uniform_int_distribution<int>(8,99)(random);
            trace = QuickSort(initial).steps;
        }
        bars = initial;
        frame = 0; progress = 0; playing = single = false;
    }
    void tick() {
        auto now = GetTickCount64();
        auto elapsed = now - last;
        last = now;
        if (!playing || !current()) return;
        progress += static_cast<float>(elapsed) / duration[speed];
        if (progress >= 1) {
            auto s = *current();
            if (s.swap) std::swap(bars[s.i], bars[s.j]);
            ++frame;
            progress = 0;
            if (single || !current()) playing = single = false;
        }
        InvalidateRect(window,nullptr,FALSE);
    }
    void action(int id) {
        if (id == 0 || id == 1) {
            if (!current()) reset(false);
            playing = id == 1 || !playing;
            single = id == 1;
            last = GetTickCount64();
        } else if (id == 2) speed = (speed+1)%4;
        else reset(id == 4);
        InvalidateRect(window,nullptr,FALSE);
    }
    static void label(Graphics& g, const std::wstring& s, float x, float y, float size,
                      Color c, const wchar_t* face = L"Microsoft YaHei UI", bool bold = false) {
        Font font(face,size,bold ? FontStyleBold : FontStyleRegular,UnitPixel);
        SolidBrush brush(c);
        g.DrawString(s.c_str(),-1,&font,PointF(x,y),&brush);
    }
    static void box(Graphics& g, float x, float y, float w, float h, Color c) {
        SolidBrush b(c); g.FillRectangle(&b,x,y,w,h);
    }
    static RectF button(int id) { return RectF(36.f + id*146.f,596.f,134.f,38.f); }
    void draw(Graphics& g) {
        Color bright(225,239,250), muted(146,161,188), aqua(68,228,219);
        LinearGradientBrush sky(Point(0,0),Point(750,640),Color(5,13,23),Color(27,26,64));
        g.FillRectangle(&sky,0,0,1100,660);
        label(g,L"排序算法可视化",34,31,16,aqua);
        label(g,L"快速排序",30,62,46,bright,L"Microsoft YaHei UI",true);
        label(g,L"QUICK SORT",36,131,15,muted,L"Consolas");
        label(g,L"平均 O(n log n)     /     20 个元素",36,165,16,bright);
        auto s = current();
        const wchar_t* description = L"排序完成";
        if (s) {
            switch (s->line) {
                case 2: description=L"检查当前区间是否需要排序"; break;
                case 3: description=L"取区间中间元素的值作为基准"; break;
                case 4: description=L"将两个指针放在区间两端"; break;
                case 5: description=L"检查两个指针是否已交错"; break;
                case 6: description=L"从左端查找大于或等于基准的元素"; break;
                case 7: description=L"从右端查找小于或等于基准的元素"; break;
                case 8: description=L"判断是否需要交换"; break;
                case 9: description=s->i==s->j ? L"两个指针重合，元素保持原位" : L"交换两个指针指向的元素"; break;
                case 10: description=L"左指针右移，右指针左移"; break;
                case 13: description=L"递归处理左侧区间"; break;
                case 14: description=L"递归处理右侧区间"; break;
            }
        }
        label(g,description,35,207,18,bright);
        box(g,704,21,360,334,Color(8,18,32));
        box(g,704,21,360,2,Color(40,89,105));
        label(g,L"QuickSort.cpp",722,31,15,muted,L"Consolas");
        for (int n=1;n<=static_cast<int>(QuickSort::code.size());++n) {
            float y=59.f+(n-1)*19.f;
            bool active=s && s->line==n;
            if (active) {
                box(g,705,y,358,19,Color(19,72,85));
                box(g,705,y,3,19,aqua);
            }
            label(g,std::to_wstring(n),716,y,14,active?aqua:muted,L"Consolas");
            label(g,QuickSort::code[n-1],748,y,15,active?Color::White:Color(190,200,232),L"Consolas");
        }
        float pitch=1028.f/bars.size();
        for (int i=0;i<static_cast<int>(bars.size());++i) {
            float slot=static_cast<float>(i);
            bool marked=s && ((s->line!=7 && s->i==i) || (s->line!=6 && s->j==i));
            if (s && s->swap) {
                float t=progress*progress*(3-2*progress);
                if (i==s->i) slot+=(s->j-s->i)*t;
                else if (i==s->j) slot+=(s->i-s->j)*t;
            }
            float x=36+(slot+.16f)*pitch, h=bars[i]*1.72f;
            Color top = !s ? aqua : marked ? Color(228,254,255) :
                Color(62+bars[i]*1.7,199-bars[i]*.8,240-bars[i]*.55);
            LinearGradientBrush fill(PointF(x,540-h),PointF(x,541),top,Color(36,48,98));
            g.FillRectangle(&fill,x,540-h,pitch*.68f,h);
            label(g,std::to_wstring(bars[i]),x+2,518-h,14,top,L"Consolas");
        }
        box(g,36,540,1028,1,Color(56,78,107));
        if (s && s->left<=s->right)
            box(g,36+s->left*pitch,546,(s->right-s->left+1)*pitch,2,aqua);
        label(g,s ? L"底线标记当前递归区间" : L"所有元素已按升序排列",36,555,14,muted);
        std::wstring controls[] = {playing?L"暂停":current()?L"播放":L"重新播放",L"单步",
            std::wstring(L"速度  ")+std::array<const wchar_t*,4>{L"慢",L"标准",L"快",L"极速"}[speed],
            L"回到开头",L"随机数据"};
        for (int k=0;k<5;++k) {
            auto r=button(k);
            box(g,r.X,r.Y,r.Width,r.Height,k==0?Color(29,101,110):Color(37,48,73));
            label(g,controls[k],r.X+14,r.Y+7,16,bright);
        }
        label(g,std::to_wstring(std::min(frame+1,trace.size()))+L" / "+std::to_wstring(trace.size()),
              931,604,16,muted,L"Consolas");
    }
    void paint(HDC dc) {
        RECT r; GetClientRect(window,&r);
        if (r.right>0 && r.bottom>0) {
            Bitmap buffer(r.right,r.bottom);
            Graphics g(&buffer);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            g.ScaleTransform(r.right/width,r.bottom/height);
            draw(g);
            Graphics screen(dc); screen.DrawImage(&buffer,0,0);
        }
    }
    static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
        auto* self=reinterpret_cast<Player*>(GetWindowLongPtr(hwnd,GWLP_USERDATA));
        if (msg==WM_NCCREATE) {
            self=static_cast<Player*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
            self->window=hwnd;
            SetWindowLongPtr(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProc(hwnd,msg,wp,lp);
        switch (msg) {
            case WM_TIMER: self->tick(); return 0;
            case WM_PAINT: {
                PAINTSTRUCT ps;
                self->paint(BeginPaint(hwnd,&ps));
                EndPaint(hwnd,&ps);
                return 0;
            }
            case WM_PRINTCLIENT: self->paint(reinterpret_cast<HDC>(wp)); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_KEYDOWN:
                if (wp==VK_SPACE || wp==VK_RIGHT) self->action(wp==VK_SPACE?0:1);
                return 0;
            case WM_LBUTTONDOWN: {
                RECT r; GetClientRect(hwnd,&r);
                float x=GET_X_LPARAM(lp)*width/r.right, y=GET_Y_LPARAM(lp)*height/r.bottom;
                for (int i=0;i<5;++i) if (button(i).Contains(x,y)) self->action(i);
                return 0;
            }
            case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProc(hwnd,msg,wp,lp);
    }
public:
    int run() {
        reset(true);
        auto instance=GetModuleHandle(nullptr);
        WNDCLASS wc{}; wc.lpfnWndProc=proc; wc.hInstance=instance;
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.lpszClassName=L"QuickSortPlayer";
        wc.style=CS_HREDRAW|CS_VREDRAW;
        RegisterClass(&wc);
        if (!CreateWindow(wc.lpszClassName,L"快速排序可视化",WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT,CW_USEDEFAULT,1100,700,nullptr,nullptr,instance,this)) return 1;
        ShowWindow(window,SW_SHOW);
        SetTimer(window,1,16,nullptr);
        MSG msg{};
        while (GetMessage(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessage(&msg); }
        return 0;
    }
};

int main() {
    SetProcessDPIAware();
    GdiplusStartupInput settings; ULONG_PTR token;
    if (GdiplusStartup(&token,&settings,nullptr)!=Ok) return 1;
    int status=Player().run();
    GdiplusShutdown(token);
    return status;
}
