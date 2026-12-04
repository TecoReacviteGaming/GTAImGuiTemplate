#include <mod/amlmod.h>
#include <mod/flogger.h>

// macro to exclude ImGui rendering in-menu
//#define IMGUI_EXCLUDE_MENU
// macro to exclude ImGui rendering in-game
//#define IMGUI_EXCLUDE_GAME
// macro to include virtual keyboard (optional, can reduce lib size when not included)
#define IMGUI_SCREEN_KEYBOARD

#include <imgui/imgui_internal.h>
#include <imgui/backend/imgui_impl_renderware.h>
#include <imgui/glyph_ranges.h>
#ifdef IMGUI_SCREEN_KEYBOARD
#include <imgui/imgui_osk.h>
#endif

// AML PSDK
#include <aml-psdk/game_vc/plugin.h>
#include <aml-psdk/game_vc/Events.h>
#include <aml-psdk/game_vc/camera/Camera.h>
#include <aml-psdk/game_vc/base/Timer.h>

MYMOD(net.ocornut.teco.imGuiTemplate, VC ImGui Template, 1.0.0, ocornut & TecoReacvite)
BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.aml, 1.4.0)
END_DEPLIST()

// OWN vars
uintptr_t g_pGame = 0;
void* g_hGame = nullptr;
FLogger general_log("general.log");

char buf[256] = "";
ImGuiTextBuffer logBuf;
bool ScrollToBottom = false;

void AddGuiLog(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    logBuf.appendfv(fmt, args);
    logBuf.appendfv("\n", args);
    va_end(args);
    ScrollToBottom = true;
}

// ImGUI vars and funcs
static ImGuiContext* g_imguiCtx = NULL; RsGlobalType* RsGlobal = nullptr;
static uint8_t g_bFingerAsMouse = 0xFF; static char g_nClearMousePos = 0;
static bool g_bFingerOnUI[10] = {false}, g_bAllowGuiTouchOnMenu = false;
static ImFont* g_pDefaultFont = nullptr; static float g_fUIScale = 2.00f;
bool IsOverImGui(float x, float y)
{
    if (!g_imguiCtx) return false;
    for (int i = g_imguiCtx->Windows.Size - 1; i >= 0; --i)
    {
        ImGuiWindow* win = g_imguiCtx->Windows[i];
        if (!win || !win->Active || win->Hidden) continue;
        if (win->Flags & (ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs)) continue;
        const ImVec2 p = win->Pos, s = win->Size;
        if (x >= p.x && x < p.x + s.x && y >= p.y && y < p.y + s.y) return true;
    }
    return false;
}
void SetupImGui()
{
    // your setup ImGui code here
    ImGuiIO& io = ImGui::GetIO();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(g_fUIScale);
    ImGui::StyleColorsDark();
    
    ImFontConfig config;
    config.SizePixels = roundf(16.0f * g_fUIScale);
    g_pDefaultFont = io.Fonts->AddFontFromFileTTF("/system/fonts/SourceSansPro-Regular.ttf", config.SizePixels, NULL, wholeGlyphRanges);
    // ended here
}
void RenderImGui(bool bGuiInteraction)
{
    if (!g_imguiCtx) return;
    g_bAllowGuiTouchOnMenu = bGuiInteraction;
    ImGuiIO& io = ImGui::GetIO();
    
    ImGui_ImplRenderWare_NewFrame(); 
    ImGui::NewFrame();

#ifdef IMGUI_SCREEN_KEYBOARD
    ImGui::PushFont(g_pDefaultFont, 40.0f);
    ImGuiOSK::ProcessImGuiKeyboard();
    ImGui::PopFont();
#endif

    static bool bShowMetrics = false, bShowDemo = false;
    if (bShowMetrics) ImGui::ShowMetricsWindow();
    if (bShowDemo) ImGui::ShowDemoWindow(nullptr);

    // your render ImGui code here
    ImGui::SetNextWindowBgAlpha(0.92f);
    ImGui::SetNextWindowSizeConstraints(ImVec2(io.DisplaySize.x * 0.30f, io.DisplaySize.y * 0.60f), ImVec2(io.DisplaySize.x, io.DisplaySize.y));
    ImGui::SetNextWindowCollapsed(true, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("ImGui Template (SA)"))
    {
        ImGui::Text("ImGUI version: %s", ImGui::GetVersion());
        ImGui::Text("ImGUI FPS: %.2f", io.Framerate);
        ImGui::Checkbox("Debugger window", &bShowMetrics);
        ImGui::Checkbox("Demo window", &bShowDemo);

        ImGui::SeparatorText("Tabs for testing stuff (also tab test too)");
        if (ImGui::BeginTabBar("MyTabBar"))
        {
            if (ImGui::BeginTabItem("VirtualKeyboard test"))
            {
                ImGui::BeginChild("Scrolling", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() - 70.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
                ImGui::TextUnformatted(logBuf.begin());
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                if (ScrollToBottom)
                {
                    ImGui::SetScrollHereY(1.00f);
                    ScrollToBottom = false;
                }
                ImGui::EndChild();
                
                if (ImGui::Button("Push") && buf[0] != '\0')
                {
                    AddGuiLog("imgui-log: %s", buf);
                    memset(buf, 0, sizeof(buf));
                }
                
                ImGui::SameLine();
                if (ImGui::Button("Clear")) logBuf.clear();

                #ifdef IMGUI_SCREEN_KEYBOARD
                ImGui::SameLine();
                ImGui::PushItemWidth(io.DisplaySize.x * 0.12f);
                ImGui::InputText("##", buf, IM_ARRAYSIZE(buf));
                ImGui::PopItemWidth();
                
                ImGui::SameLine();
                ImGui::Text("%d/%d max", (int)std::strlen(buf), (int)sizeof(buf));
                #else
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(255/255.f, 0, 0, 255/255.f), "Please include ImGui Virtual Keyboard!");
                #endif
                
                ImGui::EndTabItem();
            }
        
            if (ImGui::BeginTabItem("Checkbox test"))
            {
                static bool bCheck1 = true, bCheck2 = true, bCheck3 = false;
                ImGui::Checkbox("Checkbox 1", &bCheck1);
                ImGui::Checkbox("Checkbox 2", &bCheck2);
                ImGui::Checkbox("Checkbox 3", &bCheck3);
                ImGui::EndTabItem();
            }
        
            if (ImGui::BeginTabItem("Slider test"))
            {
                static int nSlider = 37;
                ImGui::SliderInt("int slider", &nSlider, -50, 50);
                
                static float fSlider = -18.0f;
                ImGui::SliderFloat("float slider", &fSlider, -35.0f, 35.0f);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Color picker test"))
            {
                static float rgbColor[3] { 255/255.f, 0/255.f, 0/255.f };
                static float rgbaColor[4] { 0/255.f, 0/255.f, 255/255.f, 255/255.f };
                
                ImGui::ColorEdit3("RGB Color", rgbColor);
                ImGui::ColorEdit4("RGBA Color", rgbaColor);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Collapsing header test"))
            {
                if (ImGui::CollapsingHeader("Collapsed Header 1"))
                {
                    ImGui::Text("Header 1 content");
                }
                if (ImGui::CollapsingHeader("Collapsed Header 2"))
                {
                    ImGui::Text("Header 2 content");
                }
                if (ImGui::CollapsingHeader("Collapsed Header 3"))
                {
                    ImGui::Text("Header 3 content");
                }
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Button test"))
            {
                if (ImGui::Button("Button 1")) { ImGui::SameLine(); ImGui::Text("peekaboo!"); }
                if (ImGui::Button("Button 2")) { ImGui::SameLine(); ImGui::Text("peekaboo!"); }
                if (ImGui::Button("Button 3")) { ImGui::SameLine(); ImGui::Text("peekaboo!"); }
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }
    ImGui::End();
    // ended here
    
    ImGui::EndFrame(); ImGui::Render();
    ImGui_ImplRenderWare_RenderDrawData(ImGui::GetDrawData());
    
    if (g_nClearMousePos > 0 && --g_nClearMousePos == 0)
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
}

// hooks
DECL_HOOKv(TouchEvent, int actionType, int trackNum, int x, int y)
{
    if (!g_imguiCtx || trackNum < 0 || trackNum >= 10)
    {
        TouchEvent(actionType, trackNum, x, y);
        return;
    }
    
    ImGuiIO& io = ImGui::GetIO();

    switch (actionType)
    {
        case 1: // touch release
        {
            if (g_bFingerAsMouse == trackNum)
            {
                g_nClearMousePos = 3;
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMouseButtonEvent(0, false);
                g_bFingerAsMouse = 0xFF;
            }
            break;
        }
        case 2: // touch push
        {
            const bool bCanUseUI = (CTimer::IsPaused() == g_bAllowGuiTouchOnMenu && TheCamera.GetScreenFadeStatus() != 2);
            g_bFingerOnUI[trackNum] = bCanUseUI && (io.WantTextInput || IsOverImGui((float)x, (float)y));
            if (g_bFingerOnUI[trackNum] && g_bFingerAsMouse == 0xFF)
            {
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMousePosEvent((float)x, (float)y);
                io.AddMouseButtonEvent(0, true);
                g_bFingerAsMouse = trackNum;
            }
            break;
        }
        case 3: // touch move
        {
            if (g_bFingerAsMouse == trackNum)
            {
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMousePosEvent((float)x, (float)y);
            }
            break;
        }
    }

    const bool swallow = g_bFingerOnUI[trackNum];
    if (actionType == 1) g_bFingerOnUI[trackNum] = false;
    if (!swallow) TouchEvent(actionType, trackNum, x, y);
}

// main
ON_MOD_LOAD()
{
    g_pGame = aml->GetLib("libGTAVC.so");
    g_hGame = aml->GetLibHandle("libGTAVC.so");
    
    if (!g_pGame || !g_hGame)
    {
        general_log.Error("Unsupported game, expected GTA VC game!");
        return;
    }
    SET_TO(RsGlobal, (RsGlobalType*)(g_pGame + BYBIT(0x714F08, 0x991C20)));
    
    // hooks
    HOOKSYM(TouchEvent, g_hGame, "_Z14AND_TouchEventiiii");
    Events::initRwEvent.after += []()
    {
        if (g_imguiCtx) return; g_imguiCtx = ImGui::CreateContext();
        ImGui_ImplRenderWare_Init(); SetupImGui();
    };
#ifndef IMGUI_EXCLUDE_GAME
    Events::drawingEvent.after += []()
    { RenderImGui(false); };
#endif
#ifndef IMGUI_EXCLUDE_MENU
    Events::menuDrawingEvent.after += [](CMenuManager* menu)
    { RenderImGui(true); };
#endif
    Events::shutdownRwEvent.before += []()
    {
        if (!g_imguiCtx) return; ImGui_ImplRenderWare_ShutDown();
        ImGui::DestroyContext(g_imguiCtx); g_imguiCtx = NULL;
    };
}
