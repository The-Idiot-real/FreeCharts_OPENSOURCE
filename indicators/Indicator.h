#pragma once
#include <vector>
#include <cstdint>
#include <imgui.h>

#include "../core/types.h"

enum class PriceSource
{
    Close = 0,
    Open,
    High,
    Low,
    HL2,
    HLC3
};

// ===================== NEW =====================
struct IndicatorPlot
{
    const std::vector<double>* values = nullptr;
};
// ==============================================

class Indicator {
public:
    virtual ~Indicator() = default;

    virtual const char* Name() const = 0;

    // Called once when indicator is attached
    virtual void Init(const std::vector<Candle>& candles) {}

    // Called incrementally (FAST PATH)
    virtual void OnBar(const Candle&, int) {}

    // Fallback: full recompute (kept for compatibility)
    virtual void Compute(const std::vector<Candle>& candles) {
        for (int i = 0; i < (int)candles.size(); ++i)
            OnBar(candles[i], i);
    }

    // ===================== NEW =====================
    // Renderer queries indicator output through this
    virtual std::vector<IndicatorPlot> Plots() const = 0;
    // ==============================================

    // ===================== COMMON SETTINGS =====================

    bool visible = true;

    // Render style
    uint32_t color = 0xFFFFFFFF;   // ABGR (ImGui-compatible)
    float thickness = 2.0f;

    // Generic parameter (used by EMA, VIDYA, RSI)
    int length = 14;
};
