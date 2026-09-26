# NeoUtl Plugin SDK (C / C++) - v0.8.9

C および C++ から NeoUtl のエフェクト、オブジェクト、イージングエンジン、数式エンジン、および基本的な共通拡張プラグインを開発するための SDK です。
C99 標準規格に準拠しており、GCC、Clang、MSVC 等の一般的な C/C++ コンパイラで追加ライブラリなしに共有ライブラリ（`.so` / `.dll`）をビルドできます。

---

ABI version 2 を使用します。effect/object ABIのmetadata文字列は`neoutl_str_ref_t`（UTF-8 pointer + byte length）で渡します。version 1以前のeffect/object共有ライブラリは読み込まれないため、SDK 0.8.9の現行ヘッダーで再ビルドしてください。entry symbolsは`neoutl_effect_entry_v2`と`neoutl_object_entry_v2`です。

## 1. ヘッダー構成 (`include/neoutl/`)

- `neoutl.h`: すべてのヘッダーを一度に読み込むマスターヘッダー
- `neoutl_abi.h`: 共通基本型（文字列参照 `neoutl_str_ref_t`、スライス `neoutl_ffi_slice_t`、パラメータ定義、ROI、ハードウェアアクセラレータ構造体）
- `neoutl_effect.h`: エフェクトプラグイン用 ABI（WGSL/コンピュート/カスタム描画コールバック、GPUリソース・VRAMキャッシュ契約、ユニフォームパック関数）
- `neoutl_object.h`: カスタムオブジェクト用 ABI（`neoutl_object_entry_v2`、幾何頂点、レンダーコンテキスト）
- `neoutl_easing.h`: イージング補間エンジン用 ABI（`neoutl_easing_engine_entry`、キーフレーム補間）
- `neoutl_expression.h`: 数式評価エンジン用 ABI（`neoutl_expression_engine_entry`）
- `neoutl_extension.h`: 基本的な共通拡張ABIと AviUtl2 互換構造体。NeoUtl がロードするC拡張は`neoutl_c_extension_entry`で、初期化・終了・Toolsメニューコマンドとホストログ通知を利用できます。ドッキングパネル、ファイルドロップ、Lua登録、タイムライン編集などの高機能拡張はRust SDK側の`neoutl_extension_create`が必要です。

---

## 2. コンパイル方法

### Linux (GCC / Clang)

```bash
# エフェクトプラグインのビルド例
gcc -O2 -Wall -Wextra -fPIC -Iinclude -shared -o libsample_effect.so examples/sample_effect.c

# オブジェクトプラグインのビルド例
gcc -O2 -Wall -Wextra -fPIC -Iinclude -shared -o libsample_object.so examples/sample_object.c
```

### Windows (MSVC)

```cmd
cl /O2 /LD /Iinclude examples\sample_effect.c /Fe:sample_effect.dll
```

### CMake を使用する場合

```bash
cd examples
mkdir build && cd build
cmake ..
cmake --build .
```

---

## 3. エフェクトABIの状態

GPUリソース参照、VRAMキャッシュ、コンピュート、カスタム描画、ROI、フレーム要否、音声処理、プロパティ通知はホスト実行経路に接続されています。ROIは画像effect passのfragment領域に反映され、オブジェクトの`render`は標準描画後の追加描画として通常・動画・画像・テキスト経路で呼び出されます。

## 4. NeoUtl へのプラグイン配置

ビルドされた共有ライブラリ（`.so` または `.dll`）を NeoUtl の各フォルダに配置します：

- **エフェクトプラグイン**: `NeoUtl/effects/`
- **オブジェクトプラグイン**: `NeoUtl/objects/`
- **基本C拡張プラグイン**: `NeoUtl/plugins/`（`neoutl_c_extension_entry`をエクスポート）
- **イージングプラグイン**: `NeoUtl/plugins/easing/`

## ライセンス

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program. If not, see <https://www.gnu.org/licenses/agpl.html>.
