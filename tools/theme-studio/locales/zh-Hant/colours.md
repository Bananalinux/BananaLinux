# 顏色鍵

`base` 選擇 `dark` 或 `light` 基礎調色盤，`accent` 設定強調色。`colors` 覆蓋單獨的顏色鍵。允許 `#rgb`、`#rrggbb` 和 `#rrggbbaa`，其中末兩位從 `00`（透明）到 `ff`（不透明）。

| 部分 | 示例 |
|---|---|
| 螢幕與點陣 | `screenBg`、`screenBand`、`screenFrame`、`ditherA`、`ditherB` |
| 文字與邊線 | `ink`、`muted`、`line`、`edge`、`navy`、`red` |
| 面板與按鈕 | `panelBand`、`panelBody`、`panelLow`、`chipBand`、`chipBody` |
| 遊戲架及封面 | `sheetBase`、`trackBg`、`slotOn`、`frameBorder`、`frameBg` |
| 收藏、鍵盤和選擇 | `favBorder`、`favInk`、`kbdBg`、`kbdInk`、`onPick`、`onPickAccent` |

顏色也會影響設定頁及螢幕鍵盤。搭配淺色背景時，確保文字顏色有足夠對比度。表示式中透過 `palette.<name>` 引用顏色。完整清單見 English 下的 Colour keys。
