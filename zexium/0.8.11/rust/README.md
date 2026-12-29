# Zexium Plugin SDK for Rust — v0.8.11

RustからZexiumのネイティブエフェクト、オブジェクト、イージングエンジン、数式エンジン、拡張プラグインを実装するSDKです。この文書は crate `zexium-sdk` が公開するAPIと、Zexium v0.8.11ホストが現在実装するABI契約を説明します。

> effect/objectはABI v2です。metadata文字列はUTF-8のpointer + byte length (`StrRef`) です。v1以前のeffect/object共有ライブラリと互換性はありません。旧プラグインはv0.8.11 SDKで再ビルドしてください。

## 1. 対応範囲

| 種別 | エントリポイント | ロード先 | 備考 |
|---|---|---|---|
| Effect | `zexium_effect_entry_abi2` | `effects/` | Slang、GPUリソース、ROI、音声コールバック |
| Object | `zexium_object_entry_abi2` | `objects/` | 標準描画後の追加描画hook |
| Easing engine | `zexium_easing_engine_entry` | `easings/`（実行ファイル基準） | 外部ロード。ホストは現在評価callbackのみ使用 |
| Expression engine | `zexium_expression_engine_entry` | 外部ライブラリの探索経路なし | ABI/API公開。ホストは組み込み評価器を利用 |
| Extension | `zexium_extension_create` | `plugins/` | egui UI、メニュー、イベント、編集セッション等。C ABIではない |

effect/object/easingの既定ディレクトリは実行ファイルの隣（macOSではResources配置を優先）です。Rust extensionの`plugins/`は起動時作業ディレクトリからの相対パスです。ネイティブ効果・オブジェクト・イージングでは `.so`, `.dylib`, `.dll` が探索対象です。拡張ローダーはネイティブライブラリを `plugins/` から読みます。

Rust effect/object/easing/expressionはC形式の関数テーブルを使います。一方、Rust extension entryは`Box<dyn ExtensionPlugin>`を返すRust ABIです。Rust ABIは言語間・コンパイラ間の安定ABIではないため、拡張はホストと互換性のあるRustツールチェーンでビルドしてください。プラグインはホストプロセス内で実行され、クラッシュ隔離境界ではありません。

## 2. Cargoプロジェクト

```toml
[package]
name = "my_effect"
version = "0.1.0"
edition = "2024"

[lib]
crate-type = ["cdylib"]

[dependencies]
zexium-sdk = { path = "../Zexium/sdk/zexium/0.8.11/rust" }
```

`zexium-sdk`のpreludeは共通ABI型、各種builder、拡張trait、export macroを公開します。

```rust
use zexium_sdk::prelude::*;
```

このSDK crateはeffect/object/easing/expression ABI crateとegui 0.36等を依存に含みます。プラグイン側で同名の型を別バージョンから直接構築せず、SDKからre-exportされた型を使ってください。

## 3. エントリポイントとABI共通規則

Effect/object/easing/expressionのexport macroは、正しいシンボル名の`#[no_mangle] extern "C"`関数を生成します。関数テーブル、metadata、文字列、スライス、Slangバイト列はロード中および呼び出し中に有効なメモリを指す必要があります。一般に静的データと`OnceLock`でテーブルを保持してください。

```rust
static VTABLE: std::sync::OnceLock<EffectVTable> = std::sync::OnceLock::new();
fn vtable() -> *const EffectVTable { /* VTABLE.get_or_init(...) のアドレス */ }
zexium_sdk::export_effect!(vtable);
```

`StrRef`と`FfiSlice`はポインターと長さを運ぶFFI型です。非空のslice/stringを作る際は、データが十分な長さで初期化済みであり、ホストが参照する期間中に移動・破棄されないようにします。`SlangSource`はSlang UTF-8バイト列の`FfiSlice<u8>`です。

エラーコードを返すABI callbackは、通常`0`を成功、非0を失敗として扱います。callbackの引数ポインターは、そのcallback中だけ借用できるものとして扱い、保持したり別スレッドへ渡したりしないでください。ホストから渡された未知の値、空配列、null pointerを検証してください。

## 4. パラメータスキーマ

`ParamSchema`は`key`, `label`, `kind`, `min`, `max`, `step`, `default_float`, `enum_options`を持ちます。effect schemaは`EffectParamSchema`、object property groupでは`ParamSchema`を使います。値callbackへ渡るパラメータはschema順の`f32`配列です。bool/enumもfloat表現（boolは0/1、enumはindex）です。文字列や色など非数値UIの値を同じ配列から取得できるとは限りません。

提供helper:

- `float_param(key, label, min, max, step, default)`
- `bool_param(key, label, default)` / `check_section_param(...)`
- `enum_param(key, label, options, default_index)` と `enum_options!(...)`。選択肢はNUL区切りUTF-8です。
- `color_param`, `text_param`, `path_param`
- `param_schema`はABIの全フィールドを直接指定します。

ABI kind番号: `Float=0`, `Bool=1`, `Color=2`, `Enum=3`, `Text=4`, `FilePath=5`, `Track=6`, `Separator=7`, `Group=8`, `Folder=9`, `Button=10`, `CheckSection=11`, `Data=12`, `TrackGroup=13`。Button/Group/Separator等の意味はホストUIに依存します。`Data`は汎用非表示値、`TrackGroup`は後続Trackを束ねるmarkerです。すべてのkindが同じ形式の数値入力を持つわけではありません。

## 5. Effect API

### 5.1 必須callbackと構築

`EffectVTableBuilder::new(meta, slang, uniform_size, pack_uniform)`を使います。`EffectMetaBuilder::new(id, name, category, schema, kind)`でmetadataを作り、任意で`.author()`, `.description()`, `.uuid()`, `.dummy()`, `.use_composition_camera()`を設定します。効果種別は`EffectKind::{Image, Audio, Both}`です。

```rust
static PARAMS: &[EffectParamSchema] = &[
    float_param("amount", "Amount", 0.0, 1.0, 0.01, 0.5),
];
static META: EffectMeta = EffectMetaBuilder::new(
    "com.example.tint", "Tint", "Color", PARAMS, EffectKind::Image,
).build();
static SHADER: &[u8] = include_bytes!("shader.slang");

unsafe extern "C" fn meta() -> *const EffectMeta { &raw const META }
unsafe extern "C" fn slang() -> SlangSource { ffi_slice(SHADER) }
unsafe extern "C" fn uniform_size() -> u32 { uniform_size_std(PARAMS.len() as u32) }
unsafe extern "C" fn pack(params: *const f32, count: u32, out: *mut u8) {
    unsafe { pack_uniform_std(params, count, out) }
}
```

`uniform_size_std(n)`は`ceil(n/4)*16` bytesです。`pack_uniform_std`はfloatを先頭からコピーし、16byte単位の残りをzero-fillします。Slang uniform structのalignment/layoutをこの規則と一致させてください。空入力の場合、出力サイズは0です。

### 5.2 標準画像effect Slang

必須entry pointは`vs_main`と`fs_main`。group 0のbinding契約:

| binding | 型 | 内容 |
|---:|---|---|
| 0 | `texture_2d<f32>` | 入力画像 |
| 1 | `sampler` | 入力画像sampler |
| 2 | uniform buffer | `pack_uniform`が生成するbytes |
| 3 | `texture_2d<f32>` | 補助画像。通常の標準経路ではRandom resource |
| 4 | `sampler` | 補助画像sampler |

Slangは実行時にGPU側で検証されます。binding、entry point、uniform layout、出力形式が不一致ならpipeline生成または描画に失敗します。`vertex_slang`を設定すると全画面描画のvertex Slangを差し替えます。

### 5.3 EffectVTableBuilderのoptional callback

| Builder method | 契約 |
|---|---|
| `requires_texture_param(fn)` | texture parameterが必要かを返すホスト向けcallback |
| `vertex_slang(fn)` | 全画面画像passのvertex Slangを返す |
| `compute(slang, dispatch)` | compute Slangとdispatch群数を返すcallbackを登録 |
| `custom_render(fn)` | render contextから任意pixel/compute passを実行 |
| `calc_roi(fn)` | 入力ROIと時間・downsample値から出力ROIを返す |
| `is_need_render_frame(fn)` | 0なら当該frameの画像/音声処理をskip。非0で処理 |
| `audio(&AudioVTable)` | 状態の生成・処理・破棄。ステレオの `f32` ブロックをその場で処理 |
| `on_property_edited(fn)` | 通常の値編集/writeback適用時に呼び出す |
| `on_property_restored(fn)` | history restore時に呼び出す。redoはedited通知 |
| `poll_writeback(fn)` | plugin側からproperty writebackをホストへ返す |
| `setup_accelerator(fn)` | accelerator handleを使う初期化hook |

`calc_roi`は画像effect chainのfragment描画範囲を制限します。downsample値はこのホストで1.0です。ROI外は既存出力を維持し、ROIが空ならpixel passを描きません。時間引数はlayer time in microsecondsです。`is_need_render_frame`は画像で呼ばれ、callbackの戻り値が0なら処理を省略します。音声sampleは`[-1,1]`を想定したステレオbufferで、pluginがその場で書き換えます。状態はクリップとeffectの組ごとにhostが1つ作り、再生位置が飛ぶと作り直します。通常は`audio_effect!`で定義します。非0の戻り値はエラーとしてログに記録されます。

`PropertyWriteback`のkeyはschema keyに対応する文字列、valueはfloat、`is_user_action`はユーザー操作として履歴化するかを示します。writeback件数が出力capacityを超えないようにし、keyメモリを呼び出し中有効にしてください。

### 5.4 GPU resourcesとcustom render

`EffectRenderContext`は`EffectRenderApi::from_raw`で借用viewにできます。`from_raw`はunsafeで、contextが有効なcallback内だけで呼びます。提供methodは`cache`, `exec_pixelshader`, `exec_computeshader`, `resource_size`, `get_resource_data`, `set_resource_data`, `release_resource`です。失敗は`RenderError::Host(code)`等の`Result`です。

| ResourceKind | 意味・形式 | 用途上の制約 |
|---|---|---|
| `Object` | 現在のeffect入力画像 | read専用のsource |
| `Named` | 呼び出し中の名前付きRGBA8Unorm画像 | pixel target / compute storage target / source |
| `Framebuffer` | 現在の出力画像（通常RGBA16F） | pixel shaderのtarget。compute storage target不可 |
| `TempBuffer` | 呼び出し中の一時RGBA8Unorm画像 | pixel/computeの中間resource |
| `Cache` | effect instance名前空間のVRAM常駐RGBA8Unorm画像 | フレーム間保持。名前・サイズを管理する |
| `Image` | 指定パスを画像decoderで読む画像 | source read用 |
| `Random` | 固定256x256の乱数画像 | read専用source |

Resource名・画像パスはUTF-8 `StrRef`で指定します。ResourceKindが名前を使わない場合nameは無視されます。CPU image APIのpixel formatはRGBA8 (4 bytes/pixel)です。CPU readbackでRGBA16F内部画像を読む場合は0..1をRGBA8へ変換します。幅・高さは0不可、pitchは`width*4`以上、buffer長は`pitch*height`以上です。GPU readbackは同期し、重いため毎フレームの大量呼び出しを避けてください。

`EffectCache`は`get_image(name)`, `create_image(name,width,height)`, `clear_image(name)`を提供します。keyはeffect instanceと名前で分離されます。サイズを変えると同名imageは再作成されます。clearまたはinstance/device終了時に解放されるため、長期所有権を前提にしないでください。`CacheImageRef.valid == 0`は未確保・失敗を示します。

**Pixel pass:** `exec_pixelshader` Slangは標準画像Slangと同じ`vs_main`/`fs_main`、binding 0..4 layoutを使います。最大2個のsourceを渡せます。省略sourceは入力画像とRandomです。targetはObject不可。Named/Temp/CacheまたはFramebufferを使います。targetと同じresourceをsourceにも指定するin-place read/writeは不可です。ROI scissorが適用されます。Framebuffer targetでは入力を先に出力へ保存し、ROI外を保ちます。CPU read/writeの形式は前記RGBA8です。

**Compute pass:** `cs_main`を使います。storage target群をbinding `0..N-1`、sampled texture群をその後、uniform bufferを最後に置きます。storage targetはRGBA8Unormで、Object/Framebuffer/Image/Randomは不可。targetと同一resourceをsourceにも指定できません。dispatchのx/y/zはすべて1以上である必要があります。workgroup sizeとdispatch総数が画像範囲を覆うか、Slang内で境界確認してください。shader側binding番号を引数個数と一致させます。

## 6. Object API

`ObjectMetaBuilder::new(stable_id,name,dimensionality,groups)`と`ObjectVTableBuilder::new(meta,vertex_count,slang,render)`で作ります。propertyは`property_group(id, schema)`で宣言します。optional callbackは`read_ref_layer`と`setup_accelerator`です。

Object Slangは`vs_main`/`fs_main`を実装し、group 0 binding 0にuniformを置きます。ホストの標準layoutは`mvp: mat4x4<f32>, opacity: f32, sides: f32, extrude_depth: f32, pad: f32, fill_color: vec4<f32>`です。頂点IDは`vertex_index`を使います。`vertex_count()`が標準描画頂点数です。

`render`は標準描画の置き換えではなく、標準描画後に追加drawを行うhookです。通常のobject描画、effect用offscreen object描画、および動画・画像・テキスト専用描画経路から呼ばれます。`RenderContext.vertex_count`はそのhookが描く頂点数です。contextの`render_pass_ptr`と`bind_group_ptr`はcallback中だけ有効なbackend内部pointerで、SDKでは型安全なwgpu参照に変換しません。backendとwgpu ABIを一致させたunsafeコード以外からdereferenceしてはいけません。`ObjectRenderContext`のaccessorはpointerをopaqueなまま返し、MVP、opacity、depth flag、ref-layer情報を読めます。現ホストではref-layer textureは未提供（null/count 0）です。

## 7. Extension API

Rust extensionは`ExtensionPlugin: Send + Sync`を実装して`export_extension!`で`zexium_extension_create`をexportします。entryはRust trait objectを返すため、C/C++や別Rust ABIとの互換を意味しません。

必須methodは`metadata()`と`init(ctx)`です。optional hookは`ui`, `on_event`, `on_command`, `on_file_drop`, `draw_preview_overlay`, `draw_timeline_overlay`, `shutdown`です。現ホストは`shutdown`をunload時に呼び出しません。外部resource cleanupはDrop等で行い、このhookに依存しないでください。`init`で各UI/command/drop/script登録を行います。

- **Panel**: `PanelDescriptor { id, title, default_size, default_open, placement }`。placementはFloatingWindow/Dockable/Sidebar。`ui(panel_id, egui::Ui, ctx)`でUIを描画します。
- **Menu/command**: MenuItemDescriptorは表示項目とcommand_idを結びます。CommandDescriptorは名前・説明・shortcut hintを登録します。実行時は`on_command`が呼ばれます。MenuLocationはmenu bar、Import/Export、timeline layer/clip context、property item contextを定義しますが、現ホストUIで表示に接続された箇所は画面ごとに限定されています。全variantが実画面に表示される保証はありません。pluginはcommand IDを照合し、自分宛でないcommandに成功を返さないでください。
- **EditSession**: `ExtensionContext.edit_session`がSomeの時のみ利用できます。ProjectInfo、cursor/selection、object/effect/property query、create/move/resize/delete/duplicate object、effect追加/削除/enable、parameter更新、scene作成/切替を提供します。変更APIは`Result`を返すため、無視せず失敗を処理してください。セッションがないイベントでtimeline変更を行う前提にしないでください。
- **ProjectStorage**: string/JSON/bytesをkey-valueで保持します。project保存に含める用途です。機密情報・大容量素材の格納場所ではありません。
- **File drop**: FileDropDescriptorで拡張子を登録します。`on_file_drop(path,layer,frame,ctx)`のtrueはpluginが処理を引き受けたことを示します。
- **Event/toast**: `on_event`でhostからdispatchされたproject/frame/scene/selection/object/file-drop/custom eventを受けます。`broadcast_event(name,json)`はExtensionContext内のoutgoing queueにcustom eventを追加しますが、v0.8.11 managerはこのqueueを他pluginへdispatchしていません。plugin間broadcastとしてはまだ利用できません。`show_toast`はExtensionManagerの通知文字列queueへ追加しますが、v0.8.11ではGUI toast表示側のconsumerがありません。画面通知としては利用できません。
- **Preview overlay**: `PreviewOverlayContext.painter`でegui描画し、`scene_to_screen_pos` / `screen_to_scene_pos`でscene座標を変換します。
- **Timeline overlay**: painter、可視frame、frame-to-x/layer-to-y変換、selection等を使います。
- **Lua関数**: `register_script_function`で一意な関数名を登録します。引数は`ScriptArgs`、値型はNil/Boolean/Integer/Number/String、戻り値は複数`ScriptValue`またはerror文字列です。整数と数値のaccessor間では変換されます。

ExtensionContextはcallback中だけ借用します。借用中のsession/contextを保存したり別スレッドへ移したりしないでください。UI hookはホストのUI更新中に呼ばれます。

## 8. Easing engine ABI

`EasingEngineVTable`は`meta`, `evaluate`, `open_editor_window`, `serialize`, `deserialize`, `free_bytes`, `free_keyframes`を持ちます。v0.8.11の外部easing loaderは共有ライブラリを`easings/`から読みますが、ホスト描画/編集コードが現在利用するのは`evaluate`です。editor/serialization/free callbackはABIに定義されていても、ホストの一般的な編集・保存経路に接続されていません。将来または独自host integrationでこれらを呼ぶ場合は、返却bufferを同じpluginの対応free callbackへ渡します。`KeyframeC`はframe/valueと任意payload pointer/lengthです。evaluateは任意frameの値を返し、該当データがない場合はfallbackを使います。

editor callbackはhost window handleとkeyframe列、完了callback/user_dataを受けます。完了結果の`EditResultC`はCancelまたはSuccessです。serialize/deserializeでpluginが確保した領域は必ず対応する`free_bytes`/`free_keyframes`で解放できるようにしてください。ホストへ渡したメモリを別allocatorで解放しないことが重要です。editor callbackの非同期寿命とuser_dataはホスト側呼出し契約内で管理してください。

## 9. Expression engine ABI

この版はexpression ABIと組み込み評価器を公開しますが、外部`zexium_expression_engine_entry` libraryを探索・登録するホストloaderはありません。macroと型は将来/独自host integration向けのABIです。

`ExpressionEngineVTable`は`meta`, `bind_host`, `compile`, `evaluate`, `release`を持ちます。compileはUTF-8 scriptの`StrRef`を受け、plugin内で管理するhandle (`u64`)を返します。evaluateはhandleと`ExpressionEvalContext { object_id, frame, time_seconds, current_value }`を受けてfloatを返します。handleは不要になった時にreleaseされます。無効handleやコンパイル失敗時の戻り値規約は、ホストが公開するAPI以上に拡張されていないため、plugin内で堅牢に扱ってください。

`ExpressionHostVTable`にはproperty参照、time、frame、fps、object layer queryがあります。`bind_host`で受けたテーブルpointerを保存する場合、ホストのbind契約の期間に限定し、callbackから再入する可能性を考慮してください。

## 10. Build、install、debug

```sh
cargo build --release
```

生成物はcrate名をOS形式にした共有ライブラリです。ホストを起動する作業ディレクトリまたは実行ファイルの探索先に応じた場所へ配置します。

```text
effects/   effect plugin
objects/   object plugin
easings/   easing engine
plugins/   Rust extension plugin
```

ロードに失敗した場合は、entry symbol、ABI版、metadata/sliceの寿命、OSアーキテクチャ、動的ライブラリ依存、Slang entry/binding、ホストが期待する配置先を確認してください。Native pluginのロード時ログはホスト標準ログへ出ます。effect/object/easing/expressionの共有ABIはC SDKとも対応します。

サンプルは`examples/effect_plugin.rs`, `examples/object_plugin.rs`, `examples/extension_plugin.rs`です。crate全体の型チェック例:

```sh
cargo check --manifest-path path/to/sdk/zexium/0.8.11/rust/Cargo.toml --all-targets
```

このcheckはSlangをGPUで実行したり、実ホスト上のUI/ABI挙動を保証したりしません。

## 11. ABI移行と安全上の注意

- effect/object v2ではmetadataのid/name/category/stable_idがpointer-length文字列です。旧レイアウトと混在させないでください。
- `#[repr(C)]`構造体のfield順・整数幅・enum discriminantを変更しないでください。互換を変更する場合はABI versionとentry symbolを更新する必要があります。
- C ABI callbackでpanicをunwindさせないでください。Rust側はcallback境界でpanicを捕捉するか、panicしない実装にします。
- ホスト提供pointerは契約に従い、null、length、寿命、alignmentを確認します。`unsafe` APIをcallback外で保持しません。
- GPU device/queue/backend pointerは型や寿命がABIから保証されません。独自backend操作は明示的にunsafeであり、portable APIではありません。
- プラグインはホストと同じ権限で実行されます。信頼できないlibraryをロードしないでください。

## License

[LICENSE](LICENSE)を参照してください。
