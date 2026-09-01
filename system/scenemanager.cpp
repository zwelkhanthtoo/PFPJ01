#include	"scenemanager.h"
#include	"SceneClassFactory.h"

// 登録されているシーンを全て破棄する
void SceneManager::Dispose() 
{
	// 登録されているすべてシーンの終了処理
	for (auto& s : m_scenes) 
	{
		if (s.second) {
			s.second->dispose();
		}
	}

	m_scenes.clear();
	m_currentSceneName.clear();
	m_pendingSceneName.clear();
}

// 指定シーンを破棄
static void DestroyScene(
	std::unordered_map<std::string, std::unique_ptr<IScene>>& scenes,
	const std::string& scenename)
{
	auto it = scenes.find(scenename);
	if (it == scenes.end()) {
		return;
	}
	if (it->second) {
		it->second->dispose();
	}
	scenes.erase(it);
}

void SceneManager::ChangeScene(std::string currentscenename) 
{
	if (currentscenename.empty()) {
		return;
	}

	// 前のシーンを破棄
	if (!m_currentSceneName.empty() && m_currentSceneName != currentscenename) {
		DestroyScene(m_scenes, m_currentSceneName);
	}

	// 同名シーンを再生成
	DestroyScene(m_scenes, currentscenename);

	auto obj = SceneClassFactory::getInstance().create(currentscenename);
	obj->init();
	m_currentSceneName = currentscenename;
	m_scenes[m_currentSceneName] = std::move(obj);
}

void SceneManager::Request(std::string currentscenename) 
{
	if (currentscenename.empty()) {
		return;
	}
	m_pendingSceneName = std::move(currentscenename);
}

void SceneManager::FlushRequest() 
{
	if (m_pendingSceneName.empty()) {
		return;
	}
	std::string next = std::move(m_pendingSceneName);
	m_pendingSceneName.clear();
	ChangeScene(next);
}

void SceneManager::SetCurrentScene(std::string currentscenename) 
{
	m_pendingSceneName.clear();
	ChangeScene(currentscenename);
}

void SceneManager::Init()
{
}

IScene* SceneManager::GetCurrentScene() 
{
	auto it = m_scenes.find(m_currentSceneName);
	if (it == m_scenes.end()) {
		return nullptr;
	}
	return it->second.get();
}

void SceneManager::Draw(uint64_t deltatime)
{

	// 現在のシーンを描画
	IScene* scene = GetCurrentScene();
	if (scene == nullptr) {
		return;
	}
	scene->draw(deltatime);
}

void SceneManager::Update(uint64_t deltatime)
{
	// 現在のシーンを更新
	IScene* scene = GetCurrentScene();
	if (scene == nullptr) {
		return;
	}
	scene->update(deltatime);
}
