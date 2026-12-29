#include "chart_renderer.h"

#include <cmath>
#include "../pine/ScriptIndicator.h"

void ChartRenderer::draw(
    ImDrawList* draw,
    const ImVec2& origin,
    const std::vector<Candle>& candles,
    const ChartView& view,
    const std::vector<std::unique_ptr<Indicator>>& indicators
)
{
    if (candles.empty()) return;
    if (view.max_price <= view.min_price) return;

    const float w = (float)view.width;
    const float h = (float)view.height;

    const size_t count = view.last_index - view.first_index;
    if (count == 0) return;

    const float x_step = w / (float)count;
    const float price_range = (float)(view.max_price - view.min_price);

    auto mapY = [&](double p) {
        return origin.y + h
            - (float)((p - view.min_price) / price_range) * h;
        };

    // ===================== CANDLES =====================
    for (size_t i = view.first_index; i < view.last_index; ++i)
    {
        const Candle& c = candles[i];
        const float x = origin.x + (float)(i - view.first_index) * x_step;

        float y_open = mapY(c.open);
        float y_close = mapY(c.close);
        float y_high = mapY(c.high);
        float y_low = mapY(c.low);

        ImU32 color = (c.close >= c.open)
            ? IM_COL32(0, 200, 0, 255)
            : IM_COL32(200, 0, 0, 255);

        // Wick
        draw->AddLine(
            { x, y_high },
            { x, y_low },
            color,
            1.0f
        );

        // Body
        draw->AddLine(
            { x, y_open },
            { x, y_close },
            color,
            2.0f
        );
    }

    // ===================== SCRIPT INDICATORS =====================
    for (const auto& ind : indicators)
    {
        if (!ind || !ind->visible)
            continue;

        auto* script = dynamic_cast<ScriptIndicator*>(ind.get());
        if (!script)
            continue;

        auto& vars = script->GetVM().vars;

        for (auto& [name, series] : vars)
        {
            if (series.size() <= view.last_index)
                continue;

            for (size_t i = view.first_index + 1; i < view.last_index; ++i)
            {
                double p0 = series[i - 1];
                double p1 = series[i];

                if (std::isnan(p0) || std::isnan(p1))
                    continue;

                float x0 = origin.x + (float)(i - 1 - view.first_index) * x_step;
                float x1 = origin.x + (float)(i - view.first_index) * x_step;

                draw->AddLine(
                    { x0, mapY(p0) },
                    { x1, mapY(p1) },
                    ind->color,
                    ind->thickness
                );
            }
        }
    }
}
