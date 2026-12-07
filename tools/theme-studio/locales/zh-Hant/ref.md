# 佈局主題參考

`screens` 定義整個選單佈局。每個檢視（`home`、`library`、`launch`、`all`）含 `top` 和 `bottom` 元素列表。`launch` 缺失時使用遊戲庫佈局，`all` 覆蓋在各檢視上。兩臺裝置都使用 640 × 480 邏輯座標，RG DS Plus 按 1.6 倍繪製。

| 型別 | 常用欄位 |
|---|---|
| `rect` | `fill`、`gradient`、`radius`、`border`、`shadow` |
| `text` | `text`、`font`、`size`、`align`、`wrap` |
| `image` | `src`、`fallback`、`fit`（如 `contain`、`cover`） |
| `group` | `children`、`layout`（`row` 或 `column`）、`gap`、`padding` |
| `list` | `item`、`source`（`systems`、`games`、`hints`、`range`）、`direction`、`scrollMode` |

共有屬性包括位置 `x`、`y`，尺寸 `w`、`h`，以及 `anchor`、`opacity`、`visible`、`if`、`clip`、`states`、`smooth` 和 `onTap`。`states` 中的 `when` 為真時覆蓋屬性。可用 `components` 定義重複使用的元素，透過 `use` 和 `with` 引用及傳參。

屬性可使用常量、以 `=` 開頭的表示式或帶花括號的模板，例如 `"scale": "=sel ? 1.1 : 1"` 或 `"text": "{game.title}"`。常見引用有 `sys.name`、`game.title`、`item.name`、`battery`、`clock` 和 `palette.ink`。使用 `vars` 定義自己的值。讀取 `time` 會持續重繪，應只在確實需要持續動畫時使用。

`input` 按檢視繫結按鈕，例如 `"input": {"library": {"down": "next"}}`。`hints` 定義按鈕說明，`behavior` 控制啟動、滾動和動畫穩定時間。START 和 SELECT 仍由系統處理。

此頁是中文速查。完整欄位、函式簽名、按鈕動作和限制見 English 下的 Reference。
