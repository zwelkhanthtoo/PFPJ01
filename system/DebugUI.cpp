#include "DebugUI.h"

std::vector<std::function<void(void)>> DebugUI::m_debugfunction;
static ImFont* s_fontTitle = nullptr;
static ImFont* s_fontMenu = nullptr;
static ImFont* s_fontHero = nullptr;
static ImFont* s_fontHint = nullptr;

static const char* FirstFont(std::initializer_list<const char*> paths)
{
    for (const char* path : paths) {
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
            return path;
        }
    }
    return *(paths.end() - 1);
}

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

    // Body text stays Meiryo. Menus and headings use Yu Mincho; both ship with Japanese Windows.
    // Without them, Meiryo Bold and then Meiryo stand in.
    const char* bodyPath = "C:\\Windows\\Fonts\\meiryo.ttc";
    const char* displayPath = FirstFont({
        "C:\\Windows\\Fonts\\yumindb.ttf",
        "C:\\Windows\\Fonts\\meiryob.ttc",
        bodyPath });

    // The built-in Japanese list lacks some kanji. A "?" in the text means one is missing: add it here.
    static ImVector<ImWchar> textRanges;
    ImFontGlyphRangesBuilder textGlyphs;
    textGlyphs.AddRanges(io.Fonts->GetGlyphRangesJapanese());
    textGlyphs.AddText(reinterpret_cast<const char*>(u8"屏"));
    textGlyphs.BuildRanges(&textRanges);

    ImFontConfig cfgUi;
    cfgUi.OversampleH = 3;
    cfgUi.OversampleV = 2;
    cfgUi.PixelSnapH = true;
    io.Fonts->AddFontFromFileTTF(
        bodyPath,
        20.0f,
        &cfgUi,
        textRanges.Data);

    ImFontConfig cfgMenu;
    cfgMenu.OversampleH = 3;
    cfgMenu.OversampleV = 2;
    cfgMenu.PixelSnapH = true;
    s_fontMenu = io.Fonts->AddFontFromFileTTF(
        displayPath,
        26.0f,
        &cfgMenu,
        textRanges.Data);

    // Large sizes only bake the characters they draw. All 2999 kanji would not fit in one texture.
    // A new heading needs its kanji added here.
    static ImVector<ImWchar> titleRanges;
    static ImVector<ImWchar> heroRanges;
    ImFontGlyphRangesBuilder titleGlyphs;
    titleGlyphs.AddRanges(io.Fonts->GetGlyphRangesDefault());
    titleGlyphs.AddText(reinterpret_cast<const char*>(u8"死角任務完了失敗"));
    titleGlyphs.BuildRanges(&titleRanges);
    ImFontGlyphRangesBuilder heroGlyphs;
    heroGlyphs.AddText(reinterpret_cast<const char*>(u8"死角"));
    heroGlyphs.BuildRanges(&heroRanges);

    ImFontConfig cfgTitle;
    cfgTitle.OversampleH = 2;
    cfgTitle.OversampleV = 2;
    cfgTitle.PixelSnapH = true;
    s_fontTitle = io.Fonts->AddFontFromFileTTF(
        displayPath,
        64.0f,
        &cfgTitle,
        titleRanges.Data);

    ImFontConfig cfgHero;
    cfgHero.OversampleH = 1;
    cfgHero.OversampleV = 1;
    s_fontHero = io.Fonts->AddFontFromFileTTF(
        displayPath,
        168.0f,
        &cfgHero,
        heroRanges.Data);

    // The large line of an instruction. Bold Meiryo stays readable over a dark scene.
    ImFontConfig cfgHint;
    cfgHint.OversampleH = 1;
    cfgHint.OversampleV = 1;
    cfgHint.PixelSnapH = true;
    s_fontHint = io.Fonts->AddFontFromFileTTF(
        FirstFont({ "C:\\Windows\\Fonts\\meiryob.ttc", bodyPath }),
        30.0f,
        &cfgHint,
        textRanges.Data);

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

ImFont* DebugUI::GetHeroFont()
{
    return s_fontHero;
}

ImFont* DebugUI::GetHintFont()
{
    return s_fontHint;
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
