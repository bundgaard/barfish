//
// Created by david on 2025-12-09.
//

#pragma once
#include <d2d1.h>
#include <dwrite.h>
#include <dwmapi.h>
#include <windows.h>
#include <windowsx.h>

#include <memory>
#include <stdexcept>
#include <vector>

namespace barfish
{
    constexpr wchar_t CLASS_NAME[] = L"foo_window";

    enum class MouseButton
    {
        None,
        Left,
        Middle,
        Right
    };

    class foo_window
    {
    public:
        foo_window()
        {
            WNDCLASSEX wc{};
            wc.cbSize = sizeof(wc);
            wc.hbrBackground = reinterpret_cast<HBRUSH>((COLOR_WINDOW + 1));
            wc.lpszClassName = CLASS_NAME;
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
            wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
            wc.hInstance = GetModuleHandle(nullptr);
            wc.lpfnWndProc = FooProc;
            wc.style = CS_HREDRAW | CS_VREDRAW;

            if (!RegisterClassEx(&wc))
            {
                if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
                {
                    throw std::runtime_error("foo_window failed register class");
                }
            }
        }

        HWND GetHandle() const { return _handle; }

        virtual ~foo_window()
        {
            if (_handle)
            {
                DestroyWindow(_handle);
            }
        }

        void Show(int width, int height)
        {
            RECT rct{0, 0, width, height};
            AdjustWindowRect(&rct, WS_OVERLAPPEDWINDOW, FALSE);
            HWND hwnd = CreateWindow(CLASS_NAME, L"", WS_OVERLAPPEDWINDOW,
                                     CW_USEDEFAULT, CW_USEDEFAULT,
                                     (rct.right - rct.left), (rct.bottom - rct.top ),
                                     nullptr, nullptr, GetModuleHandle(nullptr), this);
            if (!hwnd)
            {
                throw std::runtime_error("foo_window failed create window");
            }
            // Should check for version, but meh
            DWORD useLightTheme = 1;
            DWORD useLightThemeSize = sizeof(useLightTheme);

            RegGetValue(HKEY_CURRENT_USER, LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
                        L"AppsUseLightTheme", RRF_RT_DWORD, nullptr, &useLightTheme, &useLightThemeSize);
            if (useLightTheme == 0)
            {
                INT useImmersive = 1;
                DwmSetWindowAttribute(GetHandle(), DWMWA_USE_IMMERSIVE_DARK_MODE, &useImmersive, sizeof(INT));
            }
            OnBefore();

            ShowWindow(hwnd, SW_SHOW);
            UpdateWindow(hwnd);
        }

        void CreateTimer(UINT_PTR timer_id, int elapsed_ms) const
        {
            SetTimer(_handle, timer_id, elapsed_ms, nullptr);
        }

        void RemoveTimer(UINT_PTR timer_id) const
        {
            KillTimer(_handle, timer_id);
        }

        virtual LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
        {
            switch (msg)
            {
            case WM_TIMER:
                {
                    OnTimer(static_cast<UINT_PTR>(wParam));
                }
                break;
            case WM_PAINT:
                {
                    PAINTSTRUCT ps{};
                    BeginPaint(_handle, &ps);
                    OnPaint();
                    EndPaint(_handle, &ps);
                }
                break;
            case WM_SETCURSOR:
                {
                    if (LOWORD(lParam) == HTCLIENT)
                    {
                        if (OnSetCursor())
                        {
                            return 1;
                        }
                    }
                    return DefWindowProc(_handle, msg, wParam, lParam);
                }
            case WM_WINDOWPOSCHANGED:
                {
                    const auto pos = reinterpret_cast<WINDOWPOS*>(lParam);
                    if (!pos || pos->flags & SWP_NOSIZE)
                    {
                        return 0;
                    }

                    OnSize(pos->cx, pos->cy);
                }
                break;
            case WM_KEYDOWN:
                {
                    OnKeyDown(static_cast<int>(wParam));
                }
                break;
            case WM_KEYUP:
                {
                    OnKeyUp(static_cast<int>(wParam));
                }
                break;
            case WM_CHAR:
                {
                    OnChar(static_cast<wchar_t>(wParam));
                }
                break;
            case WM_MOUSEMOVE:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);

                    OnMouseMove(x, y);
                }
                break;
            case WM_MOUSEWHEEL:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                    OnMouseWheel(x, y, delta);
                }
                break;
            case WM_LBUTTONDOWN:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseDown(x, y, MouseButton::Left);
                }
                break;

            case WM_LBUTTONUP:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseUp(x, y, MouseButton::Left);
                }
                break;
            case WM_MBUTTONDOWN:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseDown(x, y, MouseButton::Middle);
                }
                break;

            case WM_MBUTTONUP:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseUp(x, y, MouseButton::Middle);
                }
                break;
            case WM_RBUTTONDOWN:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseDown(x, y, MouseButton::Right);
                }
                break;

            case WM_RBUTTONUP:
                {
                    const int x = GET_X_LPARAM(lParam);
                    const int y = GET_Y_LPARAM(lParam);
                    OnMouseUp(x, y, MouseButton::Right);
                }
                break;
            case WM_DESTROY:
                {
                    PostQuitMessage(0);
                }
                break;
            default:
                return DefWindowProc(_handle, msg, wParam, lParam);
            }
            return 0;
        }

        void ShownAsChild(HWND parent, int x, int y, int width, int height)
        {
            HWND hwnd = CreateWindow(CLASS_NAME, L"", WS_VISIBLE | WS_CHILD | WS_BORDER, x, y, width, height, parent,
                                     nullptr, GetModuleHandle(nullptr), this);
            if (!hwnd)
            {
                throw std::runtime_error("Failed to create child");
            }
            OnBefore();
        }

        static void Run()
        {
            MSG msg{};
            while (GetMessage(&msg, nullptr, 0, 0))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

    protected:
        virtual void OnTimer(UINT_PTR timer_id)
        {
        }

        virtual void OnPaint()
        {
        }

        virtual bool OnSetCursor()
        {
            return false;
        }

        virtual void OnSize(int width, int height)
        {
        }

        virtual void OnBefore()
        {
        }

        virtual void OnChar(wchar_t character)
        {
        }

        virtual void OnMouseMove(int x, int y)
        {
        }

        virtual void OnMouseDown(int x, int y, MouseButton button)
        {
        };

        virtual void OnMouseUp(int x, int y, MouseButton button)
        {
        }

        virtual void OnMouseWheel(int x, int y, int delta)
        {
        }

        virtual void OnKeyDown(int vkey)
        {
        }

        virtual void OnKeyUp(int vkey)
        {
        }

        HWND _handle{nullptr};

    private:
        static LRESULT CALLBACK FooProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
        {
            foo_window* self = nullptr;

            if (msg == WM_NCCREATE)
            {
                const auto lpcs = reinterpret_cast<CREATESTRUCT*>(lParam);
                self = static_cast<foo_window*>(lpcs->lpCreateParams);
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            }
            else
            {
                self = reinterpret_cast<foo_window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
            }

            if (self)
            {
                self->_handle = hwnd;
                return self->HandleMessage(msg, wParam, lParam);
            }

            return DefWindowProc(hwnd, msg, wParam, lParam);
        }
    };


    class foo_d2d_window : public foo_window
    {
    public:
        using foo_window::foo_window;

        void Create()
        {
            if (const auto hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory),
                                                  reinterpret_cast<void**>(&d2dFactory)); FAILED(hr))
            {
                throw std::runtime_error("failed to create d2d factory");
            }
        }

        ~foo_d2d_window() override
        {
            if (renderTarget)
            {
                renderTarget->Release();
                renderTarget = nullptr;
            }
            if (d2dFactory)
            {
                d2dFactory->Release();
                d2dFactory = nullptr;
            }
        }

        void Invalidate() const
        {
            InvalidateRect(GetHandle(), nullptr, FALSE);
        }

        [[nodiscard]] ID2D1RenderTarget* GetRenderTarget() const { return renderTarget; }
        [[nodiscard]] ID2D1Factory* GetD2dFactory() const { return d2dFactory; }

    protected:
        void OnSize(int width, int height) override
        {
            if (renderTarget)
            {
                RECT clientRect{};
                if (GetClientRect(GetHandle(), &clientRect))
                {
                    if (const auto hr = renderTarget->Resize(D2D1::SizeU(clientRect.right - clientRect.left,
                                                                         clientRect.bottom - clientRect.top));
                        SUCCEEDED(hr))
                    {
                        Invalidate();
                    }
                }
            }
        }

        void OnPaint() override
        {
            if (renderTarget)
            {
                renderTarget->BeginDraw();
                OnRender();
                if (renderTarget->EndDraw() == D2DERR_RECREATE_TARGET)
                {
                    // create d2d render
                    CreateDeviceResources();
                    Invalidate();
                }
            }
        }

        virtual void OnRender() = 0;

        void OnBefore() override
        {
            CreateDeviceResources();
        }

    private:
        void CreateDeviceResources()
        {
            if (d2dFactory)
            {
                RECT clientRect{};
                GetClientRect(GetHandle(), &clientRect);

                const auto renderProperties = D2D1::RenderTargetProperties();
                const auto hwndRenderProperties = D2D1::HwndRenderTargetProperties(
                    GetHandle(), D2D1::SizeU(clientRect.right - clientRect.left, clientRect.bottom - clientRect.top));
                if (const auto hr = d2dFactory->CreateHwndRenderTarget(renderProperties, hwndRenderProperties,
                                                                       &renderTarget); FAILED(hr))
                {
                    throw std::runtime_error("failed to create render target");
                }
            }
        }

        ID2D1Factory* d2dFactory{nullptr};
        ID2D1HwndRenderTarget* renderTarget{nullptr};
    };

    class Control
    {
    public:
        explicit Control(const D2D1_RECT_F& bounds) : _bounds(bounds)
        {
        }

        virtual ~Control() = default;

        [[nodiscard]] virtual bool HitTest(float x, float y) const
        {
            return x >= _bounds.left && x <= _bounds.left + _bounds.right &&
                y >= _bounds.top && y <= _bounds.top + _bounds.bottom;
        }

        virtual void OnMouseEnter() { _hovered = true; }
        virtual void OnMouseLeave() { _hovered = false; }

        virtual void OnMouseDown(float x, float y, MouseButton button)
        {
            _pressed = true;
            _button = button;
        }

        virtual void OnMouseUp(float x, float y, MouseButton button)
        {
            _pressed = false;
            _button = button;
        }

        virtual void OnMouseMove(float x, float y)
        {
            _mouseX = x;
            _mouseY = y;
        }

        void SetBounds(D2D1_RECT_F bounds) { _bounds = bounds; }
        [[nodiscard]] D2D1_RECT_F GetBounds() const { return _bounds; }

        void SetEnabled(bool value)
        {
            if (!_enabled != value)
            {
                _enabled = value;
            }
        }

        [[nodiscard]] bool IsHovered() const { return _hovered; }
        [[nodiscard]] bool IsPressed() const { return _pressed; }
        [[nodiscard]] bool IsEnabled() const { return _enabled; }

    private:
        D2D1_RECT_F _bounds{};
        float _mouseX{};
        float _mouseY{};
        bool _pressed{};
        MouseButton _button{MouseButton::None};
        bool _hovered{};
        bool _enabled{};
    };

    class Label : public Control
    {
    };

    class Button : public Control
    {
    };

    class ControlHost : public foo_d2d_window
    {
        using foo_d2d_window::foo_d2d_window;

        ~ControlHost() override
        {
            if (_dwriteFactory)
            {
                _dwriteFactory->Release();
                _dwriteFactory = nullptr;
            }
        }

        template <typename T, typename... Args>
        T* AddControl(Args&&... args)
        {
            auto ctrl = std::make_unique<T>(std::forward<Args>(args)...);
            T* ptr = ctrl.get();

            if constexpr (std::is_same_v<T, Label> || std::is_same_v<T, Button>)
            {
                EnsureDWrite();
                ptr->SetDWriteFactory(_dwriteFactory);
            }
            _controls.push_back(std::move(ctrl));
            return ptr;
        }

        void RemoveControl(Control* ctrl)
        {
            _controls.erase(std::remove_if(_controls.begin(), _controls.end(),
                                           [ctrl](const auto& c) { return c.get() == ctrl; }),
                            _controls.end());
        }

    protected:
        void EnsureDWrite()
        {
            if (!_dwriteFactory)
            {
                DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                    reinterpret_cast<IUnknown**>(&_dwriteFactory));
            }
        }

        void OnBefore() override
        {
            foo_d2d_window::OnBefore();
            EnsureDWrite();
        }

        void OnRender() override
        {
        }

    private:
        IDWriteFactory* _dwriteFactory{nullptr};
        std::vector<std::unique_ptr<Control>> _controls{};
    };
}
