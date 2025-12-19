#define WIN32_LEAN_AND_MEAN
#include <barfish/Barfish.h>
#include <iostream>
#include <ostream>
#include <numbers>
#include <audiopolicy.h>
namespace
{

    class AudioSessionNotificaton : public IAudioSessionNotification
    {
    public:
        HRESULT QueryInterface(const IID& riid, void** ppvObject) override;
        ULONG AddRef() override;
        ULONG Release() override;
        HRESULT OnSessionCreated(IAudioSessionControl* NewSession) override;
    private:

    };
    class Clock : public barfish::foo_d2d_window
    {
    public:
        using foo_d2d_window::foo_d2d_window;

        ~Clock() override
        {
            if (brush)
            {
                brush->Release();
                brush = nullptr;
            }
        }

    protected:
        void OnBefore() override
        {
            foo_d2d_window::OnBefore();
            if (GetRenderTarget())
            {
                if (const auto hr = GetRenderTarget()->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Gold), &brush);
                    FAILED(hr))
                {
                    return;
                }
                if (const auto hr = GetRenderTarget()->CreateSolidColorBrush(D2D1::ColorF(0xe94560), &brushTicks);
                    FAILED(hr))
                {
                    return;
                }
                if (const auto hr = GetRenderTarget()->CreateSolidColorBrush(D2D1::ColorF(0x533483), &brushOutline);
                    FAILED(hr))
                {
                    return;
                }
            }
            if (const auto hr = GetD2dFactory()->CreateStrokeStyle(
                D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_TRIANGLE), nullptr,
                0, &style); FAILED(hr))
            {
                return;
            }

            CreateTimer(100, 16);
        }

        void OnRender() override
        {
            auto* renderTarget = GetRenderTarget();
            if (renderTarget != nullptr)
            {
                const auto [width, height] = renderTarget->GetSize();
                const D2D1_POINT_2F center = {
                    width / 2.0f,
                    height / 2.0f
                };
                const auto radius = min(width, height) / 2.0f - 25;
                constexpr auto pi = std::numbers::pi_v<float>;

                renderTarget->SetTransform(D2D1::IdentityMatrix());
                renderTarget->Clear(D2D1::ColorF(D2D1::ColorF::Black));


                SYSTEMTIME time;
                GetLocalTime(&time);
                FILETIME ft{};
                GetSystemTimeAsFileTime(&ft);
                ULARGE_INTEGER uli{};
                uli.LowPart = ft.dwLowDateTime;
                uli.HighPart = ft.dwHighDateTime;

                const auto ms = static_cast<double>((uli.QuadPart / 10000) % 1000);

                const float secondAngle =(static_cast<float>(time.wSecond) + static_cast<float>(ms) / 1000.0f) * 6.0f * pi / 180.0f - pi / 2.0f;
                const float minuteAngle = (time.wMinute * 6.0f + static_cast<float>(time.wSecond) * 0.1f) * pi / 180.0f
                    - pi / 2.0f;
                const float hourAngle = (time.wHour % 12 * 30.0f + time.wMinute * 0.5f) * pi / 180.0f - pi / 2.0f;

                for (int i = 0; i < 12; i++)
                {
                    const float angle = i * 30.0f * pi / 180.0f - pi / 2;
                    const float inner = (i % 3 == 0) ? radius - 20 : radius - 12;
                    const D2D1_POINT_2F p1 = {center.x + cos(angle) * inner, center.y + sin(angle) * inner};
                    const D2D1_POINT_2F p2 = {center.x + cos(angle) * radius, center.y + sin(angle) * radius};

                    renderTarget->DrawLine(p1, p2, brushTicks, (i % 3 == 0) ? 3.0f : 1.5f);
                }

                // Minute ticks
                for (int i = 0; i < 60; i++)
                {
                    if (i % 5 != 0)
                    {
                        const float angle = i * 6.0f * pi / 180.0f - pi / 2;
                        const D2D1_POINT_2F p1 = {
                            center.x + cos(angle) * (radius - 6), center.y + sin(angle) * (radius - 6)
                        };
                        const D2D1_POINT_2F p2 = {center.x + cos(angle) * radius, center.y + sin(angle) * radius};
                        renderTarget->DrawLine(p1, p2, brushTicks, 1.0f);
                    }
                }

                const D2D1_POINT_2F hourEnd = {
                    center.x + cos(hourAngle) * radius * 0.5f,
                    center.y + sin(hourAngle) * radius * 0.5f
                };
                renderTarget->DrawLine(center, hourEnd, brush, 6.0f, style);

                const D2D1_POINT_2F minuteEnd = {
                    center.x + cos(minuteAngle) * radius * 0.75f,
                    center.y + sin(minuteAngle) * radius * 0.75f
                };
                renderTarget->DrawLine(center, minuteEnd, brush, 4.0f, style);
                const D2D1_POINT_2F secondEnd = {
                    center.x + cos(secondAngle) * radius * 0.85f,
                    center.y + sin(secondAngle) * radius * 0.85f
                };
                renderTarget->DrawLine(center, secondEnd, brush, 3.5f, style);

                // Cap
                auto old_brush = brush->GetColor();
                brush->SetColor(D2D1::ColorF(D2D1::ColorF::Purple));
                renderTarget->FillEllipse(D2D1::Ellipse(center, 5, 5), brush);
                brush->SetColor(old_brush);
                // Outer ring
                renderTarget->DrawEllipse(
                    D2D1::Ellipse(center, radius, radius),
                    brushOutline);
            }
        }

        void OnTimer(UINT_PTR timer_id) override
        {
            if (timer_id == 100)
            {
                Invalidate();
            }
        }

    private:
        ID2D1SolidColorBrush* brush{nullptr};
        ID2D1SolidColorBrush* brushTicks{nullptr};
        ID2D1SolidColorBrush* brushOutline{nullptr};
        ID2D1StrokeStyle* style{nullptr};
    };
}

int main()
{
    try
    {
        Clock win;
        win.Create();
        win.Show(512, 512);
        Clock::Run();
    }
    catch (const std::exception& ex)
    {
        std::cerr << ex.what() << std::endl;
    }
}
