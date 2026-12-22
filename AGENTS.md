# AGENTS.md

このドキュメントは、EvMUTE リポジトリで作業する AI コーディングエージェント向けの技術ガイドおよび運用規約です。

## 1. プロジェクト概要

EvMUTE は、PC のスリープ／サスペンドおよびサインアウト／シャットダウン時にシステム音量を自動ミュートし、次回起動・復帰直後の不意なサウンド出力を防ぐ Windows 常駐アプリケーションです。

- **言語 / ツールチェーン**: C++23（`EvMUTE` は `/std:c++23`、`ElverWixUtilities` は `/std:c++17`、共通で `/utf-8`）、Visual Studio 2026（`VCProjectVersion` 18.0、MSVC `v145` ツールセット）、Windows 10/11 SDK
- **主要ライブラリ**: Win32 API、ATL / WTL (`third_party/WTL`)、Core Audio API (`MMDeviceAPI` / `endpointvolume`)、C++/WinRT (`Microsoft.Windows.CppWinRT`、DesktopBridge 構成のみ)、`spdlog` (`third_party/spdlog`)、`WinReg` (`third_party/WinReg`)、`notificationicons` (`third_party/notificationicons`、リポジトリに同梱)
- **対応 OS**: Windows 10 / Windows 11（`_WIN32_WINNT = 0x0A00`、MSVC `v145` は Windows 7 / 8.1 非対応。Store 版は Windows 10 1809 / `10.0.17763.0` 以降）
- **対応アーキテクチャ**: `x86` (`Win32`), `x64`, `ARM64`

## 2. ソリューションとディレクトリ構成

`EvMUTE.sln` には以下のプロジェクトが含まれます。

| プロジェクト | パス | 役割 |
|---|---|---|
| `EvMUTE` | `EvMUTE/EvMUTE.vcxproj` | 本体アプリ（Win32/WTL 常駐ウィンドウ）。出力先: `bin/<PlatformTarget>/<Configuration>/EvMUTE.exe` |
| `ElverWixUtilities` | `third_party/ElverWixUtilities/ElverWixUtilities.vcxproj` | MSI 用のネイティブカスタムアクション DLL（WiX v3 SDK 非依存、`msi.lib` 等のみ使用）。出力先: `bin/<PlatformTarget>/<Configuration>/ElverWixUtilities.dll` |
| `installer` | `installer/installer.wixproj` | WiX Toolset v5 (`WixToolset.Sdk/5.0.2`) インストーラー。`EvMUTE` と `ElverWixUtilities` に依存し、`en-US` / `ja-JP` 統合のマルチランゲージ MSI を生成 |
| `EvMUTEStorePackage` | `EvMUTEStorePackage/EvMUTEStorePackage.wapproj` | Microsoft Store 用 DesktopBridge / MSIX パッケージ（`x86|x64|arm64` バンドル） |
| `WinHelp` / `WinHelp_ja-JP` | `WinHelp/WinHelp*.shfbproj` | SHFB (`EWSoftware.SHFB`) による英語・日本語 CHM ヘルププロジェクト |

### `EvMUTE/` の主要ソースファイル

- `main.cpp`: エントリーポイント（`_tWinMain`）、COM / WTL 初期化、デバッグ用コンソール・`spdlog` 初期化
- `MainFrm.{h,cpp}`: 非表示メインウィンドウ（`CMainFrame`）、メッセージハンドリング（`WM_POWERBROADCAST`, `WM_QUERYENDSESSION`, `WM_ENDSESSION`, `WM_DEVICECHANGE`）、タスクトレイアイコン・メニュー制御
- `EvMUTE.{h,cpp}`: アプリケーションロジックおよび設定の永続化（レジストリ `HKCU\SOFTWARE\UnagiWORKS\EvMUTE\<major>.<minor>`、旧バージョンからのマイグレーション読み込みあり）
- `VolumeController.{h,cpp}`: Core Audio API（`IMMNotificationClient` / `IAudioEndpointVolume`）によるミュート制御
- `PowerSupport.{h,cpp}`: スリープ・休止状態（S4）・モダンスタンバイ通知の登録と状態遷移判定（Modern Standby 機では即時ミュートのため `GUID_CONSOLE_DISPLAY_STATE`（フォールバック `GUID_MONITOR_POWER_ON`）と `RegisterSuspendResumeNotification` を併用し、`isSuspended` フラグで二重発火を抑止）
- `LifeCycleManager.{h,cpp}`: 二重起動抑止、`HKCU\...\Run` へのスタートアップ登録／削除（通常版は perMachine / perUser 共通で初回起動時に `HKCU` 登録・終了時に削除、`_UWP` 版は `autoRunMode = false` で OS の `StartupTask` に委任）、コマンドライン引数解析
- `CAboutDlg.{h,cpp}`: バージョン情報・ライセンス表示ダイアログ
- `DPIScaleHelper.h`: Per-Monitor High DPI 補助
- `common/stdafx.{h,cpp}`: プリコンパイル済みヘッダー（全 `.cpp` に対し `<ForcedIncludeFiles>stdafx.h</ForcedIncludeFiles>` で強制インクルード）
- `version.h`: `before_build.ps1` によりビルド前に自動更新されるバージョン定義ヘッダー
- `EvMUTE.rc` / `EvMUTE.rc2`: UI リソースおよび `VS_VERSION_INFO` / ライセンステキストリソース

## 3. ビルドおよび検証手順

自動テストスイートは現時点で存在しないため、コード変更後は CI（`.github/workflows/msbuild.yml`）と同等の MSBuild コマンドで対象構成・プラットフォームのビルド成功を確認してください。

### 事前条件

- MSBuild は Visual Studio 2026（v18 / `v145`）の環境（Developer PowerShell 等）から実行する。

### 標準ビルドコマンド

```powershell
# NuGet パッケージ復元（packages.config と PackageReference の両方を復元）
msbuild EvMUTE.sln /t:Restore /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform="x64"

# EvMUTE 本体（Debug / DesktopBridge Release）
msbuild EvMUTE.sln /m /p:Configuration=Debug /p:Platform="x64" /t:EvMUTE:Rebuild
msbuild EvMUTE.sln /m /p:Configuration="DesktopBridge Release" /p:Platform="x64" /t:EvMUTE:Rebuild

# MSI インストーラー（EvMUTE + ElverWixUtilities を含めてビルド）
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="x64" /t:installer:Rebuild
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="x86" /t:installer:Rebuild
msbuild EvMUTE.sln /m /p:Configuration=Release /p:Platform="ARM64" /t:installer:Rebuild
```

### ビルド時の注意点

- **構成名・プラットフォーム名の差異**:
  - ソリューション構成 `DesktopBridge Release` は、`EvMUTE.vcxproj` 内部の構成名 `DesktopBridge` にマッピングされている。
  - ソリューション / `installer` の 32-bit プラットフォーム名は `x86`、C++ プロジェクト（`EvMUTE.vcxproj`, `ElverWixUtilities.vcxproj`）単体では `Win32`。
- **`_UWP` マクロと C++/WinRT**:
  - `DesktopBridge` / `DesktopBridge Debug` 構成では `_UWP` が定義され、`common/stdafx.h` で `winrt/*` ヘッダーと `windowsapp.lib` が有効になる。デスクトップ通常版と DesktopBridge 版の双方に影響する変更時は、両方の構成をビルド確認すること。
- **ログ出力（`ENABLE_LOGWINDOW`）**:
  - `_DEBUG` 定義時のみ `ENABLE_LOGWINDOW` が有効化され、デバッグコンソールおよび `%APPDATA%\UnagiWORKS\EvMUTE\evmute.log` へ `spdlog` 出力される。Release 構成では `SPDLOG_ACTIVE_LEVEL` が `SPDLOG_LEVEL_OFF` になる。
- **CHM ヘルプファイル**:
  - `WinHelp/Help/en-US/EvMUTE.chm` および `WinHelp/Help/ja-JP/EvMUTE.chm` はリポジトリにコミット済みであり、`EvMUTE` のビルド前イベント・`installer`・`EvMUTEStorePackage` から直接コピー／参照される。ヘルプ本文を変更しない限り `WinHelp` プロジェクトの再ビルドは不要。

## 4. バージョニングと `EvMUTE/version.h` の扱い

- `EvMUTE` のビルド前イベントで `before_build.ps1` が実行され、`git describe --dirty --always --tag` の出力をもとに `EvMUTE/version.h` の `/*$...$*/` 置換領域が自動更新される。
  - 形式: `<major>.<minor>.<build>.<revision>`
  - 4 桁目（`<revision>`）: 直近タグ（`v<major>.<minor>.<build>`）からの追加コミット数。タグ上のコミット（`-dirty` を含む）では `0`。
  - `BUILD_RELEASE`: タグ上かつクリーンな場合のみ `"-release"`、それ以外は `"-develop"`。
  - タグが 1 つも到達できない場合（タグ作成前のリポジトリ、`--depth` 付きの浅いクローンなど）はバージョンが `0.0.0.0`（`Incomplete-<hash>`）になる。CI の checkout は `fetch-depth: 0` を維持すること。
  - リリースタグは注釈付きタグ `v<major>.<minor>.<build>` とし、タグメッセージ（`BUILD_TAG_MESSAGE` に埋め込まれる）は `Release Version` を基本とする。
  - `version.h` の `BUILD_REPO` 行の目印は `SOURCE_REPOS` であり、`before_build.ps1` が置換する `BUILD_REPOS` ではないため固定値のまま（Debug ログ表示にのみ使用）。
- **`--assume-unchanged` に注意**:
  - `before_build.ps1` は `-AssumeUnchanged` 付きで呼ばれるため、ビルドを実行すると `git update-index --assume-unchanged EvMUTE/version.h` が自動適用される。
  - ビルドによる自動書き換え結果を誤ってコミットしないこと。
  - `EvMUTE/version.h` のマクロ定義やテンプレート構造自体を意図的に変更する場合のみ、事前に `git update-index --no-assume-unchanged EvMUTE/version.h` を実行する。
- **インストーラー / Store パッケージとの連動**:
  - `installer/Product.wxs` は `!(bind.fileVersion.EvMUTE_exe)` を使用するため、`EvMUTE.exe` のバージョンが `ProductVersion` と出力ファイル名（`EvMUTE_<arch>_SETUP_V*.msi`）に自動反映される。
  - `EvMUTEStorePackage/Package.appxmanifest` の `Version` は手動管理（`<AppxAutoIncrementPackageRevision>False</AppxAutoIncrementPackageRevision>`、4 桁目は `0` 固定）。

## 5. インストーラー（WiX v5 / `ElverWixUtilities`）固有の注意点

- `installer/installer.wixproj` は `en-US` と `ja-JP` の MSI をそれぞれビルドした後、インライン C# タスク（`GetMSIProductVersion`, `EmbeddedSatellites`）によって Windows Installer COM API 経由で `ja-JP` の `.mst` トランスフォームを `en-US` MSI に埋め込み、単一のマルチランゲージ MSI を生成する。
- **全言語対応のメジャーアップグレード定義（重要）**:
  - 日本語環境では埋め込みトランスフォーム `1041` により製品言語が `1041` として登録される。WiX の `<MajorUpgrade>` 要素は `<Package Language="1033">` を自動で `Upgrade.Language = 1033` に設定してしまうため、日本語版旧バージョンのアップグレード検知に失敗する。
  - そのため `installer/Product.wxs` では `<MajorUpgrade>` ではなく、`Language` 属性を省略（全言語対象）した `<Upgrade>` / `<UpgradeVersion>`（`WIX_UPGRADE_DETECTED` / `WIX_DOWNGRADE_DETECTED`）、ダウングレード防止 `<Launch>`、および `<RemoveExistingProducts After="InstallValidate" />` を明示的に使用している。これを `<MajorUpgrade>` へ戻さないこと。
- **スタートアップ登録とアンインストール時クリーンアップ**:
  - MSI 側では `HKLM\...\Run` / `HKCU\...\Run` の登録を行わず、初回起動時に `EvMUTE.exe` が `HKCU\...\Run` へ登録する仕様に統一されている。
  - 完全アンインストール時（`REMOVE="ALL" AND NOT UPGRADINGPRODUCTCODE`、`InstallFinalize` 後）に、`ElverWixUtilities` の `ElverWixRemoveUserStartup` / `ElverWixRemoveUserSettings` が `HKCU\...\Run\EvMUTE` と `HKCU\SOFTWARE\UnagiWORKS\EvMUTE`（および空であれば親キー `HKCU\SOFTWARE\UnagiWORKS`）を削除する。
- `installer/Product.wxs` の `<Binary Id="ElverWixUtilities" ...>` は `..\bin\$(var.Platform)\$(var.Configuration)\ElverWixUtilities.dll` を参照する（アーキテクチャごとにネイティブ DLL が埋め込まれる）。
- `UpgradeCode`（`{71CC867D-DB41-440E-8DE9-A17F0F6EE59A}`）は変更しないこと。新しい正式リリースで `ProductCode` を更新する際は、`installer/Product.wxs` 冒頭コメントの履歴に従う。

## 6. CI / リリース（`.github/workflows/msbuild.yml`）

- トリガーは `push.tags: ['v*']` と `workflow_dispatch` のみ。`permissions` は `contents: write`（Release 作成用）、`id-token: write` と `attestations: write`（artifact attestation 用）。
- **Artifact attestation**: `actions/attest@v4` で MSI（3 アーキテクチャ）と `.msixbundle` のビルドプロベナンスを生成する。GitHub Free / Pro / Team では公開リポジトリでしか使えないため、`if: ${{ !github.event.repository.private }}` でリポジトリが非公開の間はスキップされる。利用者は `gh attestation verify <ファイル> -R unagiworks/evmute` で検証できる。
- ビルド内容: `EvMUTE`（Debug / DesktopBridge Release、x64）、Store 用 MSIX（x86 / x64 / ARM64 と `.msixbundle` / `.msixupload`）、MSI インストーラー（x64 / x86 / ARM64）。MSI と MSIX は Actions の Artifact としてアップロードされる。
- **Store パッケージの secrets**: `MSIX_PFX_BASE64`, `MSIX_PFX_PASSWORD`, `MSIX_CERT_THUMBPRINT`, `MSIX_PACKAGE_IDENTITY_NAME`, `MSIX_PACKAGE_PUBLISHER`, `MSIX_TIMESTAMP_URL`。いずれも未設定でもビルドは通る（`MSIX_PFX_BASE64` が無ければ未署名、Identity 系が無ければ manifest の値をそのまま使用）。
- **manifest の書き換え**: Identity 系 secrets がある場合、`Package.appxmanifest` を書き換える前に `git update-index --assume-unchanged` を適用し、後続ビルドの `git describe --dirty` をクリーンに保つ。この順序を崩さないこと。
- **Release**: タグ push 時のみ、MSI を添付した下書き Release を `gh release create --draft --verify-tag --generate-notes` で作成する。同名の Release が既にあれば `gh release upload --clobber` で MSI を差し替える。リポジトリで Release immutability を有効にすると公開後の差し替え・タグの付け直しができないため、MSI の確認は下書きの段階で済ませる。

## 7. コーディング規約・文字コード

`EvMUTE/.editorconfig` のルールを厳守すること。

- **`*.cpp`, `*.h`, `*.hpp`**: UTF-8、CRLF、4 スペースインデント、末尾改行あり。
- **`*.rc`, `*.rc2`**: **UTF-16 LE（BOM 付き）**、CRLF、4 スペースインデント。UTF-8 で保存するとリソースコンパイル時に文字化けやエラーの原因になるため注意すること。
- **`*.ps1`**: UTF-8、CRLF、4 スペースインデント。
- **`third_party/notificationicons/include`**（`EvMUTE/.editorconfig` の対象外）: UTF-8（BOM 付き）、CRLF、タブインデント。既存の形式に合わせる。
- **`EvMUTE/res/LICENSE_SUMMARY.txt`**: UTF-8（BOM なし）、CRLF。About ダイアログで `CP_UTF8` として読み込む。
- **改行コード**: `.gitattributes` で全ファイル `-text`（Git は改行を変換せず、コミットした形のまま保存する）としているため、改行コードは各ファイルの側で守る必要がある。
  - **CRLF**: 本プロジェクトのソース・ビルド定義・リソース・ヘルプ一式。`EvMUTE/`、`installer/`、`third_party/ElverWixUtilities/`、`third_party/notificationicons/`（`.gitignore` を除く）、`WinHelp/`（`.aml`, `.content`, `.css`, `.shfbproj`）、`EvMUTEStorePackage/`、`EvMUTE.sln`、`before_build.ps1`、`LICENSE.txt`、`.gitattributes`。
  - **LF**: リポジトリ用の文書・設定（`README.md`, `AGENTS.md`, `.gitignore`, `.github/workflows/*.yml`）。
  - **配布元のまま**: `third_party/spdlog`（大半が LF）、`third_party/WTL`（CRLF）、`third_party/WinReg`（大半が CRLF、`LICENSE` のみ LF）。更新時も配布物の改行をそのまま使う。
  - 新しいファイルを追加するときは、同じフォルダの既存ファイルに合わせる。
- **CRLF / BOM の保持**: Git Bash の `sed -i` や一部の編集ツールは CRLF を LF に変えてしまうことがある。上記の CRLF のファイルを機械的に書き換える場合は、PowerShell などで文字コードと改行を明示して書き込み、`git ls-files --eol` で確認する。
- **`<windowsx.h>` は include しない**: マクロが ATL / WTL と衝突する。
- **ATL / WTL 名前空間**: `common/stdafx.h` で `_ATL_NO_AUTOMATIC_NAMESPACE` / `_WTL_NO_AUTOMATIC_NAMESPACE` が定義されているため、`ATL::` / `WTL::` を明示する。
- **サードパーティコードの編集方針**:
  - `third_party/WTL`, `third_party/spdlog`, `third_party/WinReg` は外部ライブラリのため、原則として直接改変しない（更新時は公式配布物で丸ごと置き換える）。
  - `third_party/ElverWixUtilities`（カスタムアクション DLL）と `third_party/notificationicons`（タスクトレイアイコン、旧サブモジュールを同梱したもの）は本プロジェクトで保守しており、必要に応じて編集してよい。
  - `EvMUTE/res/LICENSE_SUMMARY.txt`（About ダイアログに表示、UTF-8・CRLF）は `EvMUTE.exe` に含まれるライブラリのライセンス本文と一致させる。ライブラリの追加・更新時は合わせて更新する。
