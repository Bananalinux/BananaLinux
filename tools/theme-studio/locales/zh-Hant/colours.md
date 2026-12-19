# Banana 主題顏色鍵

主題是儲存卡 `banana/themes` 中的 JSON 檔案，例如 `banana/themes/my-theme.json`。在「設定 → 顯示與聲音 → 主題」中按 `name` 選擇。可以複製 `ocean.json`、`sakura.json` 或 `terminal.json` 修改；系統原件在 `/usr/share/banana/themes`。儲存卡中的同名檔案覆蓋原件。0.5.0 內建的十個佈局主題為 `comic-panel`、`coral-reef`、`felt-table`、`neon-arcade`、`oak-bookshelf`、`orbital-hud`、`paper-notebook`、`phosphor-terminal`、`swiss-poster`、`vinyl-lounge`，均可在 Theme Studio 中開啟。

```jsonc
{
  "name": "My theme",
  "author": "you",
  "base": "dark",
  "accent": "#3cc6e8",
  "colors": { "screenBg": "#0b1d2a", "ink": "#e4f6ff" },
  "background": { "top": "mine/top.png", "bottom": "mine/bottom.png", "dither": false },
  "fonts": { "regular": "mine/MyFont-Regular.ttf", "medium": "mine/MyFont-Medium.ttf" },
  "logo": "mine/logo.png",
  "icons": { "nds": "mine/ds.png", "gba": "mine/gba.png" },
  "sounds": { "scroll": "mine/tick.wav", "fav": "off" }
}
```

`name` 預設時顯示檔名，`author` 暫不顯示。基礎調色盤 `base` 可為 `dark` 或 `light`。強調色影響選中項、徽標和啟動畫面，可填單個顏色（自動計算各色調）、`yellow`、`blue`、`red`、`green`、`purple`、`pink`，或顯式寫出 `base`、`light`、`dark`、`band`、`low` 五個顏色。沒有指定的顏色保持基礎調色盤值。

背景 PNG 或 JPEG 鋪滿兩屏（RG DS 640×480，RG DS Plus 1024×768），`dither` 控制點陣。字型用 TTF，徽標適配到下屏頂部的邊框。圖示建議約 128×128 的 PNG，用 `nds`、`gba`、`gbc`、`gb`、`snes`、`nes`、`megadrive`、`n64`、`psx`、`pico-8`、`ports` 等系統 ID；完整 ID 見 `banana/systems.conf.default`。音效用 WAV，可設 `scroll`、`select`、`back`、`fav`、`ready`、`insert` 或 `"off"`，在選單重啟後生效。

資源可用相對主題 JSON 的路徑或完整路徑。建議在 JSON 旁為主題放一個資源子目錄。資源不可用時僅其對應位置恢復預設。顏色支援 `#rgb`、`#rrggbb`、`#rrggbbaa`，後兩位是 00 到 ff 的不透明度。支援 `//` 和 `/* */` 註釋。主題無法讀取時顯示 Dark，原因記錄在 `banana/logs/banana-ui.log`。

## 按用途查詢顏色

| 部位 | 鍵及用途 |
|---|---|
| 螢幕 | `screenBg` 背景，`screenBand` 頂條，`screenFrame` 屏邊，`ditherA`、`ditherB` 點陣，`rule` 細線 |
| 文字 | `ink` 正文，`muted` 次要文字，`line` 暗線與文字，`edge` 亮輪廓，`navy` 最亮文字，`red` 警告 |
| 面板 | `panelBand`、`panelBody`、`panelLow` 是大面板的頂條、主體、底邊；`chipBand`、`chipBody` 是小面板和按鈕；`bubbleBand`、`bubbleBody`、`bubbleLow` 是架上的對話氣泡 |
| 遊戲架 | `sheetBase`、`sheetHi`、`sheetLo` 架上的底板，`trackBg`、`trackHi`、`trackShade` 滾動軌道，`railBg` 導軌，`slotOn` 選中槽，`faceMuted` 未選中的面鍵，`floor` 圖片下方陰影，`glint` 圖片反光 |
| 封面 | `frameBorder`、`frameBg` 封面邊框，`slotDark`、`slotLip` 卡槽，`cartLabel` DS 遊戲圖示下的標籤 |
| 收藏 | `favBorder`、`favBand`、`favBody`、`favInk` |
| 其他 | `meterBg` 電池和進度條，`brandBg` 徽標背景，`kbdBg`、`kbdInk` 鍵盤按鈕和字元，`blackish`、`shade35`、`shade40`、`shade45` 陰影 |
| 設定 | `onPick` 選中行文字，`onPickAccent` 選中行高亮文字；也使用 `ink`、`muted`、`line`、`edge`、`screen*`、`ditherA/B`、`panel*`、`bubble*`、`slotOn`、`kbd*` |

## 佈局主題

帶 `screens` 的主題根據系統、遊戲、選中項、時鐘、電池等資料，決定兩屏每個元素的佈局、外觀和動畫。參見 `canvas.json`、[製作主題](../../../../../docs/MAKE-A-THEME.md) 和[佈局主題參考](../../../../../docs/THEMES.md)。

主題顏色和字型適用於 Dark/Light（ROCKNIXDS Pixel）及設定頁。Carts 主題仍使用自己的外觀。同目錄的 `theme-builder.html` 可在瀏覽器中製作帶實時預覽的主題。
