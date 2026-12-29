# Zexium Plugin SDK for C/C++ — v0.8.11

C99ヘッダーでZexiumのeffect、object、easing engine、expression engine、および基本的なCommon extensionを実装します。C++からは`extern "C"`を含むヘッダーをそのまま利用できます。

> effect/object ABIはversion 2です。metadata文字列は`zexium_str_ref_t { ptr, len }`（UTF-8 bytesとbyte length）です。v1以前のeffect/object共有ライブラリは互換ではなく、v2ヘッダーで再ビルドが必要です。ほかのentry symbolは各ヘッダーに定義されています。

## 1. 提供ファイル

```text
include/zexium/zexium.h              全ヘッダー
include/zexium/zexium_abi.h          共通型、parameter、resource、accelerator、cache
include/zexium/zexium_effect.h       effect vtable、render context、uniform helper
include/zexium/zexium_object.h       object vtableと追加描画context
include/zexium/zexium_easing.h       easing engine vtable
include/zexium/zexium_expression.h   expression engine vtable
include/zexium/zexium_extension.h    C Common extensionとAviUtl2互換宣言
examples/                             effect/object/extensionの例
```

`zexium_extension.h`はAviUtl2互換宣言も含みますが、ZexiumのC loaderが現在ロードするC extension契約は`zexium_c_extension_entry`が返す`zexium_common_plugin_table_t`です。Cから利用できるのはinit/exit/Tools commandおよびhost log/notification callbackです。Rust SDKのdockable panel、egui UI、EditSession、Lua関数、overlay等をこのC tableが提供するわけではありません。

## 2. Build

Linux:

```sh
cc -std=c99 -O2 -Wall -Wextra -fPIC -Iinclude -shared \
  -o libeffect.so examples/sample_effect.c
cc -std=c99 -O2 -Wall -Wextra -fPIC -Iinclude -shared \
  -o libobject.so examples/sample_object.c
cc -std=c99 -O2 -Wall -Wextra -fPIC -Iinclude -shared \
  -o libextension.so examples/sample_extension.c
```

`examples/Makefile`に同等のbuild/cleanがあります。WindowsではMSVCのDLL targetを使います。対象OS/architecture、C runtime、依存libraryをホストに合わせてください。C++は各entryのC linkageを保ちます。

## 3. Loader / entry point一覧

| Plugin | Symbol / macro | 既定ディレクトリ |
|---|---|---|
| Effect | `zexium_effect_entry_abi2` / `ZEXIUM_EFFECT_ENTRY_SYMBOL` | `effects/`（実行ファイル基準） |
| Object | `zexium_object_entry_abi2` / `ZEXIUM_OBJECT_ENTRY_SYMBOL` | `objects/`（実行ファイル基準） |
| Easing engine | `zexium_easing_engine_entry` / `ZEXIUM_EASING_ENGINE_ENTRY_SYMBOL` | `easings/`（実行ファイル基準。現在evaluate callbackのみ使用） |
| Expression engine | `zexium_expression_engine_entry` / `ZEXIUM_EXPRESSION_ENGINE_ENTRY_SYMBOL` | v0.8.11では外部ライブラリの探索経路なし |
| C Common extension | `zexium_c_extension_entry` | `plugins/`（起動時作業ディレクトリ基準） |

ネイティブeffect/object/easing loaderは`.so`, `.dylib`, `.dll`を探索対象とします。C extension loaderは現在`.so`, `.dll`, `.dylib`, `.aux2`を探索対象とします。effect/object/easingディレクトリは実行ファイル基準です（macOSではapp Resourcesを使う場合があります）。extensionの`plugins/`はホスト起動時の作業ディレクトリからの相対パスです。

各entryは静的vtableまたはtableへのpointerを返します。参照される全ての文字列、metadata、slice、shaderバイト列、callbackコードはホスト使用期間中有効でなければなりません。ロード対象プラグインはin-processのネイティブライブラリであり、サンドボックス化されていません。

## 4. 共通ABIとデータ表現

### 4.1 `zexium_str_ref_t` / slice

`zexium_str_ref_t`は`{ const uint8_t* ptr; size_t len; }`です。lengthはUnicodeコードポイント数ではなくbyte数で、NUL終端は前提としません。リテラルには`ZEXIUM_STR_REF_LITERAL("...")`を、NUL終端済みで生存期間が保証された文字列には`zexium_str_ref_make(c_string)`を使います。ユーザー向け文字列はUTF-8を前提とします。長さ0のrefはnull pointerでも構いません。

`zexium_ffi_slice_t`/`zexium_wgsl_source_t`は`{ ptr, len }`です。sliceの`len`は要素数、Slang sourceの`len`はbyte数です。pointerはその要素数分readableであり、ホストが使用する間有効である必要があります。

### 4.2 Enum値

数値をハードコードせず、ヘッダーの定数を使ってください。`zexium_param_kind_t`: `FLOAT=0`, `BOOL=1`, `COLOR=2`, `ENUM=3`, `TEXT=4`, `FILE_PATH=5`, `TRACK=6`, `SEPARATOR=7`, `GROUP=8`, `FOLDER=9`, `BUTTON=10`, `CHECK_SECTION=11`, `DATA=12`, `TRACK_GROUP=13`。Effect kindは`IMAGE=0`, `AUDIO=1`, `BOTH=2`。Dimensionalityは`2D=0`, `3D=1`, `BOTH=2`。

Accelerator backend値: `UNKNOWN=0`, `VULKAN=1`, `METAL=2`, `DX12=3`, `CPU=4`, `MOCK=5`。`zexium_accelerator_handle_t.version`は`ZEXIUM_ACCELERATOR_HANDLE_CURRENT_VERSION`と一致させます。device/queueはopaqueなbackend pointerであり、ホストが定義する寿命・backend契約下でのみ有効です。

`zexium_param_schema_t`はkey/label、kind、数値のmin/max/step/default、enum選択肢文字列を持ちます。enum選択肢はNUL区切りのUTF-8文字列です（例: `"soft\0hard"`、長さはコンパイラが付与する最終終端を含みません）。parameter callbackへ渡る値はschema順のfloat配列です。boolは慣例的に0/1、enumはindexです。文字列など非数値UIの値の格納はホスト依存であり、float配列に任意文字列が存在することを前提にしないでください。

## 5. Effect ABI

### 5.1 Metadata、vtable、uniformデータ

`zexium_effect_meta_t`はid/name/category、schema slice、`kind`、author/description/uuid、dummy flag、composition-camera flagを含みます。全ての文字列・schemaメモリはstaticに保ってください。entry関数からは安定した`zexium_effect_vtable_t`を返します。

vtableの必須fieldは`meta`, `slang`, `uniform_size`, `pack_uniform`です。optional callbackは`requires_texture_param`, `vertex_slang`, `compute_slang`, `compute_dispatch`, `custom_render`, `calc_roi`, `is_need_render_frame`, `process_audio`、property edited/restored通知、`poll_writeback`, `setup_accelerator`です。

`zexium_uniform_size_std(n)`は`ceil(n/4)*16`です。`zexium_pack_uniform_std`はこの領域をzero-fillしてから、先頭にn個のfloatをコピーします。このhelperは非zeroサイズに対して書き込み可能な出力pointerを期待し、その容量は関知しません。Slang uniform structのalignment/layoutをこのbytesに一致させてください。entryの実装は、dereference前にpointer/countを検証する必要があります。

### 5.2 標準画像Slang

Slangの必須entry pointは`vs_main`と`fs_main`です。group 0のbindingは次の通りです。

| binding | Slang型 | 内容 |
|---:|---|---|
| 0 | `texture_2d<f32>` | 入力画像 |
| 1 | `sampler` | 入力sampler |
| 2 | uniform buffer | packされたparameter bytes |
| 3 | `texture_2d<f32>` | 補助画像（標準経路ではRandomを供給） |
| 4 | `sampler` | 補助sampler |

`vertex_slang`は全画面vertex shaderを差し替えます。Slangは実行時にGPU側で検証され、entry名、binding、形式、uniform layoutが不一致の場合、pipeline生成または描画に失敗することがあります。

### 5.3 Optional callback

| Callback | 契約 |
|---|---|
| `compute_slang` + `compute_dispatch` | 後述のcompute経路。Slang entryは`cs_main` |
| `custom_render` | render contextを受け取り、pixel/compute/resource callbackを任意に呼び出せる |
| `calc_roi` | 入力ROI、parameter、layer time（microseconds）、downsample x/yから出力領域を返す。ホストはこの結果を画像fragment/scissor範囲として適用する |
| `is_need_render_frame` | 0を返すとそのframeをskip、非0で処理。画像・音声経路の双方で使用される |
| `process_audio` | in-placeのmono float sample列。ホストは左右チャンネルを別々に呼び出す |
| `on_property_edited` | 通常のproperty編集・writeback適用の通知 |
| `on_property_restored` | history restore時の通知。redoはedited通知を使う |
| `poll_writeback` | `out_cap`件までの`zexium_property_writeback_t`を書き込み、件数を返す |
| `setup_accelerator` | versioned accelerator descriptorを受け取る |

`calc_roi`は現在downsample factorとして1.0を受け取ります。空またはframe範囲外のROIはfragment処理なしという結果になり得ます。callbackが提供する容量を超えて確保しないでください。非0の`process_audio`戻り値はcallback失敗としてログに記録されます。

### 5.4 Render contextとresource

`zexium_effect_render_context_t`はcache pointer/identifierと、pixel shader、compute shader、resource size取得、resource data取得/設定、resource解放のcallbackを提供します。callback戻り値0は成功、非0は失敗です。Resource dataのbufferはRGBA8（4 bytes/pixel）です。幅・高さは正の値、pitchは`width*4`以上、呼び出し側bufferは`pitch*height`以上である必要があります。readbackはGPUを同期させることがあります。内部のRGBA16Fデータは、CPU操作に対して正規化された0..1のRGBA8へ変換されます。

| Resource kind | 意味 | 備考 |
|---|---|---|
| `OBJECT` | 現在のeffect入力 | read専用source |
| `NAMED` | 呼び出しscope内の名前付きRGBA8Unorm画像 | sourceまたはtarget |
| `FRAMEBUFFER` | 現在の出力（通常RGBA16F） | pixel target。compute storage target不可 |
| `TEMP_BUFFER` | 一時的なRGBA8Unorm画像 | 中間resource |
| `CACHE` | 名前付きVRAM常駐RGBA8Unorm画像 | instance名前空間＋名前で管理 |
| `IMAGE` | decoderが読み込む画像path | read/source |
| `RANDOM` | 固定256x256の乱数画像 | read専用 |

名前・パスはNAMED/CACHE/IMAGEで使用され、他のkindでは無視されます。`zexium_cache_handle_t`はget/create/clearの画像操作を持ちます。`identifier`はplugin instanceを分離するもので、plugin metadataのaddress等、安定した一意のidentityを使ってください。サイズを変えたcache createは既存entryを置き換えます。cache referenceはホスト所有のGPU resourceであり、CPU pixelメモリではありません。有効性は`valid`で示されます。

`exec_pixelshader`: shaderは`vs_main`/`fs_main`と、binding 0=入力texture、1=sampler、2=uniform、3=補助texture、4=samplerというlayoutを使います。最大2個のsource参照を渡せます。省略したsourceは現在のObject入力とRandomになります。Objectはtargetにできません。Named/Temp/CacheおよびFramebufferをtargetにできます。同一passで同じresourceをread/writeすることは拒否されます。ROI scissorが適用されます。Framebuffer出力は入力から初期化されるため、ROI外のpixelは既存内容を保ちます。

`exec_computeshader`: shader entryは`cs_main`です。storage targetはbinding `[0, target_count)`、sampled sourceはその後、uniform bufferは最後に配置します。storage targetはRGBA8Unormの Named/Temp/Cache resourceで、Object/Framebuffer/Image/Randomはtargetにできません。targetは、いかなるsampled sourceともaliasできません。dispatch group数はすべて非0である必要があります。global invocation idと画像寸法（constants/resourceで供給）を用いて、shader側で範囲外writeを防止する必要があります。ホストはworkgroup寸法を推論しません。

Slang pixel helperのconstantsはuniformの生bytesです。正しくalignmentされたstructを構築し、shaderが期待する正確なbyte長を渡してください。resource配列とconstantsは、呼び出し期間中有効なpointerを必要とします。

## 6. Object ABI

`zexium_object_meta_t`はstable_id、name、dimensionality、property group sliceを含みます。各property groupはgroup_idと`zexium_param_schema_t` sliceを持ちます。vtable fieldはmetadata、標準vertex_count、Slang、render hook、optionalなread_ref_layer、optionalなsetup_acceleratorです。

Object Slangのentry pointは`vs_main`, `fs_main`です。group 0 binding 0はuniform structで、ホスト標準layoutは`mvp: mat4x4<f32>, opacity: f32, sides: f32, extrude_depth: f32, pad: f32, fill_color: vec4<f32>`です。object種別のホスト契約で別途指定がない限り、`vertex_index`からgeometryを生成します。`vertex_count`は標準描画の頂点数を供給します。

`render`は標準描画の置き換えではなく、標準描画直後に呼ばれる追加描画hookです。通常のobject、effect用offscreen object、video/image/text専用描画経路から呼ばれます。contextはversion、render passおよびbind groupのopaque pointer、callback頂点数、MVP、opacity、depth flag、optionalなref-layer pointer/countを提供します。これらのpointerはcallback中だけ有効です。現ホストはref-layer pointerをnull/count 0のままにしています。これらはportableなグラフィックスAPI handleではなく、backend/API契約に厳密に一致させてコンパイルし、適切なunsafeな同期・寿命管理を行った場合にのみ使用してください。

## 7. Easing engine ABI

`zexium_easing_engine_vtable_t`はmetadata、evaluate、editor、serialize、deserialize、対応するfree callbackを必須とします。v0.8.11は外部easingライブラリをロードし、現在はその`evaluate` callbackのみを呼び出します。editor/serialization/free fieldは宣言されていますが、ホストの編集・永続化経路には接続されていません。`zexium_keyframe_t`はframe、value、opaqueなpayload pointer/lengthを含みます。`evaluate(keyframes,count,frame,fallback)`は補間された値を返します。editor完了はCANCELまたはSUCCESSを報告し、置換用keyframe配列を返します。host integrationがこれらのcallbackを呼び出す場合、plugin側が生成した配列/bytesを`free_keyframes`と`free_bytes`でそれぞれ解放する必要があります。確保と解放は同一allocator系列を使用し、keyframeデータ使用中はpayloadの所有権・寿命を有効に保ってください。

## 8. Expression engine ABI

ABIはSDKで宣言されていますが、Zexium v0.8.11には外部expressionライブラリの探索・登録経路がありません。ホストは現在、組み込みのexpression評価器を使用します。

`zexium_expression_engine_vtable_t`はmetadata、host binding、compile、evaluate、releaseを供給します。`compile`はUTF-8のStrRefを受け取り、opaqueな`uint64_t` handleを返します。`evaluate`はそのhandleと`{object_id, frame, time_seconds, current_value}`を受け取ります。`release`はhandleに対応するplugin側状態を解放します。hostテーブルはproperty値、time、frame、fps、object layerを問い合わせできます。無効なhandleやcompile失敗の扱いはplugin内で一貫した実装が必要です。このABIは別途のerror結果型を提供しません。

## 9. C Common extension

Zexiumの現行C extension adapterは`zexium_c_extension_entry()`をロードし、`zexium_common_plugin_table_t.struct_size`を検証します。`plugin_id`は非空のNUL終端文字列である必要があり、他のmetadata文字列はnullでも構いません。`init(host)`が0を返すと成功、非0で初期化を拒否します。`command`が存在する場合、ホストはplugin名を冠したTools/Pluginsメニュー項目を1つ登録し、選択時に`command(command_id)`を呼び出します。`exit()`は初期化済みpluginがunloadされる際に実行されます。command/exitの非0戻り値は、状況に応じてエラー扱いまたはshutdown時に無視されます。

`zexium_host_app_table_t`は`show_toast`, `log_info`, `log_error`を供給します。現行adapterでは、これらのcallbackはホストのログ出力に書き込まれます（toastは通知レベルのログであり、グラフィカルなポップアップは想定しないでください）。この基本tableは、panel、file drop、timeline編集、Lua、AviUtl2 ABIに関するC宣言をZexiumの対応機能に接続しません。それらのより高機能なnative extension APIはRust SDKでのみ利用できます。

## 10. Examples、install、troubleshooting

```text
examples/sample_effect.c       effect entryとshader契約
examples/sample_object.c       object entryと描画callback
examples/sample_extension.c    基本的なC Common extension
```

ライブラリはホストのplugin探索rootからの相対位置に配置します。

```text
effects/   effect
objects/   object
easings/   easing engine
plugins/   基本C extension
```

ロードに失敗した場合は、entry symbolの綴り・版、binary architecture、依存library、UTF-8 pointerの長さ・寿命、table layout、配置ディレクトリ、ホストの起動pathを確認してください。Cコンパイルの成功は構文とヘッダーの整合を確認するのみで、埋め込みSlangのコンパイルや実行時のGPU/ホスト互換性を保証しません。ABI変更時は対応するヘッダーで再ビルドし、異なるSDK版のstruct定義を混在させないでください。

## License

[LICENSE](LICENSE)を参照してください。
