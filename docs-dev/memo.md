# Memo 2026/01/06

VCV Rack「墨道」モジュールの開発が完了しました

## 作成されたファイル

|ファイル	|内容   |
|----|----|
|Bokudo/src/BokudoCanvas.cpp	|メインモジュール（CV処理、筆シミュレーション、キャンバス描画）|
|Bokudo/src/plugin.cpp	|プラグイン初期化|
|Bokudo/src/plugin.hpp	|ヘッダー|
|Bokudo/res/BokudoCanvas.svg	|パネルデザイン（20HP、ダークテーマ）|
|Bokudo/Makefile	|ビルド設定|
|Bokudo/plugin.json	|プラグインメタデータ|

## 使い方
1. VCV Rackを起動
1. モジュールブラウザで「Bokudo」を検索
1. BokudoCanvasモジュールを追加

- CV入力を接続:
- X/Y: LFOやシーケンサーで座標を制御
- PRES: エンベロープやLFOで筆圧を制御
- GATE: トリガーで筆を上げ下げ

## 次のステップ（将来の拡張）
- 音声出力（描画座標から音を生成）
- ゲームパッド入力対応
- Export機能（画像保存）
- VCV Rackを起動して動作確認してみてください！