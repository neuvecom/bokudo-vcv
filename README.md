# Bokudo 墨道 - VCV Rack Module

CV制御による書道シミュレーションモジュール for VCV Rack 2.x

## 概要

ゲームパッドやLFO、シーケンサーなどのCV入力で筆を操作し、モジュール内のキャンバスに書道を描画できるモジュールです。

## 機能

- **CV入力**
  - X: X座標 (-5V〜+5V)
  - Y: Y座標 (-5V〜+5V)
  - PRES: 筆圧 (0V〜10V)
  - GATE: 筆を紙に付ける/離す

- **パラメータ**
  - SIZE: 筆サイズ
  - INK: 墨の濃度
  - SMTH: スムージング量

- **筆シミュレーション**
  - Hermite筆圧曲線
  - 入り抜き補正
  - スムージング

## ビルド方法

```bash
# VCV Rack SDKをダウンロード
curl -LO https://vcvrack.com/downloads/Rack-SDK-latest-mac-arm64.zip
unzip Rack-SDK-latest-mac-arm64.zip

# ビルド
cd Bokudo
make

# インストール
make install
```

## ライセンス

GPLv3

## Credits

- 筆シミュレーションロジック: [Design-sho-do](https://github.com/neuvecom/Design-sho-do)より移植
