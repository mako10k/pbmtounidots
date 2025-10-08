# PBMtoUniDots リファクタリング計画

## 概要
このドキュメントは、pbmtounidotsプロジェクトの包括的なリファクタリング計画を記述します。
現在のコードベースの問題点を解決し、保守性、再利用性、拡張性を向上させることを目的とします。

## 現在のコード構造と問題点

### 既存ファイル構造
```
src/
├── pbmtounidots.c          (255行) - メインプログラム、点字出力
├── ppmtoterm24bitscolor.c  (19行)  - 24ビットカラー出力
├── ppmtoterm256color.c     (152行) - 256色出力（ディザリング付き）
├── ppmtoterm256colorpallette.c (134行) - 256色出力（パレット付き）
└── buffer.c                (248行) - メモリマップドファイル管理
```

### 特定された問題点

#### 1. pbmtounidots.c
- **長大な関数**: `black_and_white_to_unidots`(60行), `gray_to_unidots_by_floyd`(40行)
- **重複ロジック**: しきい値判定、ピクセル処理が複数箇所に散在
- **ハードコードされた定数**: RGB変換係数 (0.299, 0.587, 0.114)
- **UTF-8エンコーディング**: 手動での3バイト出力処理

#### 2. 共通機能の分散
- **エラーハンドリング**: 各プログラムで異なる方法
- **引数解析**: 類似のgetopt処理が重複
- **色変換処理**: RGB→グレースケール変換が複数箇所に存在
- **ファイルI/O**: 類似のNetPBM処理が分散

#### 3. メモリ管理
- **リソース管理**: 一貫性のないクリーンアップ処理
- **エラー時の処理**: メモリリークの可能性

## リファクタリング計画

### フェーズ1: 基盤整備 (優先度: 高)

#### 1.1 共通ヘッダーファイル作成 (`common.h`)
```c
// 共通定数
#define RGB_TO_GRAY_R 0.299
#define RGB_TO_GRAY_G 0.587  
#define RGB_TO_GRAY_B 0.114

// エラーコード
typedef enum {
    SUCCESS = 0,
    ERROR_FILE_NOT_FOUND,
    ERROR_INVALID_FORMAT,
    ERROR_MEMORY_ALLOCATION,
    ERROR_INVALID_ARGUMENT
} ErrorCode;

// 処理設定
typedef struct {
    double threshold;
    int mode;           // 0: floyd, 1: edge detect
    int inverse;
    int no_newline;
} ProcessingConfig;
```

#### 1.2 共通ユーティリティライブラリ (`utils.h`, `utils.c`)
```c
// RGB→グレースケール変換
sample rgb_to_gray(sample r, sample g, sample b);

// 安全なメモリ管理
void* safe_malloc(size_t size);
void safe_free(void** ptr);

// エラーハンドリング
void handle_error(ErrorCode code, const char* message);

// ファイルI/O
FILE* safe_open_file(const char* filename, const char* mode);
```

### フェーズ2: 機能分割とモジュール化 (優先度: 高)

#### 2.1 ピクセル処理モジュール (`pixel_processing.h`, `pixel_processing.c`)
```c
// しきい値適用
int apply_threshold(sample value, sample maxval, double threshold, int inverse);

// ピクセルビット取得
int get_pixel_bit(tuple **tuplerows, int row, int col, int rows, int cols, 
                  sample maxval, double threshold, int inverse);

// 点字オフセット計算
int calculate_braille_offset(int bits[8]);
```

#### 2.2 ディザリング処理モジュール (`dithering.h`, `dithering.c`)
```c
// Floyd-Steinbergディザリング
void floyd_steinberg_dither(tuple **tuplerows, int rows, int cols, 
                           sample maxval, double threshold);

// エッジ検出フィルター
void apply_edge_detection(tuple **tuplerows, int rows, int cols, sample maxval);
```

#### 2.3 出力処理モジュール (`output.h`, `output.c`)
```c
// UTF-8点字文字出力
void output_braille_char(int codepoint);

// ANSI カラー出力
void output_ansi_24bit_color(int r, int g, int b);
void output_ansi_256_color(int color_index);
```

### フェーズ3: メイン処理の再構築 (優先度: 中)

#### 3.1 処理パイプライン設計
```c
typedef struct {
    void (*process)(tuple **data, int rows, int cols, sample maxval, 
                   ProcessingConfig *config);
    const char *name;
} ProcessingStage;

// パイプライン実行
void execute_pipeline(ProcessingStage *stages, int stage_count, 
                     tuple **data, struct pam *inpam, ProcessingConfig *config);
```

#### 3.2 pbmtounidots.c の再構築
- メイン処理を小さな関数に分割
- 設定管理の統一
- エラーハンドリングの一貫性確保

### フェーズ4: 品質向上とテスト (優先度: 中)

#### 4.1 メモリ安全性向上
- RAII パターンの実装
- バッファオーバーフロー防止
- リソース自動解放

#### 4.2 テスト体系構築
- 単体テスト（各処理関数）
- 統合テスト（パイプライン全体）
- 回帰テスト（既存サンプルファイル）

### フェーズ5: ドキュメント整備 (優先度: 低)

#### 5.1 APIドキュメント
- 各モジュールの責任と使用方法
- 関数仕様書
- 使用例とサンプルコード

#### 5.2 アーキテクチャドキュメント
- モジュール間の依存関係
- データフロー図
- 拡張ガイドライン

## 実装順序

### ステップ1: 基盤整備
1. `common.h` 作成
2. `utils.h`, `utils.c` 作成
3. Makefile.am 更新

### ステップ2: 段階的移行
1. pbmtounidots.c に共通ヘッダー適用
2. 共通関数への置き換え
3. 動作検証

### ステップ3: 機能分割
1. ピクセル処理関数の分離
2. ディザリング処理の分離
3. 出力処理の分離

### ステップ4: 統合とテスト
1. 全モジュールの統合
2. 既存機能の動作確認
3. パフォーマンステスト

## 期待される効果

### 短期的効果
- **コード可読性の向上**: 関数が小さく、責任が明確
- **重複削除**: 共通処理の統一による DRY 原則の実現
- **エラー処理の統一**: 一貫したエラーハンドリング

### 長期的効果
- **保守性向上**: モジュール化による変更影響範囲の限定
- **再利用性向上**: 共通ライブラリの他プロジェクト利用
- **拡張性向上**: 新機能追加の容易さ
- **品質向上**: 統一されたコーディング規約とテスト体系

## リスク評価

### 技術的リスク
- **既存機能の破損**: 段階的移行とテストで軽減
- **パフォーマンス劣化**: プロファイリングと最適化で対応
- **ビルド複雑化**: 適切な依存関係管理で解決

### プロジェクト管理リスク
- **作業時間の増大**: 段階的実装で影響を最小化
- **機能追加の遅延**: 優先度を明確にして対応

## 成功指標

1. **コード行数**: 重複削除により全体の20%削減
2. **関数サイズ**: 平均関数行数を30行以下に
3. **テストカバレッジ**: 新規作成関数で80%以上
4. **ビルド時間**: 現状維持または改善
5. **既存機能**: 100%の互換性維持

---

*このドキュメントは、リファクタリング作業の進行に伴って更新されます。*