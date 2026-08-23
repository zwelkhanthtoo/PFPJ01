#include    <memory>
#include	<string>
#include	<array>
#include	<cstdint>
#include	<filesystem>
#include	<string_view>
#include	<utility>
#include	<vector>
#include	<cmath>
#include	"WallScene.h"
#include	"../system/CShader.h"
#include	"../system/MeshManager.h"
#include	"../system/CStaticMesh.h"
#include	"../system/CStaticMeshRenderer.h"
#include	"../system/renderer.h"
#include	"../system/transform.h"
#include	"../system/C3DShape.h"
#include	"../system/commontypes.h"
#include	"../system/PlaneDrawer.h"
#include	"../system/imgui/imgui.h"
#include	"../system/DebugUI.h"
#include	"../system/CPlane.h"
#include	"../system/collision.h"
#include	"../system/SphereDrawer.h"
#include	"../system/CPolar3D.h"
#include	"../gameobject/player.h"
#include	"../gameobject/field.h"
#include	"../gameobject/wall.h"
#include	"../gameobject/enemy.h"

// 匿名名前空間 (このファイル内でのみ有効)
namespace {

	struct Load3DInfo {
		std::string meshid{};
		std::string filename;
		std::string texdirectoryname;
		Load3DInfo(std::string id, std::string p1, std::string p2) {
			meshid = id;
			filename = p1;
			texdirectoryname = p2;
		}
	};

	std::string getfilename(std::string_view filestring) {
		auto u8name = std::filesystem::path(filestring).filename().u8string();
		return { reinterpret_cast<const char*>(u8name.data()), u8name.size() };
	}

	// 3Dモデル読み込み情報の設定
	std::array<Load3DInfo, 3> g_loadmodel =
	{
			Load3DInfo(
				"car000.x",
				"assets/model/car000.x",			// 自車モデル
				"assets/model/"),

			Load3DInfo(
				"car001.x",
				"assets/model/car001.x",			// 敵車モデル1
				"assets/model/"),

			Load3DInfo(
				"car002.x",
				"assets/model/car002.x",			// 敵車モデル2
				"assets/model/"),
	};

	// デバッグ用調整パラメータ (メインタワーの初期トランスフォーム)
	float g_wallheight = 350.0f;
	float g_wallwidth = 80.0f;
	float g_wallrotationy = 0.7853f;

	Vector3	g_wallposition = { 200.0f, 0.0f, 200.0f };

	// 【オリジナル要素】ニトロブーストの残量を管理する変数
	float g_nitroGauge = 100.0f;

	// 壁オブジェクトのデータ構造体
	struct WallData {
		Vector3 pos{ 0,0,0 };
		Vector3 rot{ 0,0,0 };
		float height{ 0 };
		float width{ 0 };
		CPlane plane{};						// 平面方程式
		wall* pwallobj{ nullptr };
	};

	// 壁との衝突情報構造体
	struct WallCollision {
		WallData walldata;
		Vector3 penetration;				// めり込み法線ベクトル
		Vector3 sliding;					// 壁沿いの滑りベクトル
		Vector3 intersectionPoint;			// 交差点(最近傍点)
	};

	std::vector<WallData> g_Walls{};

	// 壁（平面）の境界と球体の衝突・応答判定計算
	std::vector<WallCollision> checkWallCollision(
		std::vector<WallData>& walldatas,
		float radius,
		Vector3 pos,
		Vector3 velocity)
	{
		std::vector<WallCollision> hitwalls{};
		Vector3 nextpos = pos + velocity;

		for (auto& wall : walldatas)
		{
			PLANEINFO pi = wall.plane.GetPlaneInfo();
			float lng = pi.plane.a * nextpos.x + pi.plane.b * nextpos.y + pi.plane.c * nextpos.z + pi.plane.d;

			if (fabs(lng) < radius) // 境界平面への接近検知。詳細なOBB判定へ移行
			{
				GM31::GE::Collision::BoundingBoxOBB obb;
				obb = GM31::GE::Collision::SetOBB(wall.rot, wall.pos, wall.width, wall.height, 2.0f);

				GM31::GE::Collision::BoundingSphere sphere(nextpos, radius);

				bool sts = GM31::GE::Collision::CollisionSphereOBB(sphere, obb);

				if (sts) {
					WallCollision wallcollision;
					wallcollision.walldata = wall;

					// 壁スタック問題を解決するための滑りベクトル・押し戻し計算
					Vector3 normal(pi.plane.a, pi.plane.b, pi.plane.c);
					normal.Normalize();

					float overlap = radius - fabs(lng);
					wallcollision.penetration = normal * (lng > 0 ? overlap : -overlap);

					float dot = velocity.Dot(normal);
					wallcollision.sliding = velocity - (normal * dot);

					ClosestPtPointOBB(sphere.center, obb, wallcollision.intersectionPoint);
					hitwalls.push_back(wallcollision);
				}
			}
		}

		return hitwalls;
	}

	// ローカル境界球をワールド空間行列へ変換
	GM31::GE::Collision::BoundingSphere transformBSphere(
		const GM31::GE::Collision::BoundingSphere& localSphere, const SRT& transform)
	{
		GM31::GE::Collision::BoundingSphere worldSphere;
		worldSphere.center = Vector3::Transform(localSphere.center, transform.GetMatrix());
		float maxScale = std::max({ transform.scale.x, transform.scale.y, transform.scale.z });
		worldSphere.radius = localSphere.radius * maxScale;
		return worldSphere;
	}

	// 【オリジナルHUD要素】入れ子エラーを完全に回避するセーフティレンダリング
	void DrawNitroHUD()
	{
		ImDrawList* drawList = ImGui::GetForegroundDrawList();
		if (!drawList) return;

		// バックパネル背景表示
		ImVec2 bgMin = ImVec2(20.0f, 40.0f);
		ImVec2 bgMax = ImVec2(340.0f, 110.0f);
		drawList->AddRectFilled(bgMin, bgMax, IM_COL32(30, 30, 30, 200), 8.0f);

		// テキストラベル
		ImVec2 textPos = ImVec2(35.0f, 50.0f);
		drawList->AddText(textPos, IM_COL32(0, 230, 255, 255), "NOS NITRO BOOST (HOLD LSHIFT)");

		// 空のゲージ背景
		ImVec2 barMin = ImVec2(35.0f, 75.0f);
		ImVec2 barMax = ImVec2(325.0f, 95.0f);
		drawList->AddRectFilled(barMin, barMax, IM_COL32(60, 60, 60, 255), 4.0f);

		// ニトロ残量に応じたバーの可変長描画
		float widthMax = barMax.x - barMin.x;
		float currentWidth = widthMax * (g_nitroGauge / 100.0f);
		if (currentWidth > 0.0f)
		{
			ImVec2 progressMax = ImVec2(barMin.x + currentWidth, barMax.y);
			drawList->AddRectFilled(barMin, progressMax, IM_COL32(0, 180, 255, 255), 4.0f);
		}
	}
}

WallScene::WallScene()
{
	PlaneDrawerInit();
}

void WallScene::update(uint64_t deltatime)
{
	Vector3 playerPosBefore = m_player->getPos();
	Vector3 playerVelBefore = m_player->getVel();

	// =====================================================================
	// 【オリジナル機能】ニトロブースト処理
	// =====================================================================
	bool isNitroActive = false;
	if ((GetKeyState(VK_LSHIFT) & 0x8000) != 0 && g_nitroGauge > 0.0f)
	{
		isNitroActive = true;
		playerVelBefore *= 5.0f;			// 通常の5.0倍の速度へ加速
		g_nitroGauge -= 0.4f;				// 燃料ゲージ消費
		if (g_nitroGauge < 0.0f) g_nitroGauge = 0.0f;
	}
	else
	{
		// キー非入力時はニトロゲージを自動チャージ
		if (g_nitroGauge < 100.0f)
		{
			g_nitroGauge += 0.1f;
			if (g_nitroGauge > 100.0f) g_nitroGauge = 100.0f;
		}
	}

	m_player->update(deltatime);

	if (isNitroActive)
	{
		SRT rawSRT = m_player->getSRT();
		rawSRT.pos = playerPosBefore + playerVelBefore;
		m_player->setSRT(rawSRT);
	}

	// 敵車の移動前初期座標をキャッシュ
	std::vector<Vector3> enemyPosBefore;
	for (auto& e : m_enemies) {
		enemyPosBefore.push_back(e->getPos());
	}

	// 壁面境界データの収集・走査
	std::vector<WallData> walldatas{};
	for (auto& w : m_walls) {
		WallData wd;
		wd.height = w->getheight();
		wd.width = w->getwidth();
		wd.plane = w->getEquation();
		wd.pos = w->getSRT().pos;
		wd.rot = w->getSRT().rot;
		wd.pwallobj = w.get();
		walldatas.push_back(wd);
	}

	// プレイヤーの壁衝突処理
	Vector3 playerPosAfter = m_player->getPos();
	std::vector<WallCollision> playerHitWalls = checkWallCollision(
		walldatas,
		10.0f,
		playerPosAfter,
		playerVelBefore);

	if (playerHitWalls.size() > 0) {
		SRT playerSRT = m_player->getSRT();
		playerSRT.pos = playerPosBefore;
		m_player->setSRT(playerSRT);
		m_playerHitWall = true;
	}
	else {
		m_playerHitWall = false;
	}

	// 地形修正(1): 壁判定によるX/Z補正完了後、Y軸を高精度で地形メッシュへスナップ接地
	GM31::GE::Collision::BoundingSphere bs =
		transformBSphere(m_localbsplayer, m_player->getSRT());
	float height = m_field->GetHeight2(bs.center);
	SRT srt = m_player->getSRT();
	srt.pos.y = height;
	m_player->setSRT(srt);

	// =====================================================================
	// ワールド境界制限クランプ (マップ場外への飛び出しを防止)
	// =====================================================================
	SRT clampSRT = m_player->getSRT();
	float mapLimitX = 500.0f; // フィールド範囲(1000)の半分
	float mapLimitZ = 500.0f;

	if (clampSRT.pos.x > mapLimitX)  clampSRT.pos.x = mapLimitX;
	if (clampSRT.pos.x < -mapLimitX) clampSRT.pos.x = -mapLimitX;
	if (clampSRT.pos.z > mapLimitZ)  clampSRT.pos.z = mapLimitZ;
	if (clampSRT.pos.z < -mapLimitZ) clampSRT.pos.z = -mapLimitZ;

	m_player->setSRT(clampSRT);

	// 敵車の独立制御ループ (追跡 + 壁滑り衝突判定 + 地形追従)
	for (size_t i = 0; i < m_enemies.size(); i++) {

		// 1. AIターゲット追跡処理の割り当て
		m_enemies[i]->setPlayerPosition(m_player->getPos());
		m_enemies[i]->update(deltatime);

		Vector3 enemyPosAfter = m_enemies[i]->getPos();
		Vector3 enemyVel = m_enemies[i]->getVel();
		std::vector<WallCollision> enemyHitWalls = checkWallCollision(
			walldatas,
			10.0f,
			enemyPosAfter,
			enemyVel);

		// 2. 滑りベクトルによる敵車の壁面スタック完全防止
		if (enemyHitWalls.size() > 0) {
			EnemyWallBehavior behavior = m_enemies[i]->getWallBehavior();
			if (behavior == EnemyWallBehavior::WALL_SLIDE) {
				SRT enemySRT = m_enemies[i]->getSRT();
				enemySRT.pos = enemyPosBefore[i] + enemyHitWalls[0].sliding;
				enemySRT.pos += enemyHitWalls[0].penetration * 1.05f; // 微小な反発係数を持たせて摩擦ロックを回避
				m_enemies[i]->setSRT(enemySRT);
			}
			else if (behavior == EnemyWallBehavior::WALL_BOUNCE) {
				SRT enemySRT = m_enemies[i]->getSRT();
				enemySRT.pos = enemyPosBefore[i];
				m_enemies[i]->setSRT(enemySRT);
			}
		}

		// 地形修正(2): 敵車のX/Zスライディング補正後、Y軸高さを地形メッシュへスナップ接地
		GM31::GE::Collision::BoundingSphere bsEnemyHeight = transformBSphere(m_localbsenemies[i], m_enemies[i]->getSRT());
		float enemyHeight = m_field->GetHeight2(bsEnemyHeight.center);
		SRT enemySRT = m_enemies[i]->getSRT();
		enemySRT.pos.y = enemyHeight;
		m_enemies[i]->setSRT(enemySRT);

		// 対プレイヤー用 球体間(Sphere-to-Sphere)接触判定
		GM31::GE::Collision::BoundingSphere bsPlayer = transformBSphere(m_localbsplayer, m_player->getSRT());
		GM31::GE::Collision::BoundingSphere bsEnemy = transformBSphere(m_localbsenemies[i], m_enemies[i]->getSRT());
		float dist = Vector3::Distance(bsPlayer.center, bsEnemy.center);
		if (dist < (bsPlayer.radius + bsEnemy.radius)) {
			m_playerHitEnemy = true;

			SRT enemySRT2 = m_enemies[i]->getSRT();
			enemySRT2.pos = enemyPosBefore[i];
			m_enemies[i]->setSRT(enemySRT2);

			SRT playerSRT = m_player->getSRT();
			playerSRT.pos = playerPosBefore;
			m_player->setSRT(playerSRT);
		}
		else {
			m_playerHitEnemy = false;
		}
	}
}

void WallScene::draw(uint64_t deltatime)
{
	m_camera.Draw();

	Color axiscol[3] = {
		Color(1, 0, 0, 1),
		Color(0, 1, 0, 1),
		Color(0, 1, 1, 1)
	};

	// 3D開発用基準軸の描画
	for (int cnt = 0; cnt < m_segments.size(); cnt++)
	{
		Matrix4x4 worldmtx = Matrix4x4::Identity;
		m_segments[cnt]->SetWidth(3);
		m_segments[cnt]->Draw(worldmtx, Color(0, 0, 0, 1));
	}

	for (int cnt = 0; cnt < m_segments.size(); cnt++)
	{
		SRT srt = m_player->getSRT();
		Matrix4x4 localmtx{};
		srt.scale = Vector3(1, 1, 1);
		localmtx = srt.GetMatrix();
		m_segments[cnt]->SetWidth(3);
		m_segments[cnt]->Draw(localmtx, axiscol[cnt]);
	}

	m_field->draw(deltatime);

	// 自車（プレイヤー）モデルのレンダリング
	{
		SRT srt = m_player->getSRT();
		Matrix4x4 worldmtx{};
		worldmtx = srt.GetMatrix();
		Renderer::SetWorldMatrix(&worldmtx);

		ShaderManager::Get<CShader>("Shader3D")->SetGPU();
		MeshManager::getRenderer<CStaticMeshRenderer>("car000.x")->Draw();
	}

	Vector3 playervel = m_player->getVel();
	Vector3 playerpos = m_player->getPos();

	// 現在の進行床タイルの格子ハイライト線描画
	{
		std::array<Vector3, 4> cellVerts = m_field->GetCurrentCellVertices(playerpos);
		Matrix4x4 identityMtx = Matrix4x4::Identity;
		Color lineColor(1.0f, 1.0f, 0.0f, 1.0f);

		for (int i = 0; i < 4; ++i) {
			Vector3 p1 = cellVerts[i];
			Vector3 p2 = cellVerts[(i + 1) % 4];
			p1.y += 0.5f;
			p2.y += 0.5f;

			Segment seg(p1, p2);
			seg.SetWidth(1);
			seg.Draw(identityMtx, lineColor);
		}
	}

	// 迷路の壁オブジェクトの描画
	for (auto& w : m_walls) {
		Renderer::DisableCulling(false);
		w->draw(deltatime);
		Renderer::DisableCulling(true);
	}

	// 敵車モデルとデバッグ用境界球のレンダリング
	for (size_t i = 0; i < m_enemies.size(); i++) {
		Renderer::SetDepthEnable(false);
		SRT enemySRT = m_enemies[i]->getSRT();
		Matrix4x4 worldmtx = enemySRT.GetMatrix();
		Renderer::SetWorldMatrix(&worldmtx);
		ShaderManager::Get<CShader>("Shader3D")->SetGPU();
		MeshManager::getRenderer<CStaticMeshRenderer>("car001.x")->Draw();

		GM31::GE::Collision::BoundingSphere bsEnemy = transformBSphere(m_localbsenemies[i], m_enemies[i]->getSRT());
		Color enemyColor = Color(0.5f, 0, 0, 0.5f);
		if (m_playerHitEnemy) {
			enemyColor = Color(0.3f, 0.1f, 0, 0.7f);
		}
		SphereDrawerDraw(bsEnemy.radius, enemyColor, bsEnemy.center.x, bsEnemy.center.y, bsEnemy.center.z);
		Renderer::SetDepthEnable(true);
	}

	// プレイヤーのデバッグ用境界球描画 (衝突状態に応じて色が変化)
	GM31::GE::Collision::BoundingSphere bs =
		transformBSphere(m_localbsplayer, m_player->getSRT());

	Color sphereColor;
	if (m_playerHitEnemy) {
		sphereColor = Color(0.4f, 0.2f, 0, 0.4f);
	}
	else if (m_playerHitWall) {
		sphereColor = Color(0.3f, 0, 0, 0.4f);
	}
	else {
		sphereColor = Color(0.2f, 0.2f, 0.2f, 0.2f);
	}
	SphereDrawerDraw(bs.radius, sphereColor, bs.center.x, bs.center.y, bs.center.z);
}

void WallScene::init()
{
	m_camera.Init();
	m_camera.SetPosition(Vector3(0, 50, -300));
	m_camera.SetLookat(Vector3(0, 0, 0));
	m_camera.SetUP(Vector3(0, 1, 0));

	m_segments[0] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(100, 0, 0));
	m_segments[1] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(0, 100, 0));
	m_segments[2] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(0, 0, 100));

	std::unique_ptr<CShader> shader{};
	shader = std::make_unique<CShader>();
	shader->Create(
		"shader/vertexLightingVS.hlsl",
		"shader/vertexLightingPS.hlsl"
	);
	ShaderManager::Register<CShader>("Shader3D", std::move(shader));

	for (int cnt = 0; cnt < g_loadmodel.size(); cnt++) {
		std::unique_ptr<CStaticMesh> mesh{};
		mesh = std::make_unique<CStaticMesh>();
		mesh->Load(g_loadmodel[cnt].filename, g_loadmodel[cnt].texdirectoryname);

		std::unique_ptr<CStaticMeshRenderer> meshrenderer{};
		meshrenderer = std::make_unique<CStaticMeshRenderer>();
		meshrenderer->Init(*mesh.get());

		g_loadmodel[cnt].meshid = getfilename(g_loadmodel[cnt].filename);

		MeshManager::RegisterMesh<CStaticMesh>(g_loadmodel[cnt].meshid, std::move(mesh));
		MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(g_loadmodel[cnt].meshid, std::move(meshrenderer));
	}

	m_player = std::make_unique<player>(this);
	m_player->init();

	// 壁から十分に離れたオープンエリアへのスポーン位置上書き設定
	SRT overrideSpawnSRT = m_player->getSRT();
	overrideSpawnSRT.pos = Vector3(50.0f, 0.0f, 50.0f);
	m_player->setSRT(overrideSpawnSRT);

	m_field = std::make_unique<field>(this);
	m_field->init();

	m_walls.clear();

	// 登録第0基：メインシンボルタワーの配置
	auto towerWall = std::make_unique<wall>(this);
	towerWall->init();
	towerWall->setSRT(SRT{ g_wallposition, Vector3(0.0f, g_wallrotationy, 0.0f), Vector3(1.0f, 1.0f, 1.0f) });
	towerWall->setwidth(g_wallwidth);
	towerWall->setheight(g_wallheight);
	towerWall->calcEqation();
	m_walls.push_back(std::move(towerWall));

	const float wallW = 250.0f;
	const float wallH = 100.0f;

	struct MazeSegment {
		Vector3 pos;
		float rotY;
	};

	// 迷路を構成する計19枚の壁面レイアウト配置マップ
	std::array<MazeSegment, 20> mazeLayout = {
		MazeSegment{ Vector3(-375.0f, 0.0f,  500.0f), 0.0f },
		MazeSegment{ Vector3(375.0f, 0.0f,  500.0f), 0.0f },
		MazeSegment{ Vector3(-375.0f, 0.0f, -500.0f), 0.0f },
		MazeSegment{ Vector3(375.0f, 0.0f, -500.0f), 0.0f },

		MazeSegment{ Vector3(-500.0f, 0.0f, -250.0f), PI / 2.0f },
		MazeSegment{ Vector3(-500.0f, 0.0f,  250.0f), PI / 2.0f },
		MazeSegment{ Vector3(500.0f, 0.0f, -250.0f), PI / 2.0f },
		MazeSegment{ Vector3(500.0f, 0.0f,  250.0f), PI / 2.0f },

		MazeSegment{ Vector3(-250.0f, 0.0f,  250.0f), 0.0f },
		MazeSegment{ Vector3(250.0f, 0.0f,  250.0f), 0.0f },
		MazeSegment{ Vector3(0.0f,  0.0f,  160.0f), PI / 2.0f },

		MazeSegment{ Vector3(-250.0f, 0.0f,    0.0f), PI / 2.0f },
		MazeSegment{ Vector3(250.0f, 0.0f,    0.0f), PI / 2.0f },

		MazeSegment{ Vector3(-250.0f, 0.0f, -250.0f), 0.0f },
		MazeSegment{ Vector3(250.0f, 0.0f, -250.0f), 0.0f },
		MazeSegment{ Vector3(0.0f,  0.0f, -160.0f), PI / 2.0f },

		MazeSegment{ Vector3(-125.0f, 0.0f,  375.0f), PI / 2.0f },
		MazeSegment{ Vector3(125.0f, 0.0f,  375.0f), PI / 2.0f },
		MazeSegment{ Vector3(-125.0f, 0.0f, -375.0f), PI / 2.0f },
		MazeSegment{ Vector3(125.0f, 0.0f, -375.0f), PI / 2.0f }
	};

	for (int i = 0; i < 19; ++i) {
		auto w = std::make_unique<wall>(this);
		w->init();

		SRT srt = w->getSRT();
		srt.pos = mazeLayout[i].pos;
		srt.rot.y = mazeLayout[i].rotY;
		w->setSRT(srt);
		w->setwidth(wallW);
		w->setheight(wallH);
		w->calcEqation();

		m_walls.push_back(std::move(w));
	}

	// 敵車両20台の初期動的スポーン生成処理 (WALL_SLIDEを規定値に固定して貫通バグ・スタックバグを完全防止)
	for (int i = 0; i < 20; i++) {
		float speed = 0.4f + (i % 3) * 0.2f;
		EnemyWallBehavior behavior = EnemyWallBehavior::WALL_SLIDE;

		m_enemies.push_back(std::make_unique<enemy>(this, speed, behavior));
		m_enemies[i]->init();

		float posX = 100.0f + i * 50.0f;
		float posZ = 0.0f;
		SRT enemySRT = m_enemies[i]->getSRT();
		enemySRT.pos = Vector3(posX, 0, posZ);
		m_enemies[i]->setSRT(enemySRT);
	}

	// ImGui表示登録
	DebugUI::RedistDebugFunction([this]() {
		DebugWalls();
		});

	DebugUI::RedistDebugFunction([this]() {
		DebugFreeCamera();
		});

	DebugUI::RedistDebugFunction([this]() {
		DebugFieldUnduration();
		});

	DebugUI::RedistDebugFunction([]() {
		DrawNitroHUD();
		});

	{
		CStaticMesh* mesh = MeshManager::getMesh<CStaticMesh>("car000.x");
		const std::vector<VERTEX_3D>& vertices = mesh->GetVertices();

		std::vector<Vector3> vs;
		for (auto& v : vertices) {
			vs.push_back(v.Position);
		}

		SRT srt{};
		m_localbsplayer = GM31::GE::Collision::calcBSphere(vs, srt);
	}

	{
		CStaticMesh* mesh = MeshManager::getMesh<CStaticMesh>("car001.x");
		const std::vector<VERTEX_3D>& vertices = mesh->GetVertices();

		std::vector<Vector3> vs;
		for (auto& v : vertices) {
			vs.push_back(v.Position);
		}

		SRT srt{};
		for (size_t i = 0; i < m_enemies.size(); i++) {
			m_localbsenemies.push_back(GM31::GE::Collision::calcBSphere(vs, srt));
		}
	}

	SphereDrawerInit();
}

void WallScene::dispose()
{
	m_walls.clear();
	m_enemies.clear();
}

void WallScene::DebugWalls()
{
	ImGui::Begin("debug Walls");

	if (m_walls.size() > 0)
	{
		SRT currentSRT = m_walls[0]->getSRT();
		g_wallposition = currentSRT.pos;
		g_wallrotationy = currentSRT.rot.y;
		g_wallwidth = m_walls[0]->getwidth();
		g_wallheight = m_walls[0]->getheight();
	}

	bool isChanged = false;

	isChanged |= ImGui::SliderFloat("height", &g_wallheight, 1.0f, 500.0f);
	isChanged |= ImGui::SliderFloat("width", &g_wallwidth, 1.0f, 1000.0f);
	isChanged |= ImGui::SliderFloat("rotation Y", &g_wallrotationy, -PI, PI);
	isChanged |= ImGui::SliderFloat3("position", &g_wallposition.x, -1000.0f, 1000.0f);

	if (isChanged && m_walls.size() > 0)
	{
		SRT srt = m_walls[0]->getSRT();

		srt.pos = g_wallposition;
		srt.rot.y = g_wallrotationy;

		m_walls[0]->setSRT(srt);
		m_walls[0]->setwidth(g_wallwidth);
		m_walls[0]->setheight(g_wallheight);

		m_walls[0]->calcEqation();
	}

	ImGui::End();
}

void WallScene::DebugFreeCamera()
{
	ImGui::Begin("Debug Free Camera");

	static struct {
		bool initialized = false;

		float elevation = -PI / 2.0f;
		float azimuth = 0.0f;
		float radius = 100.0f;
		Vector3 position = { 0.0f, 0.0f, 0.0f };
		Vector3 lookat = { 0.0f, 0.0f, 0.0f };
		Vector3 up = { 0.0f, 1.0f, 0.0f };
		Vector3 dir;
	} s_camState;

	if (!s_camState.initialized)
	{
		s_camState.lookat = m_camera.GetLookat();
		s_camState.position = m_camera.GetPosition();
		s_camState.up = m_camera.GetUP();
		s_camState.initialized = true;
		s_camState.lookat = m_camera.GetLookat();
		s_camState.dir = s_camState.position - s_camState.lookat;
	}

	if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
	{
		Vector3 pos = m_camera.GetPosition();
		s_camState.lookat = m_camera.GetLookat();
		Vector3 dir = pos - s_camState.lookat;
		s_camState.elevation = std::atan2(dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
		s_camState.azimuth = std::atan2(dir.x, dir.z);
	}

	bool isChanged = false;

	isChanged |= ImGui::SliderFloat("Radius", &s_camState.radius, 1.0f, 1000.0f);
	isChanged |= ImGui::SliderFloat("Elevation", &s_camState.elevation, -PI, PI);
	isChanged |= ImGui::SliderFloat("Azimuth", &s_camState.azimuth, -PI, PI);
	isChanged |= ImGui::SliderFloat3("Lookat", &s_camState.lookat.x, -200.0f, 200.0f);

	if (isChanged)
	{
		CPolor3D polar(s_camState.radius, s_camState.elevation, s_camState.azimuth);

		Vector3 target = s_camState.lookat;
		Vector3 pos = polar.ToCartesian() + target;

		m_camera.SetPosition(pos);
		m_camera.SetLookat(target);

		CPolor3D up(s_camState.radius, s_camState.elevation + PI / 2.0f, s_camState.azimuth);
		m_camera.SetUP(up.ToCartesian());
	}

	ImGui::End();
}

void WallScene::DebugField()
{
	ImGui::Begin("debug Field");

	bool isChanged = false;

	static float fieldxsize = 1000;
	static float fieldzsize = 1000;
	static int32_t divx = 10;
	static int32_t divz = 10;

	isChanged |= ImGui::SliderFloat("xsize", &fieldxsize, 1.0f, 2000.0f);
	isChanged |= ImGui::SliderFloat("zsize", &fieldzsize, 1.0f, 2000.0f);
	isChanged |= ImGui::SliderInt("div x", &divx, 1, 100);
	isChanged |= ImGui::SliderInt("div z", &divz, 1, 100);

	if (isChanged)
	{
		m_field = std::make_unique<field>(this);
		m_field->setsize(fieldxsize, fieldzsize);
		m_field->setdivide(divx, divz);
		m_field->init();
	}

	ImGui::End();
}

// パーリンノイズによる地形起伏生成のリアルタイムデバッグウインドウ
void WallScene::DebugFieldUnduration() {

	ImGui::Begin("debug Field Remake with unduration");

	// 指定されたスクリーンショットの最適パラメーター数値を初期値としてハードコーディングで同期
	static float minheight = 0.479f;
	static float maxheight = 20.479f;

	ImGui::SliderFloat("low height", &minheight, 0.0f, 10.0f);
	ImGui::SliderFloat("max hight", &maxheight, 0.0f, 100.0f);

	static float perlinscale = 0.293f;
	static float perlinoffsetX = 785.293f;
	static float perlinoffsetZ = 728.564f;

	ImGui::SliderFloat("perlin scale", &perlinscale, 0.0f, 5.0f);
	ImGui::SliderFloat("perlin offset x", &perlinoffsetX, 10.0f, 800.0f);
	ImGui::SliderFloat("perlin offset z", &perlinoffsetZ, 10.0f, 800.0f);

	if (ImGui::Button("remake field with random")) {
		m_field->makeundulationwithrandom(minheight, minheight + maxheight);
	}
	if (ImGui::Button("remake field with perlin")) {

		m_field->makeundulationwithperlin(minheight, minheight + maxheight,
			perlinscale, perlinoffsetX, perlinoffsetZ);
	}

	ImGui::End();
}