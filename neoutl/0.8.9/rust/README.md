# NeoUtl Plugin SDK (Rust) - v0.8.9

effect/objectはABI version 2（metadata文字列をpointer + lengthで表現）を使用します。version 1以前の共有ライブラリは読み込まれないため、現行SDKで再ビルドしてください。

NeoUtl 向けのオールマイティなプラグイン開発用公式 Rust SDK です。
本 SDK を利用することで、以下のすべての種類の NeoUtl プラグインを高速かつ型安全に作成できます：

1. **拡張プラグイン**:
   - egui ネイティブ UI パネル（浮動ウィンドウ／ドック可能）
   - プレビューおよびタイムラインキャンバスへの直接オーバーレイ描画
   - メニューバー（ファイル・編集・ツール・プラグイン）およびコンテキストメニューへの項目注入
   - ショートカットキー付きコマンド登録
   - トランザクション対応タイムライン自動編集（`EditSession`：自動 Undo/Redo）
   - プロジェクト保存連動のキーバリューストレージ（`ProjectStorage`）
   - 任意ファイルのドラッグ＆ドロップインターセプト（字幕、CSV、外部アセット等）
2. **エフェクトプラグイン**:
   - GPU ハードウェアアクセラレーション（WGSL シェーダー）
   - パラメータスキーマ定義（スライダー、カラーピッカー、チェックボックス、ドロップダウン）
   - リアルタイム ROI（描画領域）計算、オーディオ DSP 処理
3. **オブジェクトプラグイン**:
   - タイムライン上に配置可能な 2D / 3D 幾何形状、テキスト、メディアオブジェクト
   - 頂点バッファとシェーダーのカスタム描画
4. **イージングプラグイン**:
   - キーフレーム間の補間計算エンジン、カスタムグラフエディタ連携
5. **数式エンジン**:
   - プロパティ式評価、変数バインディング、数式構文解析

---

## 1. プロジェクトの始め方 (Cargo.toml)

プラグインは動的共有ライブラリ（Linux では `.so`、Windows では `.dll`、macOS では `.dylib`）としてビルドします。

```toml
[package]
name = "my_neoutl_plugin"
version = "1.0.0"
edition = "2024"

[lib]
crate-type = ["cdylib"]

[dependencies]
neoutl-sdk = { path = "path/to/sdk/neoutl/0.8.9/rust" }
```

---

## 2. 実装例

### (A) 拡張プラグイン

```rust
use neoutl_sdk::prelude::*;

#[derive(Default)]
pub struct SuperModPlugin;

impl ExtensionPlugin for SuperModPlugin {
    fn metadata(&self) -> ExtensionMetadata {
        ExtensionMetadata::new("com.example.super_mod", "スーパー拡張プラグイン")
    }

    fn init(&mut self, ctx: &mut ExtensionContext) -> Result<(), String> {
        // パネル登録
        ctx.register_panel(PanelDescriptor {
            id: "super_panel".to_owned(),
            title: "魔改造コントロール".to_owned(),
            default_size: [320.0, 240.0],
            default_open: true,
            placement: PanelPlacement::FloatingWindow,
        });

        // ツールメニューに登録
        ctx.register_menu(MenuItemDescriptor {
            id: "menu_align_clips".to_owned(),
            location: MenuLocation::MenuBar(MenuBarSection::Tools),
            label: "全クリップを整列".to_owned(),
            shortcut_hint: Some("Ctrl+Shift+A".to_owned()),
            command_id: "super_mod.align".to_owned(),
            enabled: true,
            checked: None,
        });

        Ok(())
    }

    fn ui(&mut self, panel_id: &str, ui: &mut egui::Ui, ctx: &mut ExtensionContext) {
        if panel_id == "super_panel" {
            ui.heading("⚡ 超拡張パネル");
            if ui.button("新規テキストクリップ作成").clicked() {
                if let Some(session) = &mut ctx.edit_session {
                    let cur = session.cursor_frame();
                    let _ = session.create_text_object("Hello NeoUtl!", 1, cur, 90);
                    ctx.show_toast("テキストを追加しました");
                }
            }
        }
    }
}

// エントリポイントのエクスポート
neoutl_sdk::export_extension!(SuperModPlugin);
```

### (B) エフェクトプラグイン

```rust
use neoutl_sdk::prelude::*;
use std::sync::OnceLock;

static PARAM_SCHEMA: &[EffectParamSchema] = &[
    float_param("intensity", "強度", 0.0, 1.0, 0.01, 0.5),
    bool_param("enabled", "有効", true),
];

static META: EffectMeta = EffectMetaBuilder::new(
    "custom_tint", "Custom Tint Filter", "Color", PARAM_SCHEMA, EffectKind::Image,
)
.author("NeoUtl Dev")
.description("Example WGSL color filter")
.uuid("com.example.custom_tint")
.build();

static WGSL_CODE: &[u8] = include_bytes!("shader.wgsl");
static VTABLE: OnceLock<EffectVTable> = OnceLock::new();

unsafe extern "C" fn meta() -> *const EffectMeta { &raw const META }
unsafe extern "C" fn wgsl() -> WgslSource {
    WgslSource { ptr: WGSL_CODE.as_ptr(), len: WGSL_CODE.len() }
}
unsafe extern "C" fn uniform_size() -> u32 { uniform_size_std(PARAM_SCHEMA.len() as u32) }
unsafe extern "C" fn pack_uniform(params: *const f32, count: u32, out: *mut u8) {
    unsafe { pack_uniform_std(params, count, out) }
}

pub fn get_vtable() -> *const EffectVTable {
    VTABLE.get_or_init(|| EffectVTableBuilder::new(meta, wgsl, uniform_size, pack_uniform).build())
}

neoutl_sdk::export_effect!(get_vtable);
```

### (C) オブジェクトプラグイン

```rust
use neoutl_sdk::prelude::*;
use std::sync::OnceLock;

static GROUPS: &[PropertyGroup] = &[];
static META: ObjectMeta = ObjectMetaBuilder::new(
    "com.example.shape", "Example Shape", Dimensionality::TwoD, GROUPS,
).build();
static SHADER: &[u8] = include_bytes!("shape.wgsl");
static VTABLE: OnceLock<ObjectVTable> = OnceLock::new();

unsafe extern "C" fn meta() -> *const ObjectMeta { &raw const META }
unsafe extern "C" fn vertex_count() -> u32 { 3 }
unsafe extern "C" fn wgsl() -> WgslSource { ffi_slice(SHADER) }
unsafe extern "C" fn render(_ctx: *const RenderContext) {}

fn vtable() -> *const ObjectVTable {
    VTABLE.get_or_init(|| ObjectVTableBuilder::new(meta, vertex_count, wgsl, render).build())
}
neoutl_sdk::export_object!(vtable);
```

`property_group`と`ParamSchema` helpersでプロパティ群を宣言できます。ホストは通常オブジェクト、エフェクト用オフスクリーン描画、動画・画像・テキスト専用描画の標準描画後に`ObjectVTable::render`を呼びます。これは追加描画hookで、標準描画の置き換えではありません。`vertex_count`は追加描画に使う頂点数です。ref-layer pointerは現状nullです。`render_pass_ptr`と`bind_group_ptr`はコールバック中のみ有効なwgpu内部ポインタで、同じwgpuバージョンを使うunsafeな統合コード以外からは扱えません。

---

### エフェクトの追加コールバック

`EffectVTableBuilder`は`compute`、`custom_render`、ROI計算、音声処理、プロパティ通知、writeback、アクセラレータ初期化も設定できます。GPUリソース型と`EffectRenderContext`を含むABIはRust/C両SDKから公開されています。Rustの`EffectRenderApi`はリソース操作をスライスと`Result`で扱え、`EffectCache`は名前空間付きVRAMキャッシュをラップします。

ホストの標準WGSLはfragment `fs_main`を使い、texture/samplerをbinding 0/1、uniformを2、補助画像texture/samplerを3/4に置きます。`compute()`を指定するとcompute WGSLを実行し、storage target群をbinding 0..N、sampled resource群を続くbinding、uniformを最後のbindingに置きます。WGSL側のentry pointは`cs_main`です。storage targetはRGBA8Unormです。`custom_render`のpixel shaderも標準の0..4配置と`vs_main`/`fs_main` entry pointを使います。

`ResourceRef::Object`は現在の効果入力、`Framebuffer`は現在の出力です。`Named`/`TempBuffer`/`Cache`はRGBA8Unorm画像、`Image`はメディアデコーダ経由の画像、`Random`はホスト生成の固定256x256テクスチャです。CPU read/write APIの画素形式はRGBA8で、RGBA16Fの内部画像は読み書き時に0..1へ変換されます。`get_resource_data`はGPU readbackのため同期します。

音声`process_audio`は音声クリップごとに呼び、現在は左右チャンネルを別々のmono配列として処理します。パラメータはスキーマ順のf32配列です。通常のプロパティ編集は`on_property_edited`、history undoは`on_property_restored`、redoは`on_property_edited`、writeback適用はedited通知を呼びます。

`calc_roi`の戻り値は連鎖する画像効果の描画範囲に反映され、標準fragment shaderとcustom pixel shaderのscissor領域を制限します。`is_need_render_frame`が0を返すフレームでは画像・音声処理を省略します。画像経路は`EffectKind::Image`と`Both`、音声経路は`Audio`と`Both`を処理します。`vertex_wgsl`はエフェクトの全画面描画pipelineで使われます。

コンパイル可能なスターター例は`examples/extension_plugin.rs`、`examples/effect_plugin.rs`、`examples/object_plugin.rs`にあります。

コンパイル可能なRustスターター例は`examples/extension_plugin.rs`、`examples/effect_plugin.rs`、`examples/object_plugin.rs`にあります。

## 3. ビルドと配置

```bash
# ビルド
cargo build --release

# NeoUtl本体の対応ディレクトリへコピー
# 拡張プラグインの場合:
cp target/release/libmy_neoutl_plugin.so path/to/NeoUtl/extensions/

# エフェクトプラグインの場合:
cp target/release/libmy_neoutl_plugin.so path/to/NeoUtl/effects/

# オブジェクトプラグインの場合:
cp target/release/libmy_neoutl_plugin.so path/to/NeoUtl/objects/
```
## ライセンス

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program. If not, see <https://www.gnu.org/licenses/agpl.html>.
