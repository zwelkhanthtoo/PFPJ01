#pragma once
#include "GameSettings.h"

// Every line the player reads, in both languages. Edit the text here and nowhere else.
// [Shift] draws a key cap. A new kanji in a large heading must also go in DebugUI.cpp.

struct Phrase
{
	const char8_t* ja;
	const char* en;
};

// Pick the language when drawing, not when storing, so a switch shows at once.
inline const char* Tr(const Phrase& phrase)
{
	return GameSettings::Get().english ? phrase.en : reinterpret_cast<const char*>(phrase.ja);
}

namespace Words
{
	// Title
	inline constexpr Phrase Tagline{ u8"城に潜入せよ。見つかるな。", "Infiltrate the castle. Do not be seen." };
	inline constexpr Phrase PressAnyKey{ u8"PRESS ANY KEY", "PRESS ANY KEY" };
	inline constexpr Phrase GameStart{ u8"GAME START", "GAME START" };
	inline constexpr Phrase Options{ u8"OPTIONS", "OPTIONS" };
	inline constexpr Phrase ExitGame{ u8"EXIT GAME", "EXIT GAME" };
	inline constexpr Phrase TitleKeys{
		u8"[W/S] 選択    [Enter] 決定    [Esc] ゲーム終了",
		"[W/S] Select    [Enter] Confirm    [Esc] Quit" };

	// Loading
	inline constexpr Phrase NowLoading{ u8"NOW LOADING", "NOW LOADING" };
	inline constexpr Phrase LoadKeys{ u8"[Esc] タイトルに戻る", "[Esc] Back to title" };

	// Pause
	inline constexpr Phrase Pause{ u8"PAUSE", "PAUSED" };
	inline constexpr Phrase Resume{ u8"ゲームに戻る", "Resume" };
	inline constexpr Phrase SkipTraining{ u8"稽古をスキップ", "Skip training" };
	inline constexpr Phrase OptionsRow{ u8"オプション", "Options" };
	inline constexpr Phrase BackToTitle{ u8"タイトルに戻る", "Back to title" };
	inline constexpr Phrase PauseKeys{
		u8"[W/S] 選択    [Enter] 決定    [Esc] ゲームに戻る",
		"[W/S] Select    [Enter] Confirm    [Esc] Resume" };

	// Settings. The language row keeps its English name in Japanese, so anyone can find it.
	inline constexpr Phrase Language{ u8"言語 / Language", "Language" };
	inline constexpr Phrase Hints{ u8"操作ヒント", "Control hints" };
	inline constexpr Phrase VSync{ u8"垂直同期", "VSync" };
	inline constexpr Phrase ScanCooldown{ u8"索敵の間隔", "Scan cooldown" };
	inline constexpr Phrase ScanRange{ u8"索敵の範囲", "Scan range" };
	inline constexpr Phrase CameraSpeed{ u8"カメラ速度", "Camera speed" };
	inline constexpr Phrase CameraInvert{ u8"カメラ上下反転", "Invert camera" };
	inline constexpr Phrase Seconds{ u8"%.1f 秒", "%.1f s" };
	inline constexpr Phrase WholeNumber{ u8"%.0f", "%.0f" };
	inline constexpr Phrase TwoDecimals{ u8"%.2f", "%.2f" };
	inline constexpr Phrase On{ u8"ON", "ON" };
	inline constexpr Phrase Off{ u8"OFF", "OFF" };
	inline constexpr Phrase ResetSettings{ u8"初期設定に戻す", "Reset to default" };
	inline constexpr Phrase Back{ u8"戻る", "Back" };
	inline constexpr Phrase SettingsKeys{
		u8"[W/S] 選択    [A/D] 変更    [Enter] 決定    [Esc] 戻る",
		"[W/S] Select    [A/D] Change    [Enter] Confirm    [Esc] Back" };

	// Result
	inline constexpr Phrase Cleared{ u8"任務完了", "COMPLETE" };
	inline constexpr Phrase Failed{ u8"任務失敗", "FAILED" };
	inline constexpr Phrase ReachedDoor{ u8"扉にたどり着いた", "You reached the door" };
	inline constexpr Phrase CaughtByGuard{ u8"番兵に捕まった", "The guard caught you" };
	inline constexpr Phrase SpottedByGuard{ u8"番兵に見つかった", "The guard spotted you" };
	inline constexpr Phrase Time{ u8"タイム", "Time" };
	inline constexpr Phrase ParTime{ u8"S の目標", "Time for S" };
	inline constexpr Phrase Noises{ u8"物音", "Noises made" };
	inline constexpr Phrase Scans{ u8"索敵", "Scans used" };
	inline constexpr Phrase Times{ u8"%d 回", "%d" };
	inline constexpr Phrase LookMiss{ u8"視線との差", "Look miss" };
	inline constexpr Phrase Retry{ u8"リトライ", "Retry" };
	inline constexpr Phrase ResultKeys{
		u8"[W/S] 選択    [Enter] 決定    [Esc] タイトルに戻る",
		"[W/S] Select    [Enter] Confirm    [Esc] Back to title" };

	// HUD
	inline constexpr Phrase Training{ u8"稽古", "Training" };
	inline constexpr Phrase Unseen{ u8"潜入中", "Unseen" };
	inline constexpr Phrase Hidden{ u8"潜伏中", "Hidden" };
	inline constexpr Phrase BeingWatched{ u8"見られている", "Being watched" };
	inline constexpr Phrase Alert{ u8"警戒中", "Alert" };
	inline constexpr Phrase Noise{ u8"物音", "Noise" };
	inline constexpr Phrase InDark{ u8"暗い場所", "In the dark" };
	inline constexpr Phrase InLight{ u8"明るい場所", "In the light" };
	inline constexpr Phrase Scan{ u8"索敵", "Scan" };
	inline constexpr Phrase PutOutLamp{ u8"[E] 灯りを消す", "[E] Put out the lamp" };
	inline constexpr Phrase ScanReady{ u8"索敵 [Space]", "Scan [Space]" };

	// Lessons and mistakes. The first line is drawn large: what to do, or what went wrong.
	// The second line is the reason or the advice.
	inline constexpr Phrase LessonMove{
		u8"[A/D] または矢印キーで進みましょう\n光っている目印が目的地です。",
		"Move with [A/D] or the arrow keys\nGo to the glowing marker." };
	inline constexpr Phrase LessonScan{
		u8"[Space] で索敵しましょう\n番兵がこれから歩く道と、明るい床がわかります。鐘の音は近くの番兵にだけ聞こえます。",
		"Press [Space] to scan\nIt shows where the guard walks next and which floor is lit. He only hears the bell nearby." };
	inline constexpr Phrase LessonWood{
		u8"[Shift] を押しながら、しゃがんで進みましょう\nこの床は、立って歩くと音が鳴り、番兵が調べに来ます。",
		"Hold [Shift] to crouch across\nThis floor creaks when you walk, and the guard comes to look." };
	inline constexpr Phrase LessonLamp{
		u8"目印まで行き、[E] で灯りを消しましょう\n明るい場所では、遠くの番兵にも見つかります。",
		"Go to the marker and put out the lamp with [E]\nIn the light, the guard sees you from far away." };
	inline constexpr Phrase LessonDark{
		u8"暗いうちに通り抜けましょう\n暗い場所では、提灯の光が届く所までしか見えません。",
		"Now pass through the dark\nIn the dark, he only sees as far as his lantern shines." };
	inline constexpr Phrase LessonLow{
		u8"[Shift] でしゃがみ、低い台の陰を通りましょう\n立つと、台の上から見つかります。",
		"Hold [Shift] and pass behind the low table\nIf you stand up, he sees you over it." };
	inline constexpr Phrase LessonCoverMove{
		u8"屏風の陰に隠れましょう\n番兵が移動しています。",
		"Hide behind the folding screen\nThe guard is moving." };
	inline constexpr Phrase LessonCoverWait{
		u8"番兵が目を離したら、通り抜けましょう\nそれまでは屏風の陰で待ちます。",
		"Slip past when the guard looks away\nUntil then, wait behind the screen." };
	inline constexpr Phrase LessonTile{
		u8"止まらずに渡りましょう\n瓦は、上に長くいると音が鳴ります。",
		"Cross without stopping\nRoof tiles clatter if you stay on them." };
	inline constexpr Phrase LessonTest{
		u8"ここからは実戦です。扉を目指しましょう\n灯りを消し、物陰に隠れて進みましょう。",
		"Now for real. Reach the door\nPut out the lamps and stay behind cover." };

	// Mistakes
	inline constexpr Phrase MistakeLit{
		u8"明るい場所で見つかりました\n灯りを消してから通りましょう。",
		"He saw you in the light\nPut out the lamp before you pass." };
	inline constexpr Phrase MistakeLantern{
		u8"提灯の光に入りました\n番兵から離れて通りましょう。",
		"You stepped into his lantern light\nKeep farther away from him." };
	inline constexpr Phrase MistakeStanding{
		u8"立ったままだと見つかります\n低い台の陰では、しゃがみましょう。",
		"He saw you standing\nCrouch behind the low table." };
	inline constexpr Phrase MistakeNoCover{
		u8"しゃがんでいても、陰から出ると見つかります\n低い台の陰を通りましょう。",
		"Crouching does not hide you in the open\nStay behind the low table." };
	inline constexpr Phrase MistakeSeen{
		u8"見つかりました\n番兵が目を離すまで待ちましょう。",
		"He saw you\nWait until the guard looks away." };
	inline constexpr Phrase MistakeTouched{
		u8"番兵に近づきすぎました\n距離をとって通りましょう。",
		"Too close to the guard\nKeep your distance." };
	inline constexpr Phrase MistakeWood{
		u8"床が鳴りました\nしゃがむと音を立てずに歩けます。",
		"The floor creaked\nCrouch to walk without a sound." };
	inline constexpr Phrase MistakeTile{
		u8"瓦が鳴りました\n止まらずに渡りましょう。",
		"The tiles clattered\nCross without stopping." };
}
