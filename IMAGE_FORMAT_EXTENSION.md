# 画像形式拡張設計書

## 現在サポート済み
- PBM (Portable Bitmap) - 白黒ビットマップ
- PGM (Portable Graymap) - グレースケール
- PPM (Portable Pixmap) - カラー画像

## 追加可能な形式

### 1. 直接サポート可能 (NetPBM標準)
- PAM (Portable Arbitrary Map) - 任意チャンネル
- PNM (Portable aNyMap) - PBM/PGM/PPM統合形式

### 2. パイプライン経由でサポート可能
- JPEG (.jpg, .jpeg) - djpeg経由
- PNG (.png) - ImageMagick convert経由  
- GIF (.gif) - ImageMagick convert経由
- BMP (.bmp) - bmptoppm経由
- TIFF (.tiff, .tif) - ImageMagick convert経由
- WebP (.webp) - ImageMagick convert経由

### 3. 実装アプローチ

#### アプローチA: 内部変換機能追加
- pbmtounidotsに画像形式判定機能を追加
- 内部で適切な変換処理を呼び出し
- エラーハンドリングを統合

#### アプローチB: ラッパースクリプト作成
- 形式判定と変換を行うシェルスクリプト
- pbmtounidotsをバックエンドとして使用
- 複数形式に対応したフロントエンド

#### アプローチC: 設定ファイル方式
- 形式別変換コマンドを設定ファイルで管理
- 動的に変換パイプラインを構築
- ユーザーがカスタマイズ可能

## 推奨実装: アプローチA + 部分的B

1. **内部でPAM形式サポート強化** (すでに部分的に実装済み)
2. **外部コマンド統合機能**をC言語で実装
3. **ラッパースクリプト**で使いやすいインターフェース提供