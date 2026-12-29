// =======================================================================================
// =================================== main.cpp ==========================================
// ============================ FreeCharts – Engine Driven ================================
// =======================================================================================

// =======================================================================================
// ==================================== INCLUDES ==========================================
// =======================================================================================

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>
#include <windows.h>

#include <vector>
#include <fstream>
#include <string>
#include <cfloat>
#include <ctime>
#include <algorithm>
#include <cmath>
#include <memory>
#include <cstdint>

// ---- engine ----
#include "csv/csv_tick_reader.h"
#include "core/tick_aggregator.h"
#include "core/types.h"
#include "core/timeframe.h"

// ---- indicators ----
#include "indicators/Indicator.h"
#include "indicators/EMA.h"
#include "indicators/VIDYA.h"
#include "indicators/RSI.h"
#include "indicators/MACD.h"

// ---- pine ----
#include "scripting/F3CPEngine.h"
#include "indicators/F3CPIndicator.h"


// =======================================================================================
// ==================================== GLOBAL DATA =======================================
// =======================================================================================

constexpr int MAX_VISIBLE = 10000;
constexpr int MIN_VISIBLE = 1;
int visibleCandles = 200;   // start zoomed-in


static std::vector<Candle> candles;
static int64_t activeTF_ms = timeframe_to_ms(Timeframe::M1);
static std::vector<Tick> tickCache;
static uint64_t candleVersion = 0;
static uint64_t indicatorVersion = 0;
static bool showCustomTF = false;
static bool showF3CPEditor = false;
static char f3cpBuffer[32768] = { 0 };
static std::string f3cpCompileError;


static int  tfValue = 1;
static int  tfUnit = 1; // 0=s,1=m,2=h,3=d,4=w,5=mo,6=y
static int lastCandleCount = -1;


bool CompileF3CP(const std::string& src, F3CPEngine& engine, std::string& error)
{
    return engine.compile(src, error);
}




// ---- indicators ----
static std::vector<std::unique_ptr<Indicator>> indicators;

struct IndicatorUI
{
    // visibility
    bool visible = true;

    // visuals
    ImVec4 color = ImVec4(0.0f, 0.8f, 1.0f, 1.0f);
    float  thickness = 2.0f;

};

static std::vector<IndicatorUI> indicatorUI;



// =======================================================================================
// ================================= FILE DIALOG =========================================
// =======================================================================================

std::string OpenFileDialog(const char* filter)
{
    char filename[MAX_PATH] = "";

    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn))
        return filename;

    return "";
}

// =======================================================================================
// =============================== CSV → BIN ==============================================
// =======================================================================================

bool ConvertCSVToBin(
    const std::string& csvPath,
    const std::string& binPath,
    Timeframe tf)
{
    std::ofstream out(binPath, std::ios::binary);
    if (!out.is_open())
        return false;

    TickAggregator agg(tf);
    bool wrote = false;

    if (!read_tick_csv(csvPath,
        [&](const Tick& tick)
        {
            Candle c;
            if (agg.process_tick(tick, c))
            {
                out.write((char*)&c, sizeof(Candle));
                wrote = true;
            }
        }))
        return false;

        Candle last;
        if (agg.flush(last))
        {
            out.write((char*)&last, sizeof(Candle));
            wrote = true;
        }

        return wrote;
}

// =======================================================================================
// =============================== LOAD BIN ===============================================
// =======================================================================================

void LoadBin(const std::string& path)
{
    candles.clear();
    std::ifstream in(path, std::ios::binary);
    Candle c;
    while (in.read((char*)&c, sizeof(Candle)))
        candles.push_back(c);

    candleVersion++;   // 🔴 THIS WAS MISSING
}


// =======================================================================================
// =============================== TIME FORMAT ============================================
// =======================================================================================

std::string FormatTime(int64_t t_ms)
{
    time_t sec = (time_t)(t_ms / 1000);
    std::tm tmv{};

    if (localtime_s(&tmv, &sec) != 0)
        return "--:--";

    char buf[16];
    strftime(buf, sizeof(buf), "%H:%M", &tmv);
    return buf;
}

// =======================================================================================
// ==================================== MAIN ==============================================
// =======================================================================================
int64_t MakeTimestampMs(int d, int m, int y, int hh, int mm)
{
    std::tm t{};
    t.tm_mday = d;
    t.tm_mon = m - 1;      // months start at 0
    t.tm_year = y - 1900;   // years since 1900
    t.tm_hour = hh;
    t.tm_min = mm;
    t.tm_sec = 0;

    time_t sec = mktime(&t);
    if (sec <= 0)
        return -1;

    return int64_t(sec) * 1000LL;
}

int FindCandleByTime(const std::vector<Candle>& c, int64_t t)
{
    int lo = 0, hi = (int)c.size() - 1;

    while (lo <= hi)
    {
        int mid = (lo + hi) / 2;

        if (c[mid].timestamp < t)
            lo = mid + 1;
        else if (c[mid].timestamp > t)
            hi = mid - 1;
        else
            return mid;
    }

    return std::clamp(lo, 0, (int)c.size() - 1);
}





int main()
{
    // ===================================================================================
    // =============================== WINDOW INIT ========================================
    // ===================================================================================

    glfwInit();

    GLFWwindow* window =
        glfwCreateWindow(1200, 500, "FreeCharts", nullptr, nullptr);

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    // ===================================================================================
    // =============================== STATE ===============================================
    // ===================================================================================

    
    int   offset = 0;

    float yZoomFactor = 1.0f;
    bool  yDragging = false;
    float yDragStart = 0.0f;

    float xZoomFactor = 1.0f;
    bool  xDragging = false;
    float xDragStart = 0.0f;

    // ===================================================================================
    // =============================== MAIN LOOP ==========================================
    // ===================================================================================

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ===============================================================================
        // =============================== MENU BAR ======================================
        // ===============================================================================

        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("Import CSV"))
                {
                    std::string csv = OpenFileDialog("CSV Files\0*.csv\0");
                    if (!csv.empty())
                    {
                        std::string bin = csv + ".bin";
                        
                        tickCache.clear();

                        read_tick_csv(csv, [&](const Tick& t)
                            {
                                tickCache.push_back(t);
                            });

                        activeTF_ms = timeframe_to_ms(Timeframe::M1);
                        TickAggregator agg(activeTF_ms);


                        // build initial candles from cache
                        
                        candles.clear();

                        for (const Tick& t : tickCache)
                        {
                            Candle c;
                            if (agg.process_tick(t, c))
                                candles.push_back(c);
                        }

                        Candle last;
                        if (agg.flush(last))
                            candles.push_back(last);

                        offset = 0;
                        xZoomFactor = 1.0f;
                        
                        yZoomFactor = 1.0f;
                        candleVersion++;


                    }
                }

                if (ImGui::MenuItem("Load BIN"))
                {
                    std::string bin = OpenFileDialog("BIN Files\0*.bin\0");
                    if (!bin.empty())
                    {
                        LoadBin(bin);
                        xZoomFactor = 1.0f;
                       

                        offset = 0;
                        yZoomFactor = 1.0f;
                    }
                }

                


                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Indicators"))
            {
                if (ImGui::MenuItem("Add F3CP Script"))
                {
                    showF3CPEditor = true;
                }



                
                if (ImGui::MenuItem("EMA"))
                {
                    indicatorUI.emplace_back();

                    auto ema = std::make_unique<EMA>();
                    ema->length = 20;

                    indicators.push_back(std::move(ema));
                    indicatorVersion = -1;

                }

                if (ImGui::MenuItem("VIDYA"))
                {
                    indicatorUI.emplace_back();

                    auto vidya = std::make_unique<VIDYAIndicator>();
                    vidya->momentumLength = 14;
                    vidya->vidyaLength = 9;

                    indicators.push_back(std::move(vidya));
                    indicatorVersion = -1;

                }

                if (ImGui::MenuItem("RSI"))
                {
                    indicatorUI.emplace_back();
                    indicators.push_back(std::make_unique<RSIIndicator>());
                    indicatorVersion = -1;
                }

                if (ImGui::MenuItem("MACD"))
                {
                    indicatorUI.emplace_back();
                    indicators.push_back(std::make_unique<MACDIndicator>());
                    indicatorVersion = -1;
                }

                ImGui::EndMenu();
            }

            // =============================== TIMEFRAME MENU ===============================
            if (ImGui::BeginMenu("Timeframe"))
            {
                auto rebuildTF = [&](Timeframe tf)
                    {
                        int64_t tf_ms = timeframe_to_ms(tf);
                        if (activeTF_ms == tf_ms || tickCache.empty())
                            return;

                        activeTF_ms = tf_ms;

                        TickAggregator agg(activeTF_ms);
                        candles.clear();

                        for (const Tick& t : tickCache)
                        {
                            Candle c;
                            if (agg.process_tick(t, c))
                                candles.push_back(c);
                        }

                        Candle last;
                        if (agg.flush(last))
                            candles.push_back(last);

                        offset = 0;
                        xZoomFactor = 1.0f;
                        

                        candleVersion++;
                    };

                if (ImGui::MenuItem("1s"))  rebuildTF(Timeframe::S1);
                if (ImGui::MenuItem("5s"))  rebuildTF(Timeframe::S5);
                if (ImGui::MenuItem("15s")) rebuildTF(Timeframe::S15);
                if (ImGui::MenuItem("30s")) rebuildTF(Timeframe::S30);

                ImGui::Separator();

                if (ImGui::MenuItem("1m"))  rebuildTF(Timeframe::M1);
                if (ImGui::MenuItem("5m"))  rebuildTF(Timeframe::M5);
                if (ImGui::MenuItem("15m")) rebuildTF(Timeframe::M15);
                if (ImGui::MenuItem("30m")) rebuildTF(Timeframe::M30);

                ImGui::Separator();

                if (ImGui::MenuItem("1h"))  rebuildTF(Timeframe::H1);
                if (ImGui::MenuItem("4h"))  rebuildTF(Timeframe::H4);

                ImGui::Separator();

                if (ImGui::MenuItem("1d"))  rebuildTF(Timeframe::D1);

                ImGui::Separator();

                if (ImGui::MenuItem("Custom"))
                {
                    showCustomTF = true;
                }


                ImGui::EndMenu();
            }


            // =============================== DATE MENU ===============================
            if (ImGui::BeginMenu("Date"))
            {
                static int d = 1, m = 1, y = 2024;
                static int hh = 0, mm = 0;

                ImGui::InputInt("Day", &d);
                ImGui::InputInt("Month", &m);
                ImGui::InputInt("Year", &y);

                ImGui::Separator();

                ImGui::InputInt("Hour", &hh);
                ImGui::InputInt("Minute", &mm);

                if (ImGui::Button("Go") && !candles.empty())
                {
                    int64_t target = MakeTimestampMs(d, m, y, hh, mm);
                    if (target > 0)
                    {
                        int idx = FindCandleByTime(candles, target);

                        int visible = int(visibleCandles * xZoomFactor);
                        visible = std::clamp(visible, MIN_VISIBLE, (int)candles.size());

                        offset = idx - visible / 2;
                        offset = std::clamp(offset, 0, max(0, (int)candles.size() - visible));
                    }
                }


                ImGui::EndMenu();
            }

            ImGui::EndMainMenuBar();
        }

        if (showF3CPEditor)
        {
            ImGui::Begin("F3CP Script Editor", &showF3CPEditor);

            ImGui::Text(".f3cp indicator script");
            ImGui::Separator();

            ImGui::InputTextMultiline(
                "##f3cp",
                f3cpBuffer,
                sizeof(f3cpBuffer),
                ImVec2(-1, 300),
                ImGuiInputTextFlags_AllowTabInput
            );

            if (!f3cpCompileError.empty())
            {
                ImGui::TextColored(
                    ImVec4(1, 0.3f, 0.3f, 1),
                    "%s",
                    f3cpCompileError.c_str()
                );
            }

            ImGui::Separator();

            if (ImGui::Button("Compile & Add"))
            {
                f3cpCompileError.clear();

                try
                {
                    auto ind = std::make_unique<F3CPIndicator>();

                    if (CompileF3CP(std::string(f3cpBuffer), ind->Engine(), f3cpCompileError))
                    {
                        // Compilation succeeded
                        indicators.push_back(std::move(ind));
                        indicatorUI.emplace_back();
                        indicatorVersion = -1;
                        showF3CPEditor = false;
                    }
                    // If failed, f3cpCompileError is already set and will display
                }
                catch (const std::exception& e)
                {
                    f3cpCompileError = e.what();
                }
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel"))
                showF3CPEditor = false;

            ImGui::End();
        }




        if (showCustomTF)
        {
            ImGui::Begin("Custom Timeframe", &showCustomTF);

            ImGui::InputInt("Value", &tfValue);
            tfValue = max(1, tfValue);

            const char* units[] = { "Seconds", "Minutes", "Hours", "Days", "Weeks", "Months", "Years" };
            ImGui::Combo("Unit", &tfUnit, units, IM_ARRAYSIZE(units));

            if (ImGui::Button("Apply"))
            {
                int64_t ms = 0;

                switch (tfUnit)
                {
                case 0: ms = tfValue * 1000LL; break;
                case 1: ms = tfValue * 60000LL; break;
                case 2: ms = tfValue * 3600000LL; break;
                case 3: ms = tfValue * 86400000LL; break;
                case 4: ms = tfValue * 604800000LL; break;
                case 5: ms = tfValue * 2629800000LL; break;
                case 6: ms = tfValue * 31557600000LL; break;
                }

                // normalize (example: 67m → 1h7m internally still ms-based)
                activeTF_ms = ms;

                TickAggregator agg(activeTF_ms);
                candles.clear();

                for (const Tick& t : tickCache)
                {
                    Candle c;
                    if (agg.process_tick(t, c))
                        candles.push_back(c);
                }

                Candle last;
                if (agg.flush(last))
                    candles.push_back(last);

                candleVersion++;
                showCustomTF = false;
            }

            ImGui::End();
        }


        // ===============================================================================
        // =============================== INPUT ==========================================
        // ===============================================================================

        ImGuiIO& io = ImGui::GetIO();

        if (io.MouseWheel != 0.0f && !io.KeyCtrl && !candles.empty())
        {
            int visible = visibleCandles;
            visible -= int(io.MouseWheel * 50.0f);

            visible = std::clamp(visible, MIN_VISIBLE, MAX_VISIBLE);
            visible = min(visible, (int)candles.size());

            xZoomFactor = 1.0f;
            

        }




        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            offset--;

        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            offset++;

        offset = max(0, offset);

        // ===============================================================================
        // =============================== COMPUTE INDICATORS =============================
        // ===============================================================================


        // ===============================================================================
        // =============================== CHART WINDOW ===================================
        // ===============================================================================

        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);

        ImGui::Begin(
            "Chart",
            nullptr,
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus
        );

        if (candles.empty())
        {
            ImGui::TextDisabled("No data loaded.");
        }
        else
        {



            if (!candles.empty() && indicatorVersion != candleVersion)
            {
                
                if ((int)candles.size() != lastCandleCount)
                {
                    for (auto& ind : indicators)
                    {
                        ind->Init(candles);     // 🔥 REQUIRED
                        ind->Compute(candles);  // 🔥 then compute
                    }

                    lastCandleCount = (int)candles.size();
                }


                indicatorVersion = candleVersion;
            }


            ImDrawList* dl = ImGui::GetWindowDrawList();

            ImVec2 origin = ImGui::GetCursorScreenPos();
            ImVec2 size = ImGui::GetContentRegionAvail();

            float yAxisWidth = 60.0f;
            float xAxisHeight = 22.0f;

            ImVec2 chartPos =
            {
                origin.x + yAxisWidth,
                origin.y
            };

            ImVec2 chartSize =
            {
                size.x - yAxisWidth,
                size.y - xAxisHeight
            };

            // ===============================================================================
            // =============================== BACKGROUND =====================================
            // ===============================================================================

            dl->AddRectFilled(
                origin,
                { origin.x + size.x, origin.y + size.y },
                IM_COL32(20, 20, 20, 255));

            dl->AddRectFilled(
                chartPos,
                { chartPos.x + chartSize.x, chartPos.y + chartSize.y },
                IM_COL32(10, 10, 10, 255));

            // ===============================================================================
            // =============================== CANDLES ========================================
            // ===============================================================================

            if (!candles.empty())
            {
                int visible = int(visibleCandles * xZoomFactor);
                visible = std::clamp(visible, MIN_VISIBLE, (int)candles.size());


                visible = std::clamp(visible, MIN_VISIBLE, MAX_VISIBLE);
                visible = min(visible, (int)candles.size());

                visible = std::clamp(visible, MIN_VISIBLE, MAX_VISIBLE);


                offset = std::clamp(
                    offset,
                    0,
                    max(0, (int)candles.size() - visible)
                );


                double minP = DBL_MAX;
                double maxP = -DBL_MAX;

                for (int i = offset; i < offset + visible; i++)
                {
                    minP = min(minP, candles[i].low);
                    maxP = max(maxP, candles[i].high);
                }

                double center = (minP + maxP) * 0.5;
                double range = (maxP - minP) * yZoomFactor;
                if (range <= 0.00001) range = 1.0;

                minP = center - range * 0.5;
                maxP = center + range * 0.5;

                float cw = chartSize.x / visible;

                auto mapY = [&](double p)
                    {
                        return chartPos.y + chartSize.y
                            - float((p - minP) / (maxP - minP)) * chartSize.y;
                    };

                // ================= LAYER 1: CANDLES =================

                for (int i = 0; i < visible; i++)
                {
                    const Candle& c = candles[offset + i];
                    float x = chartPos.x + i * cw + cw * 0.5f;

                    float yO = mapY(c.open);
                    float yC = mapY(c.close);
                    float yH = mapY(c.high);
                    float yL = mapY(c.low);

                    ImU32 col =
                        (c.close >= c.open)
                        ? IM_COL32(0, 200, 0, 255)
                        : IM_COL32(200, 0, 0, 255);

                    dl->AddLine({ x, yH }, { x, yL }, col);
                    dl->AddRectFilled(
                        { x - cw * 0.3f, yO },
                        { x + cw * 0.3f, yC },
                        col);
                }

                // ================= LAYER 2: OVERLAY INDICATORS =================

               // 🔒 ensure UI and indicator vectors stay aligned
                if (indicatorUI.size() != indicators.size())
                    indicatorUI.resize(indicators.size());


                for (int indIdx = 0; indIdx < (int)indicators.size(); ++indIdx)
                {
                    Indicator* ind = indicators[indIdx].get();
                    IndicatorUI& ui = indicatorUI[indIdx];

                    if (!ui.visible)
                        continue;

                    // ---------- EMA ----------
                    if (auto* ema = dynamic_cast<EMA*>(ind))
                    {
                        auto plots = ema->Plots();
                        if (plots.empty() || !plots[0].values) continue;
                        const auto& v = *plots[0].values;
                        const int n = (int)v.size();

                        for (int i = 1; i < visible; ++i)
                        {
                            int a = offset + i - 1;
                            int b = offset + i;

                            if (a < 0 || b < 0) continue;
                            if (a >= n || b >= n) break;
                            if (std::isnan(v[a]) || std::isnan(v[b])) continue;

                            float x1 = chartPos.x + (i - 1) * cw + cw * 0.5f;
                            float x2 = chartPos.x + i * cw + cw * 0.5f;

                            dl->AddLine(
                                ImVec2(x1, mapY(v[a])),
                                ImVec2(x2, mapY(v[b])),
                                ImGui::ColorConvertFloat4ToU32(ui.color),
                                ui.thickness
                            );
                        }
                    }

                    // ---------- VIDYA ----------
                    else if (auto* vidya = dynamic_cast<VIDYAIndicator*>(ind))
                    {
                        auto plots = vidya->Plots();
                        if (plots.empty() || !plots[0].values) continue;
                        const auto& v = *plots[0].values;
                        const int n = (int)v.size();

                        for (int i = 1; i < visible; ++i)
                        {
                            int a = offset + i - 1;
                            int b = offset + i;

                            if (a < 0 || b < 0) continue;
                            if (a >= n || b >= n) break;
                            if (std::isnan(v[a]) || std::isnan(v[b])) continue;

                            float x1 = chartPos.x + (i - 1) * cw + cw * 0.5f;
                            float x2 = chartPos.x + i * cw + cw * 0.5f;

                            dl->AddLine(
                                ImVec2(x1, mapY(v[a])),
                                ImVec2(x2, mapY(v[b])),
                                ImGui::ColorConvertFloat4ToU32(ui.color),
                                ui.thickness
                            );
                        }
                    }
                    // ---------- F3CP ----------
                    else if (auto* f3cp = dynamic_cast<F3CPIndicator*>(ind))
                    {
                        auto plots = f3cp->Plots();
                        if (plots.empty() || !plots[0].values) continue;
                        const auto& v = *plots[0].values;
                        const int n = (int)v.size();

                        for (int i = 1; i < visible; ++i)
                        {
                            int a = offset + i - 1;
                            int b = offset + i;

                            if (a < 0 || b < 0) continue;
                            if (a >= n || b >= n) break;
                            if (std::isnan(v[a]) || std::isnan(v[b])) continue;

                            float x1 = chartPos.x + (i - 1) * cw + cw * 0.5f;
                            float x2 = chartPos.x + i * cw + cw * 0.5f;

                            dl->AddLine(
                                ImVec2(x1, mapY(v[a])),
                                ImVec2(x2, mapY(v[b])),
                                ImGui::ColorConvertFloat4ToU32(ui.color),
                                ui.thickness
                            );
                        }
                    }
                
                }

                
                
                // ================= LAYER 3: AXES =================

                constexpr int GRID_Y = 12;
                constexpr int GRID_X = 10;

                // --- horizontal price grid ---
                int targetLines = 12;
                double rawStep = (maxP - minP) / targetLines;

                double mag = pow(10.0, floor(log10(rawStep)));
                double step = ceil(rawStep / mag) * mag;

                double first = floor(minP / step) * step;

                for (double p = first; p <= maxP; p += step)
                {
                    float y = mapY(p);

                    dl->AddLine(
                        { chartPos.x, y },
                        { chartPos.x + chartSize.x, y },
                        IM_COL32(60, 60, 60, 80)
                    );

                    char buf[32];
                    sprintf_s(buf, "%.2f", p);

                    dl->AddText(
                        { origin.x + 5, y - 7 },
                        IM_COL32(200, 200, 200, 255),
                        buf
                    );
                }


                // --- vertical time grid ---
                for (int i = 0; i <= GRID_X; i++)
                {
                    int idx = offset + i * visible / GRID_X;
                    if (idx >= candles.size()) break;

                    float x = chartPos.x + i * chartSize.x / GRID_X;

                    dl->AddLine(
                        { x, chartPos.y },
                        { x, chartPos.y + chartSize.y },
                        IM_COL32(60, 60, 60, 80)
                    );

                    dl->AddText(
                        { x - 20, chartPos.y + chartSize.y + 2 },
                        IM_COL32(200, 200, 200, 255),
                        FormatTime(candles[idx].timestamp).c_str()
                    );
                }

                // ---- axis scaling ----
                if (io.KeyCtrl)
                {
                    // Y axis
                    if (ImGui::IsKeyPressed(ImGuiKey_Equal))   // Ctrl +
                        yZoomFactor *= 0.9f;

                    if (ImGui::IsKeyPressed(ImGuiKey_Minus))   // Ctrl -
                        yZoomFactor *= 1.1f;

                    // X axis
                    if (ImGui::IsKeyPressed(ImGuiKey_Z))
                        xZoomFactor *= 0.9f;

                    if (ImGui::IsKeyPressed(ImGuiKey_X))
                        xZoomFactor *= 1.1f;
                    xZoomFactor = std::clamp(xZoomFactor, 0.1f, 10.0f);


                }



                // ================= LAYER 4: CROSSHAIR =================

                ImVec2 m = io.MousePos;

                if (m.x >= chartPos.x && m.x <= chartPos.x + chartSize.x &&
                    m.y >= chartPos.y && m.y <= chartPos.y + chartSize.y)
                {
                    dl->AddLine(
                        { m.x, chartPos.y },
                        { m.x, chartPos.y + chartSize.y },
                        IM_COL32(120, 120, 120, 120));

                    dl->AddLine(
                        { chartPos.x, m.y },
                        { chartPos.x + chartSize.x, m.y },
                        IM_COL32(120, 120, 120, 120));

                    int idx =
                        offset +
                        int((m.x - chartPos.x) / cw);

                    idx = std::clamp(idx, 0, (int)candles.size() - 1);


                    if (idx >= offset && idx < offset + visible &&
                        idx < (int)candles.size())
                    {
                        double price =
                            minP +
                            (maxP - minP) *
                            (1.0 - (m.y - chartPos.y) / chartSize.y);

                        char pbuf[32];
                        sprintf_s(pbuf, "%.2f", price);

                        dl->AddText(
                            { origin.x + 6, m.y - 7 },
                            IM_COL32(255, 200, 0, 255),
                            pbuf);

                        dl->AddText(
                            { m.x - 20, chartPos.y + chartSize.y + 4 },
                            IM_COL32(0, 200, 255, 255),
                            FormatTime(candles[idx].timestamp).c_str());
                    }
                }
            }

        }
        ImGui::End();

        // ===================================================================================
// ======================= INDICATOR SETTINGS (ADVANCED) ===============================
// ===================================================================================
//
//  This panel is intentionally verbose and additive.
//  No existing logic is modified.
//  This window is optional UI-only control surface.
//
// ===================================================================================

        ImGui::Begin("Indicator Settings");

        if (indicatorUI.size() != indicators.size())
            indicatorUI.resize(indicators.size());

        for (int i = 0; i < indicators.size(); ++i)
        {
            ImGui::PushID(i);

            Indicator* ind = indicators[i].get();
            IndicatorUI& ui = indicatorUI[i];

            if (!ImGui::CollapsingHeader(ind->Name()))
            {
                ImGui::PopID();
                continue;
            }

            // ---------- visuals ----------
            ImGui::Checkbox("Visible", &ui.visible);
            ImGui::ColorEdit4("Color", (float*)&ui.color);
            ImGui::DragFloat("Thickness", &ui.thickness, 0.1f, 0.5f, 6.0f);

            // ---------- EMA ----------
            if (auto* ema = dynamic_cast<EMA*>(ind))
            {
                if (ImGui::DragInt("Length", &ema->length, 1, 1, 500))
                    indicatorVersion = -1;
            }

            // ---------- VIDYA ----------
            if (auto* vidya = dynamic_cast<VIDYAIndicator*>(ind))
            {
                if (ImGui::DragInt("VIDYA Length", &vidya->vidyaLength, 1, 1, 500))
                    indicatorVersion = -1;

                if (ImGui::DragInt("Momentum Length", &vidya->momentumLength, 1, 1, 500))
                    indicatorVersion = -1;
            }

            ImGui::Separator();
            ImGui::PopID();
        }

        ImGui::End();



        // ===================================================================================
        // =================== END INDICATOR SETTINGS (ADVANCED) ================================
        // ===================================================================================

        
        // ===============================================================================
        // =============================== FRAME ==========================================
        // ===============================================================================

        ImGui::Render();

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);

        glViewport(0, 0, w, h);
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // ===================================================================================
    // =============================== SHUTDOWN ===========================================
    // ===================================================================================

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}
