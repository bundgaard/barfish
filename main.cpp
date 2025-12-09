#define WIN32_LEAN_AND_MEAN
#include <barfish/Barfish.h>
#include <iostream>
#include <ostream>

namespace
{
    class Clock : public barfish::foo_d2d_window
    {
    public:
        using foo_d2d_window::foo_d2d_window;
        ~Clock() override = default;

    protected:
        void OnPaint() override
        {
            auto* renderTarget = GetRenderTarget();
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
