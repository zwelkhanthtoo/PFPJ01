SHIKAKU（死角）プロジェクト一式
================================

■ 内容
C++ / DirectX 11 自作エンジン上の 2.5D ステルス忍者プロトタイプです。
2026年11月30日時点。道場は教程のあと、扉まで自分で渡れます。
Visual Studio で開いてビルド・改変できます。

■ 開発環境
- Windows 10 / 11（64bit）
- Visual Studio 2022 または 2026（プラットフォーム ツールセット v145）
- Windows 10 SDK
- DirectXTK（C:\directxtk）
- Assimp 5.2.5（C:\assimp\5.2.5）※授業配布の Debug ライブラリ

■ 開き方
1. Shuusaku.slnx を Visual Studio で開く
2. 構成: Release | x64（または Debug | x64）
3. スタートアップ プロジェクトを「20260627-GM31-車 wall」にする
4. 作業ディレクトリはプロジェクトルート（shader / assets がある場所）

パスは vcxproj に固定されています。
  Include: C:\directxtk\include ; C:\assimp\5.2.5\include
  Library: C:\directxtk\lib\x64\Release（Debug 時は ...\Debug）
           C:\assimp\5.2.5\lib

Assimp は pragma で assimp-vc143-mtd.lib をリンクしています。
Release 実行時も assimp-vc143-mtd.dll が必要です。

■ 実行時に必要な相対パス
- shader\ 以下
- assets\model\dojo\（忍者、番兵、木床、瓦、扉）
- assets\model\male_base_mesh.fbx
- assets\model\skydome.x（Shadows シーン）
- assets\dojo_layout.txt
- assets\dojo_lights.txt

■ 本線
Title の Start → Dojo（教程 → 扉）→ Result → Retry または Title

■ タイトルのその他
Shadows / Deaf Lane / Demos / World Scan / Backrooms / Bloom / Options / Credits
これらは技術試作です。提出動画の本線には入れません。

■ 本 ZIP に含めていないもの
- .vs（Visual Studio キャッシュ）
- x64 / 中間ファイル（obj, pdb, ilk）
- Git 履歴
- 提出用動画
- 道場プレイに使わない巨大なサンプルモデル（HAL / starwars / MMD 等）
