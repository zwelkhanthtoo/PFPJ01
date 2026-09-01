#include	"CreditScene.h"
#include	"NightHall.h"
#include	"NightLight.h"
#include	"MenuUi.h"
#include	"../system/imgui/imgui.h"
#include	"../system/Inputmanager.h"
#include	"../system/scenemanager.h"
#include	"../system/renderer.h"
#include	"../system/BoxDrawer.h"
#include	"../system/DebugUI.h"
#include	"../Application.h"
#include	<dinput.h>

void CreditScene::init() 
{
	BoxDrawerInit();
	m_camera.SetPosition(Vector3(0.0f, 10.0f, -38.0f));
	m_camera.SetLookat(Vector3(0.0f, 2.0f, 1.0f));
	m_camera.SetUP(Vector3(0.0f, 1.0f, 0.0f));
	m_camera.Init();
}

void CreditScene::update(uint64_t deltatime) 
{
	Renderer::SetClearColor(0.03f, 0.035f, 0.08f);
	m_camera.Update();

	auto& input = CInputManager::GetInstance();
	if (input.IsKeyTriggered(DIK_ESCAPE) ||
		input.IsKeyTriggered(DIK_RETURN) ||
		input.IsKeyTriggered(DIK_NUMPADENTER)) {
		SceneManager::Request("TitleScene");
	}
}

void CreditScene::draw(uint64_t deltatime) 
{
	ApplyTitleLight();
	m_camera.Draw();
	DrawNightHall();

	const float panelW = 640.0f;
	const float panelH = 380.0f;
	float panelX = (static_cast<float>(Application::GetWidth()) - panelW) * 0.5f;
	float panelY = static_cast<float>(Application::GetHeight()) * 0.42f;

	ImGui::SetNextWindowPos(ImVec2(panelX, panelY), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ImVec2(panelW, panelH), ImGuiCond_Always);
	ImGui::Begin("##CreditsMenu", nullptr,
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoMove);

	if (ImFont* titleFont = DebugUI::GetTitleFont()) {
		ImGui::PushFont(titleFont);
	}
	MenuDrawCentered("SHUSAKU", ImVec4(0.95f, 0.82f, 0.38f, 1.0f));
	if (DebugUI::GetTitleFont()) {
		ImGui::PopFont();
	}

	if (ImFont* menuFont = DebugUI::GetMenuFont()) {
		ImGui::PushFont(menuFont);
	}
	MenuDrawCentered("DirectX 11", ImVec4(0.80f, 0.78f, 0.70f, 1.0f));
	MenuDrawCentered("Program : LEGENDARY", ImVec4(0.80f, 0.78f, 0.70f, 1.0f));
	MenuDrawCentered("Placeholder boxes (no final meshes yet)", ImVec4(0.70f, 0.68f, 0.60f, 1.0f));
	ImGui::Dummy(ImVec2(0.0f, 8.0f));
	MenuDrawCentered("Engine from GM31 homework.", ImVec4(0.70f, 0.68f, 0.60f, 1.0f));
	MenuDrawCentered("Gameplay is original.", ImVec4(0.70f, 0.68f, 0.60f, 1.0f));
	ImGui::Dummy(ImVec2(0.0f, 16.0f));

	int select = 0;
	MenuPushButtonStyle();
	if (MenuDrawButton("Title", 0, &select, 1.0f)) {
		SceneManager::Request("TitleScene");
	}
	MenuPopButtonStyle();

	MenuDrawCentered("Enter / Esc    Click", ImVec4(0.50f, 0.48f, 0.42f, 1.0f));
	if (DebugUI::GetMenuFont()) {
		ImGui::PopFont();
	}

	ImGui::End();
}

void CreditScene::dispose() 
{
	m_camera.Dispose();
}
