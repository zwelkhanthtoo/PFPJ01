#include	<cstdint>
#include	<cmath>
#include	<dinput.h>
#include	"player.h"	
#include	"../scene/WallScene.h"	
#include	"../system/commontypes.h"
#include	"../system/Inputmanager.h"	
#include "..\system\camera.h"

void player::init() {

	m_srt.pos = Vector3(10, 0, -50);
	m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);
	m_srt.rot = Vector3(0, 0, 0);
}

void player::update(uint64_t dt) {

    auto& input = CInputManager::GetInstance();

    // 1. キー入力から移動ベクトル（ローカル）を決定
    float inputX = 0.0f;
    float inputZ = 0.0f;

    if (input.IsKeyPressed(DIK_W)) inputZ += 1.0f; // 前
    if (input.IsKeyPressed(DIK_S)) inputZ -= 1.0f; // 後
    if (input.IsKeyPressed(DIK_A)) inputX -= 1.0f; // 左
    if (input.IsKeyPressed(DIK_D)) inputX += 1.0f; // 右

    // 移動入力がある場合のみ処理する
    if (inputX != 0.0f || inputZ != 0.0f) {

        float localRadian = std::atan2(-inputX, -inputZ);

        Camera * cam = ((WallScene*)m_ownerscene)->getcamera();

        auto viewMatrix = cam->GetViewMatrix();

        float cameraForwardX = viewMatrix._13;
        float cameraForwardZ = viewMatrix._33;

        float cameraRotY = std::atan2(cameraForwardX, cameraForwardZ);

        float worldRadian = localRadian + cameraRotY;

        // 目標角度をセット
        m_destrot.y = worldRadian;

        // 移動量を加算
        m_move.x -= std::sinf(worldRadian) * VALUE_MOVE_MODEL;
        m_move.z -= std::cosf(worldRadian) * VALUE_MOVE_MODEL;
    }

    if (input.IsKeyPressed(DIK_RIGHT)) {
        // 左回転
        m_destrot.y = m_srt.rot.y - VALUE_ROTATE_MODEL;
        if (m_destrot.y < -PI) {
            m_destrot.y += PI * 2.0f;
        }
    }

    if (input.IsKeyPressed(DIK_LEFT)) {
        // 右回転
        m_destrot.y = m_srt.rot.y + VALUE_ROTATE_MODEL;
        if (m_destrot.y > PI) {
            m_destrot.y -= PI * 2.0f;
        }
    }

    float diffrot = m_destrot.y - m_srt.rot.y;
    if (diffrot > PI) {
        diffrot -= PI * 2.0f;
    }
    if (diffrot < -PI) {
        diffrot += PI * 2.0f;
    }

    m_srt.rot.y += diffrot * RATE_ROTATE_MODEL;
    if (m_srt.rot.y > PI) {
        m_srt.rot.y -= PI * 2.0f;
    }
    if (m_srt.rot.y < -PI) {
        m_srt.rot.y += PI * 2.0f;
    }

    m_srt.pos += m_move;

    m_move += -m_move * RATE_MOVE_MODEL;
}

void player::draw(uint64_t dt) {

	// 平行移動
	Matrix4x4 tmtx;
	tmtx = Matrix4x4::CreateTranslation(m_srt.pos.x, m_srt.pos.y, 0);

	// Z軸回転
	Matrix4x4 rmtx;
	rmtx = Matrix4x4::CreateRotationZ(m_srt.rot.z);

	// ピボット処理
	Matrix4x4 pivotmtx1;
	Matrix4x4 pivotmtx2;
	pivotmtx1 = Matrix4x4::CreateTranslation(-m_srt.pivot.x, -m_srt.pivot.y, 0);
	pivotmtx2 = Matrix4x4::CreateTranslation(m_srt.pivot.x, m_srt.pivot.y, 0);

	// 拡大縮小
	Matrix4x4 smtx;
	smtx = Matrix4x4::CreateScale(m_srt.scale.x, m_srt.scale.y, m_srt.scale.z);

	// 行列
	Matrix4x4 mtx = smtx * pivotmtx1 * rmtx * pivotmtx2 * tmtx;

}

void player::dispose() {

}
