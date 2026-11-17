#include "DebugUI.h"
#include "scenemanager.h"

std::vector<std::function<void(void)>> DebugUI::m_debugfunction;
static ImFont* s_fontTitle = nullptr;
static ImFont* s_fontMenu = nullptr;

void DebugUI::Init(ID3D11Device* device, ID3D11DeviceContext* context) 
{

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();

    io.Fonts->Clear();

    const char* fontPath = "C:\\Windows\\Fonts\\meiryo.ttc";

    ImFontConfig cfgUi;
    cfgUi.OversampleH = 3;
    cfgUi.OversampleV = 2;
    cfgUi.PixelSnapH = true;
    io.Fonts->AddFontFromFileTTF(
        fontPath,
        20.0f,
        &cfgUi,
        io.Fonts->GetGlyphRangesJapanese());

    ImFontConfig cfgMenu;
    cfgMenu.OversampleH = 3;
    cfgMenu.OversampleV = 2;
    cfgMenu.PixelSnapH = true;
    s_fontMenu = io.Fonts->AddFontFromFileTTF(
        fontPath,
        28.0f,
        &cfgMenu,
        io.Fonts->GetGlyphRangesJapanese());

    ImFontConfig cfgTitle;
    cfgTitle.OversampleH = 3;
    cfgTitle.OversampleV = 2;
    cfgTitle.PixelSnapH = true;
    s_fontTitle = io.Fonts->AddFontFromFileTTF(
        fontPath,
        56.0f,
        &cfgTitle,
        io.Fonts->GetGlyphRangesDefault());

    io.Fonts->Build();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(Application::GetWindow());
    ImGui_ImplDX11_Init(device, context);
}

ImFont* DebugUI::GetTitleFont()
{
    return s_fontTitle;
}

ImFont* DebugUI::GetMenuFont()
{
    return s_fontMenu;
}

void DebugUI::DisposeUI() {
    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

// ?f?o?b?O?\???????o?^
void DebugUI::RedistDebugFunction(std::function<void(void)> f) {
    m_debugfunction.push_back(std::move(f));
}

void DebugUI::BeginFrame() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void DebugUI::EndFrame() {
	if (SceneManager::GetCurrentSceneName() == "DojoScene") {
		ImGui::Begin("Debug Information");
		ImGuiIO& io = ImGui::GetIO();
		ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
		ImGui::End();
	}

	for (auto& f : m_debugfunction)
    {
        f();
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void DebugUI::Render() {
    BeginFrame();
    EndFrame();
}
