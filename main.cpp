#define WIN32_LEAN_AND_MEAN
#include <stdexcept>
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <d2d1.h>
#include <dwrite.h>

#include <iostream>
#include <ostream>

namespace
{
    const wchar_t* CLASS_NAME = L"foo_window";

    class foo_window
    {
    public:
        enum class MouseButton
        {
            Left,
            Middle,
            Right
        };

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
            OnBefore();

            ShowWindow(hwnd, SW_SHOW);
            UpdateWindow(hwnd);
        }

        virtual LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
        {
            switch (msg)
            {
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

        void Run()
        {
            MSG msg{};
            while (GetMessage(&msg, nullptr, 0, 0))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

    protected:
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

    protected:
        void OnSize(int width, int height) override
        {
            if (renderTarget)
            {
                renderTarget->Resize(D2D1::SizeU(width, height));
            }
        }

        void OnMouseMove(int x, int y) override
        {
            if (renderTarget)
            {
                mouseX = x;
                mouseY = y;
                Invalidate();
            }
        }

        void OnBefore() override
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
                std::cout << "Canvas OnBefore" << std::endl;
            }
        }

        void OnPaint() override
        {
            if (renderTarget)
            {
                ID2D1SolidColorBrush* brush{nullptr};
                renderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Gold), &brush);

                renderTarget->BeginDraw();

                renderTarget->SetTransform(D2D1::IdentityMatrix());
                renderTarget->Clear(D2D1::ColorF(D2D1::ColorF::Black));
                renderTarget->FillEllipse(D2D1::Ellipse(D2D1::Point2F(mouseX, mouseY), 25.0f, 25.0f), brush);
                renderTarget->EndDraw();
                brush->Release();
                brush = nullptr;
            }
        }

    private:
        ID2D1Factory* d2dFactory{nullptr};
        ID2D1HwndRenderTarget* renderTarget{nullptr};
        int mouseX{};
        int mouseY{};
    };
}

int main()
{
    try
    {
        foo_window win;
        win.Show(512, 512);

        foo_d2d_window child;
        child.Create();
        child.ShownAsChild(win.GetHandle(), 10, 10, 200, 200);


        win.Run();
    }
    catch (const std::exception& ex)
    {
        std::cerr << ex.what() << std::endl;
    }
}
