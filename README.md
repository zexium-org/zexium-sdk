# Zexium SDK

Zexium プラグインSDKの入口です。v0.8.11の仕様は次の言語別READMEを参照してください。

- [Rust SDK v0.8.11 仕様書](zexium/0.8.11/rust/README.md)
- [C/C++ SDK v0.8.11 仕様書](zexium/0.8.11/c/README.md)

| プラグイン種別 | Rust | C/C++ | 既定の配置先 |
|---|---|---|---|
| エフェクト | 対応 | 対応 | `effects/`（実行ファイル基準） |
| オブジェクト | 対応 | 対応 | `objects/`（実行ファイル基準） |
| イージングエンジン | 外部ロード、評価に使用 | ABI公開 | `easings/`（実行ファイル基準） |
| 数式エンジン | ABI公開、組み込み評価器あり | ABI公開 | 外部libraryのloaderなし |
| 拡張プラグイン | Zexium拡張API対応 | 基本Common拡張のみ | `plugins/`（起動時作業ディレクトリ基準） |

v0.8.11のeasing loaderは外部libraryを読み込みますが、ホストが呼び出すのは評価callbackです。editor/serialization callbackは接続されていません。expression ABIは公開されていますが、外部expression libraryの探索・登録経路はありません。C SDKは共有C ABIを提供します。Rust拡張APIはRustの`ExtensionPlugin` traitを使うためC ABI互換ではありません。プラグインはホストのプロセス内で動き、ホストと同じCPUアーキテクチャ・OS ABIが必要です。

## このリポジトリでの版管理

SDKは `zexium/<version>/{rust,c}` にあります。古いSDK版のABIと混ぜず、ホストと同じ版のヘッダー・Rust crateを使用してください。effect/object ABI v2ではメタデータ文字列をfat pointerではなく、ポインターとバイト長の組で表現します。v1以前のeffect/objectプラグインはv2ホストにロードされません。

## 検証と責任範囲

各SDKディレクトリにはサンプルがあります。コンパイルが成功しても、プラグインのGPU処理、OS固有ABI、ホストとの実行時互換性まで保証するものではありません。Slangは実行時にGPUバックエンドで検証されます。詳細な安全条件とリソース形式は言語別仕様書を参照してください。
