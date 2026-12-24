# EvMUTE

[![Build provenance: attested](https://img.shields.io/badge/build_provenance-attested-2ea44f?logo=github)](https://github.com/unagiworks/evmute/attestations)
[![Release: immutable](https://img.shields.io/badge/release-immutable-2ea44f?logo=github)](https://github.com/unagiworks/evmute/releases/latest)
[![SLSA Build L2](https://img.shields.io/badge/SLSA-Build_L2-blue)](https://slsa.dev/spec/v1.0/levels)

PC のスリープ・サスペンドやサインアウト・シャットダウン時にシステム音量を自動でミュートし、次回起動・復帰直後の不意なサウンド出力を防止する Windows 常駐ユーティリティです。

> EvMUTE is a Windows resident utility that automatically mutes system audio on suspend, sign-out, or shutdown to prevent unexpected sound output when you resume or start your PC.

- 公式サイト: https://www.unagiworks.net/evmute/
- 開発元: UnagiWORKS (Takamasa IMAMURA)
- 支援 / 寄付: https://github.com/sponsors/unagiworks

## 主な機能

- **サスペンド時の自動ミュート**: スリープ・休止状態（モダンスタンバイを含む）への移行時にシステム音量を消音します。
- **サインアウト／シャットダウン時の自動ミュート**: セッション終了時にシステム音量を消音します。
- **復帰時の通知と明示的なミュート解除**: 復帰時にミュート状態であればバルーン通知を表示し、タスクトレイアイコンの左クリック（または Windows 標準の音量操作）で消音を解除します。
- **テストサウンド再生**: ミュート解除時に確認用のテストサウンドを再生する設定に対応しています。
- **多言語対応**: 日本語（`ja-JP`）・英語（`en-US`）の UI、マルチランゲージ MSI インストーラー、HTML ヘルプ（`.chm`）を提供しています。

## 対応環境

- **OS**:
  - 通常版（MSI インストーラー）: Windows 10 / Windows 11
  - Microsoft Store 版（DesktopBridge / MSIX）: Windows 10 バージョン 1809（10.0.17763）以降 / Windows 11
- **アーキテクチャ**: `x86` / `x64` / `ARM64`

## ダウンロードしたファイルの検証 / Verifying downloads

[Releases](https://github.com/unagiworks/evmute/releases) で配布している MSI インストーラーは、GitHub Actions でビルドされ、次の 2 種類の証明（attestation）が付いています。[GitHub CLI](https://cli.github.com/)（`gh`）で検証できます。

> The MSI installers on the Releases page are built by GitHub Actions and carry the following attestations. You can verify them with the GitHub CLI.

- **Artifact attestations**（ビルドプロベナンス）: このリポジトリのワークフロー（`.github/workflows/msbuild.yml`）で、タグのコミットからビルドされたことを証明します。
- **Release attestations**（Immutable releases）: Release に添付されたファイルそのものであり、公開後に差し替えられていないことを証明します。

```powershell
# ビルドの出どころを検証 / Verify build provenance
gh attestation verify EvMUTE_x64_SETUP_V1_0_5_0.msi -R unagiworks/evmute

# Release の添付ファイルと一致するかを検証 / Verify the file matches the release asset
gh release verify-asset v1.0.5 EvMUTE_x64_SETUP_V1_0_5_0.msi -R unagiworks/evmute
```

ファイル名とバージョンは、ダウンロードしたものに合わせて読み替えてください。

## スタートアップ登録と設定の保存先

- **設定保存先（通常版）**: `HKEY_CURRENT_USER\SOFTWARE\UnagiWORKS\EvMUTE\<major 2桁>.<minor 2桁>`（例: `01.00`）
  - Microsoft Store 版では MSIX のレジストリ仮想化によりパッケージ専用領域へ保存されます。
- **スタートアップ登録（通常版）**:
  - perMachine / perUser インストール共通で、初回起動時に `HKEY_CURRENT_USER\SOFTWARE\Microsoft\Windows\CurrentVersion\Run`（値名 `EvMUTE`）へ登録されます。
  - タスクトレイメニューの「終了」を選択するとスタートアップ登録が解除されます。
- **アンインストール時の後処理（MSI 版）**:
  - 完全アンインストール時（アップグレード時は除く）に、現在のユーザーのスタートアップ登録および設定レジストリ（`HKCU\SOFTWARE\UnagiWORKS\EvMUTE`）が自動削除されます。

## リポジトリ構成

| パス | 内容 |
|---|---|
| `EvMUTE/` | EvMUTE 本体アプリケーション（C++23 / Win32 / ATL+WTL / Core Audio API / C++/WinRT） |
| `installer/` | WiX Toolset v5 によるマルチランゲージ MSI インストーラー（`en-US` / `ja-JP` 統合、`x86` / `x64` / `ARM64`） |
| `EvMUTEStorePackage/` | Microsoft Store 配布用の Windows Application Packaging プロジェクト（MSIX / DesktopBridge） |
| `WinHelp/` | Sandcastle Help File Builder (SHFB) による英語・日本語 CHM ヘルププロジェクト（ビルド済み `.chm` は `WinHelp/Help/` に同梱） |
| `third_party/` | 依存ライブラリおよびインストーラー用カスタムアクション DLL（`ElverWixUtilities`, `WTL`, `spdlog`, `WinReg`, `notificationicons`） |
| `before_build.ps1` | Git タグ・コミット情報から `EvMUTE/version.h` を自動生成・更新するビルド前スクリプト |

## ビルド方法

### 前提環境

- Windows（x64 / ARM64）
- Visual Studio 2026（MSVC `v145` ツールセット、C++ デスクトップ開発、ATL、Windows 10/11 SDK、.NET SDK / MSBuild）
- PowerShell（ビルド前イベントの `before_build.ps1` 実行に使用）
- Git（バージョン自動生成に使用）

### ソースコード取得

依存ライブラリはすべて `third_party/` に同梱されているため、通常どおりクローンするだけでビルドできます。

```powershell
git clone https://github.com/unagiworks/evmute.git
cd evmute
```

### コマンドラインビルド（MSBuild）

Developer Command Prompt / Developer PowerShell for Visual Studio から以下を実行します。

```powershell
# 1. NuGet パッケージの復元
msbuild EvMUTE.sln /t:Restore /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform="x64"

# 2. 本体アプリのビルド例（Debug / DesktopBridge Release）
msbuild EvMUTE.sln /m /p:Configuration=Debug /p:Platform="x64" /t:EvMUTE:Rebuild
msbuild EvMUTE.sln /m /p:Configuration="DesktopBridge Release" /p:Platform="x64" /t:EvMUTE:Rebuild

# 3. マルチランゲージ MSI インストーラーのビルド（x64 / x86 / ARM64）
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="x64" /t:installer:Rebuild
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="x86" /t:installer:Rebuild
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="ARM64" /t:installer:Rebuild
```

成果物の出力先:
- 本体バイナリ: `bin\<PlatformTarget>\<Configuration>\EvMUTE.exe`
- MSI インストーラー: `installer\bin\<Platform>\<Configuration>\EvMUTE_<arch>_SETUP_V<major>_<minor>_<build>_<revision>.msi`

> **補足**: ヘルプファイル（`WinHelp/Help/en-US/EvMUTE.chm`, `WinHelp/Help/ja-JP/EvMUTE.chm`）はリポジトリに同梱されているため、通常ビルド時に `WinHelp` プロジェクトをビルドする必要はありません。ヘルプを再ビルドする場合は Sandcastle Help File Builder (SHFB) および HTML Help Workshop が必要です。

## バージョニング

バージョンは 4 桁（`<major>.<minor>.<build>.<revision>`）で管理されます。

- **本体・MSI インストーラー**: `EvMUTE` ビルド前の `before_build.ps1` が `git describe --dirty --always --tag` を参照し、`EvMUTE/version.h` を自動更新します。
  - 直近のタグ（例: `v1.0.5`）上でのビルドでは 4 桁目が `0`（`1.0.5.0`）、タグから追加コミットがある場合はそのコミット数になります。
  - MSI の `ProductVersion` および出力ファイル名は `EvMUTE.exe` のファイルバージョンを自動で引き継ぎます。
  - GitHub Actions（`.github/workflows/msbuild.yml`）は `v*` タグのプッシュ時および手動実行（`workflow_dispatch`）時に動作します。
- **Microsoft Store パッケージ**: `EvMUTEStorePackage/Package.appxmanifest` で手動管理され、Store 提出要件に従い 4 桁目は `0` に固定しています。

## ライセンス

EvMUTE 本体は [MIT License](LICENSE.txt) のもとで公開されています。  
同梱サードパーティコンポーネントのライセンスについては [EvMUTE/res/LICENSE_SUMMARY.txt](EvMUTE/res/LICENSE_SUMMARY.txt) を参照してください。
