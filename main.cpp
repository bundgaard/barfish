#define WIN32_LEAN_AND_MEAN
#include <barfish/Barfish.h>
#include <iostream>
#include <ostream>
#include <numbers>
namespace
{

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
                GetRenderTarget()->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Gold), &brush);
            }
        }

        void OnRender() override
        {
            auto* renderTarget = GetRenderTarget();
            if (renderTarget != nullptr)
            {
                const auto [width, height] = renderTarget->GetSize();
                const D2D1_POINT_2F center = {width / 2.0f, height / 2.0f};
                const auto radius = min(width, height) / 2.0f - 25;
                const auto pi = std::numbers::pi_v<float>;

                renderTarget->SetTransform(D2D1::IdentityMatrix());
                renderTarget->Clear(D2D1::ColorF(D2D1::ColorF::Black));

                // Center Dial pin
                renderTarget->FillEllipse(D2D1::Ellipse(center, 5, 5), brush);

                for (int i = 0; i < 12; i++) {
                    const float angle = i * 30.0f * pi / 180.0f - pi / 2;
                    float inner = (i % 3 == 0) ? radius - 20 : radius - 12;
                    D2D1_POINT_2F p1 = { center.x + cos(angle) * inner, center.y + sin(angle) * inner };
                    D2D1_POINT_2F p2 = { center.x + cos(angle) * radius, center.y + sin(angle) * radius };
                    brush->SetColor(D2D1::ColorF(0xe94560));
                    renderTarget->DrawLine(p1, p2, brush, (i % 3 == 0) ? 3.0f : 1.5f);
                }

                // Minute ticks
                for (int i = 0; i < 60; i++) {
                    if (i % 5 != 0) {
                        const float angle = i * 6.0f * pi / 180.0f - pi / 2;
                        D2D1_POINT_2F p1 = { center.x + cos(angle) * (radius - 6), center.y + sin(angle) * (radius - 6) };
                        D2D1_POINT_2F p2 = { center.x + cos(angle) * radius, center.y + sin(angle) * radius };
                        brush->SetColor(D2D1::ColorF(0x533483));
                        renderTarget->DrawLine(p1, p2, brush, 1.0f);
                    }
                }
                renderTarget->DrawEllipse(
                    D2D1::Ellipse(center, radius, radius),
                    brush);

            }
        }

        void OnMouseMove(int x, int y) override
        {
            auto* renderTarget = GetRenderTarget();
            if (renderTarget)
            {
                mouseX = x;
                mouseY = y;
                Invalidate();
            }
        }

    private:
        int mouseX{};
        int mouseY{};
        ID2D1SolidColorBrush* brush{nullptr};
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
