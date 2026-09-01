SHIKAKU（死角）実行環境
========================

■ 動作環境
- Windows 10 / 11（64bit）
- DirectX 11 対応 GPU
- キーボード

■ 起動
1. このフォルダを解凍する
2. play.bat をダブルクリックする
   （または SHIKAKU.exe を、このフォルダ直下で実行する）

shader フォルダと同じ場所から実行してください。
exe だけ別フォルダへ移すとシェーダーが読めず起動に失敗します。

■ 操作
- 移動　　　W A S D または 矢印
- しゃがみ　Shift（木の床が鳴りにくい）
- 決定　　　Enter（メニューはマウスでも可）
- 一時停止　Esc
- デバッグ　F1（提出確認では使わないでください）

■ 流れ
Title → Start → Dojo（道場）→ 扉到達で CLEAR / 見つかると SPOTTED → Retry または Title

■ 同梱 DLL について
授業環境の Assimp が Debug 版のみのため、
assimp-vc143-mtd.dll と Visual C++ Debug CRT を同梱しています。
本ゲームの exe 自体は Release ビルドです。

■ トラブル
- 黒い画面 / 即終了: 起動.bat で実行し、shader フォルダがあるか確認
- 日本語フォントが出ない: Windows の meiryo.ttc を使用しています
