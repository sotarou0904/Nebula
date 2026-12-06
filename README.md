# Nebula

DirectX 12 で動く自作のゲームエンジンです。前身の RD ENGINE（`D:\RD_ENGINE\claude`）を整理しながら少しずつ移植しています。

## ビルドと実行

1. `Nebula.sln` を Visual Studio 2026（v145 ツールセット）で開く
2. 構成を選んでビルドする
3. スタートアッププロジェクト `Sandbox` を実行する

| 構成 | 内容 |
| --- | --- |
| `Debug` | エディタ付き・最適化なし。`NEBULA_DEBUG=1` |
| `Release` | エディタ付き・最適化あり |
| `Game` | エディタを外したゲーム用（`NEBULA_EDITOR=0`、Release と同じ最適化） |

出力は `bin\<構成>\`、中間ファイルは `obj\<プロジェクト>\<構成>\` に置きます。

### テスト
`Tests` プロジェクトをビルドして `bin\<構成>\Tests.exe` を実行します（失敗した数が終了コードになります）。
```
bin\Debug\Tests.exe          すべて
bin\Debug\Tests.exe String   名前に "String" を含むものだけ
```
テストのファイルはエンジンと同じフォルダの並びに置きます（`Engine/src/core/utility/StringUtility.cpp` のテストは `Tests/src/core/utility/StringUtilityTests.cpp`）。

## フォルダ構成

プロジェクトのフォルダ（`Engine` など）は大文字で始め、それ以外のフォルダ（プロジェクトの中の `src/core` なども含む）は小文字にします。ファイル名は `Version.h` のように大文字で始めます（`main.cpp` だけは小文字）。

```
Nebula/
├─ Nebula.sln
├─ build/
│  └─ Common.props      全プロジェクト共通の設定（出力先・C++20・構成ごとの定義）
├─ external/            外部ライブラリ（移植に合わせて追加）
├─ Engine/              エンジン本体（静的ライブラリ Nebula.lib）
│  └─ src/
│     ├─ NebulaPch.h    プリコンパイル済みヘッダ
│     └─ core/          バージョン
│        ├─ debug/      アサート
│        ├─ log/        ログ（Logger と出力先）
│        └─ utility/    文字列・パスの操作
├─ Sandbox/             動作確認用のゲーム
├─ Tests/               自動テスト（TestFramework.h が小さな自前の仕組み）
├─ bin/                 出力（ビルドで作られる）
└─ obj/                 中間ファイル（ビルドで作られる）
```

## 名前の決まり

| RD ENGINE | Nebula |
| --- | --- |
| 名前空間 `rd` | `nebula` |
| マクロ `RD_` | `NEBULA_` |
| ファイル `RdPch.h` など | `NebulaPch.h` など |
| `RdEngine.lib` / `.dll` | `Nebula.lib` / `.dll` |

## 移植の状況

- [x] プロジェクトの土台（ソリューション・共通設定・Engine・Sandbox）
- [x] Tests（テストの仕組み）
- [ ] Core
  - [x] アサート
  - [x] 文字列・パスの操作（StringUtility / PathUtility）
  - [x] ログ（Logger 本体・出力ウィンドウとファイルへの出力。`logs/Nebula.log`、前回までは `logs/history/`）
  - [ ] 時間・ファイル・JSON・リフレクション・JobSystem・プロファイラ・クラッシュハンドラ
- [ ] Math
- [ ] Platform（ウィンドウ・入力）
- [ ] RHI（D3D12）
- [ ] Asset / Render
- [ ] Scene / Components / Runtime
- [ ] Audio / Physics / AI
- [ ] Editor（ImGui）とゲーム DLL の分離（Launcher）
