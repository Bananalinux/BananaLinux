# 佈局主題

佈局主題用 JSON 繪製整個選單。引擎提供系統、遊戲、選中項、時鐘和電量等資料，並處理按鈕與繪製。主題決定元素的位置、外觀與運動。包含 `screens` 的是佈局主題，否則是基於 Pixel 外觀的顏色主題。新手參見[製作主題](MAKE-A-THEME.md)，完整示例可複製 `/usr/share/banana/themes/canvas.json`，新卡上的副本在 `banana/themes/`。

## 在電腦上試用主題

用 `make ui` 為電腦構建 banana-ui。以下命令用虛構遊戲庫將主題渲染為 PNG：

```sh
ui/tests/fixture.sh /tmp/fx
ui/banana-ui --headless /tmp/shot- --size 640x480 --assets ui/assets/rnds --banana ui/assets/banana \
    --systems system/rootfs/etc/banana/systems.conf --roms /tmp/fx/roms --data /tmp/fx/data \
    --theme my-theme.json --script "home 0; wait 1000; shot home; press a; wait 1000; shot lib"
```

每個 `shot` 寫出 `<prefix><name>-top.png` 和 `-bot.png`。錯誤以 `banana-ui: theme: ...` 輸出。設定 `"debug": true` 後也會在上屏用紅字顯示。

## 檔案結構

```jsonc
{
  "name": "My theme",
  "base": "dark", "accent": "#7c9cff", "colors": { ... }, "fonts": { ... }, // 設定頁配色與字型
  "font": "inter", // 文字元素的預設字型
  "vars": { "bg": "#10131c", "hi": "=accent" }, // 表示式可用的命名值
  "components": { "chip": { ... } }, // 可透過 "use": "chip" 複用
  "input": { "library": { "down": "next", "up": "prev" } },
  "hints": { "home": [["A", "Open"], ["Y", "Favorite"]] },
  "behavior": { "launchMs": 900, "scrollMs": 70, "settleMs": 600, "fps": 30, "wrap": false,
                "extraHints": true, "cues": { "insert": 560 } },
  "screens": {
    "home":    { "top": [ ... ], "bottom": [ ... ] },
    "library": { "top": [ ... ], "bottom": [ ... ] },
    "launch":  { "top": [ ... ], "bottom": [ ... ] }, // 可選，未定義時沿用遊戲庫
    "all":     { "top": [ ... ] } // 畫在所有檢視上方
  }
}
```

支援 `//`、`/* */` 註釋和末尾逗號。兩款掌機都用寬 640、高 480 的邏輯單位；RG DS Plus 的 1024×768 螢幕按 1.6 倍清晰繪製文字和形狀。

## 值：字面量、表示式與模板

- 字面量，例如 `"x": 20`、`"fill": "#202430"`、`"text": "Systems"`。
- 以 `=` 開頭的表示式，例如 `"x": "=320 + pos * 160"`、`"fill": "=sel ? accent : '#202430'"`。
- 帶花括號的模板，例如 `"text": "{game.plays} plays · {game.time}"`。用 `{{` 表示花括號。

表示式支援數字、字串（單引號或雙引號）、顏色、算術 `+ - * / %`（`+` 也連線字串）、比較 `== != < <= > >=`、邏輯 `&& || !` 和 `a ? b : c`。

| 類別 | 函式 |
|---|---|
| 數學 | `min max clamp(v,lo,hi) abs floor ceil round(v,digits) sqrt pow sign mod(a,b) sin cos sind cosd lerp(a,b,t) step(edge,x) smoothstep(a,b,x)` |
| 動畫 | `progress(ms_ago, duration)` 輸出 0 到 1；`easeIn easeOut easeInOut easeOutBack easeOutElastic bounce` 處理 0 到 1；`pulse(time, period)` 輸出 0→1→0 |
| 顏色 | `mix(c1,c2,t) alpha(c,a) lighten(c,t) darken(c,t) rgb(r,g,b) rgba(r,g,b,a) hsl(h,s,l[,a])` |
| 文字 | `upper lower len substr(s,from,n) contains(s,part) replace(s,a,b) pad(n,width[,char]) fixed(n,digits) plural(n,'game') str num` |
| 選擇 | `if(c,a,b) pick(i,a,b,c...) either(a,b,...)`，`either` 返回首個非空值 |

顏色可用 `#rgb`、`#rgba`、`#rrggbb`、`#rrggbbaa`、`rgb(...)`、`rgba(...)`、`transparent` 或部分顏色名。

## 表示式可讀取的內建值

| 名稱 | 含義 |
|---|---|
| `view` | `home`、`library` 或 `launch` |
| `W`, `H`, `screen` | 邏輯尺寸 640×480；上屏為 0，下屏為 1 |
| `time` | 選單啟動後的毫秒數；使用後按 `behavior.fps` 持續重繪，僅適合持續動畫 |
| `clock`, `date` | 依設定顯示 `13:01` 或 `01:01 PM`，以及類似 `10/02` 的日期 |
| `battery`, `charging`, `batteryMode` | 電量百分比（-1 為未知）、正在充電時為 1、按設定顯示 `icon` 或 `text` |
| `online`, `motion`, `brand` | Wi-Fi 線上、設定中的動畫選項、版本標識 |
| `accent`, `accent.light/.dark/.band/.low` | 設定或主題的強調色 |
| `palette.<name>` | 調色盤顏色，如 `palette.ink` |
| `cursor`, `count`, `scroll` | 當前選中的索引、當前列表長度及平滑滾動位置，移動中可為小數 |
| `moved`, `entered`, `dir` | 距最近一次移動和進檢視的毫秒數，以及移動方向（1 或 -1） |
| `launch.progress`, `launch.t` | 啟動檢視進度（0 到 1）和已過毫秒數 |
| `empty`, `empty.title`, `empty.hint` | 遊戲庫是否為空，以及空列表標題和提示 |
| `systems.count`, `games.count` | 系統數、遊戲數 |
| `sys.*` | 當前系統：`id name maker color icon games played time fav app hasResume resumeTitle resumeEyebrow resumeArt resumeBox resumeCart resumeLabel index` |
| `game.*` | 遊戲庫或啟動檢視的當前遊戲：`title sub plays last time art box cart label icon rom romIcon achA achB achLabel achProgress fav index systemId systemName` |
| `item.*`, `i`, `n`, `sel`, `rel`, `pos`, `first`, `last`, `ix`, `iy` | 列表項自己的系統或遊戲欄位（按鈕提示用 `key label`）、索引、總數、選中狀態、距離選中項的位置（`rel` 為整數，`pos` 平滑過渡）、首尾狀態及列表分配的位置 |
| `vars` 中的變數及元件的 `with` 引數 | 自定義值 |

`sys.icon`、`game.art` 等引用返回完整路徑，主題資源使用相對於 JSON 的路徑。`game.romIcon` 是從 DS ROM 取得的原始圖示。

## 元素

元素物件的 `type` 可為 `rect`、`text`、`image`、`group` 或 `list`。省略型別時，由 `children`、`text`、`src`、`source` 依次推斷，否則按矩形處理。元素陣列等同於組。

| 共有屬性 | 作用 |
|---|---|
| `x`, `y`, `w`, `h` | 在父元素內的位置和尺寸，可用單位數或 `"50%"`；矩形與組缺少寬高時填滿父元素，文字按行確定尺寸 |
| `right`, `bottom` | 距父元素右側或底部的距離；例如同時設定 `x` 和 `right` 且省略 `w` 時會拉伸 |
| `anchor`, `ax`, `ay` | `x`、`y` 對應的錨點，如 `center`、`top right`、`bottom` 或 0 至 1 |
| `scale` | 圍繞錨點縮放元素與子元素 |
| `opacity` | 0 至 1，與子元素自身的不透明度相乘 |
| `visible`, `if` | 為假時元素及後代都不繪製 |
| `clip` | 裁掉超出元素方框的子內容 |
| `states` | 條件覆蓋，例如 `[{"when":"=sel","fill":"#fff","scale":1.1}]`；最後一個匹配項優先 |
| `smooth` | `{"x":120,"scale":90}` 等毫秒時間常數，也可用同一數值作用於 x、y、w、h、opacity、scale |
| `onTap` | 觸控時模擬 `a`、`b`、`left` 等按鈕 |
| `use`, `with` | 引用元件，元素自己的屬性覆蓋元件值；`with: {"label":"Play"}` 可傳入表示式名值 |

### rect

`fill`（或 `color`）、`gradient: {"angle":180,"stops":["#000","#123 40%","#fff"]}`（CSS 角度，180 為從上到下）、`radius`（數值、膠囊或圓形用 `"50%"`，也可用 `[tl,tr,br,bl]`）、`border` 與 `borderColor`（或 `border: {"width","color"}`）、`shadow: {"x","y","blur","spread","color"}`。

### text

`text`、`font`、`size`、`color`、`align`（在 `w` 內取 `left`、`center`、`right`）、`valign`（在 `h` 內取 `top`、`middle`、`bottom`）、`upper`、`spacing`（字距）、`wrap`、`maxLines`、`lineHeight`、`ellipsis`（預設開啟，超寬時行末省略）、`shadow: {"x","y","color"}`、`outline: {"width","color"}`。字型可定義在 `fonts`（如 `"title":"mine/Title.ttf"`），也可用 `pixel`、`pixel-medium`、`inter`、`inter-medium`、`inter-semibold`、`inter-bold`。

### image

`src`、`fallback`（主資源為空或載入失敗時使用）、`fit`（`cover`、`contain`、`fill`、`coverTop`、無平滑拉伸的 `pixel`、整數倍的 `pixelContain`）、`radius`、`tint`（乘色）、`crop`（`cardLabel` 取實物 DS 卡帶標籤，`noStrip` 裁去封面的白條）、`placeholder`（載入中或無圖時使用）。圖片解碼和適配在後臺執行。

### group

`children` 按順序繪製。組可以像矩形一樣用 `fill`、`gradient`、`radius`、`border`、`shadow` 繪製背景。`layout: "row"` 或 `"column"` 順序排列子元素。支援 `gap`、`padding`、主軸 `justify`（`start`、`center`、`end`、`between`）及交叉軸 `align`（`start`、`center`、`end`）。未指定寬高時按子元素確定尺寸，可製作隨文字變寬的標籤。

### list

對 `source` 的每項重複繪製一個 `item`。`systems` 為系統，`games` 為當前遊戲庫，`hints` 為主題提示和系統提示（如 SELECT 搜尋），`range` 僅生成 `count` 個帶索引 `i` 的項。

| 屬性 | 作用 |
|---|---|
| `direction` | `row`、`column`、`grid`（用 `columns`）或 `free`（由 `pos`、`rel` 定位，如 `"x":"=320 + pos * 140"` 和 `"scale":"=1 - abs(pos) * 0.1"`） |
| `itemW`, `itemH`, `gap`, `stepX`, `stepY` | 設定列表項尺寸與間距 |
| `scrollMode` | `center` 讓選中項居中，`edge` 僅在將越界時滾動，`none` 不滾動 |
| `loop` | 列表迴圈；按鈕迴圈見 `behavior.wrap` |
| `flow` | 行按內容寬度、列按內容高度排列，例如按鈕提示 |
| `range` | `free` 在選中項兩側各繪製多少距離，預設為 8 |
| `selectedOnTop` | 最後繪製選中項，預設開啟 |

只繪製可見項，即使列表有上千遊戲。觸控一項先選中，再觸控同一項開啟。

## 按鈕

`input.<view>.<button>` 可為 `home` 或 `library` 的 `left right up down a b x y l r` 繫結 `prev`、`next`、`first`、`last`、`open`、`back`、`fav`、`resume`、`prevSystem`、`nextSystem`、`none`。例如 `prev:5` 後退五項，可用於網格換行。主頁的 `open` 開啟系統或啟動應用，遊戲庫則啟動遊戲；`resume` 恢復該系統上次遊玩的遊戲。START 和 SELECT 仍由 Banana 處理設定和搜尋。

預設操作沿用 Carts 主題。主頁方向鍵和 L/R 移動，A 開啟，X 繼續，Y 收藏。遊戲庫左右移動，上下跳十項，L/R 換系統，A 遊玩，B 返回，Y 收藏。A 觸發 `launch`，時長取 `behavior.launchMs`；`cues` 在指定毫秒播放主題音效（如 `insert`），隨後啟動遊戲。

## 效能

選單隻在平滑滾動和 `smooth` 過渡、移動或換檢視後的 `behavior.settleMs`（如 `progress(moved,...)` 動畫）、遊戲啟動過程或讀取 `time` 時重繪。形狀、文字和適配後的影象會快取，畫面未變化的區域不會再次複製。

## 目前的限制

- 元素保持豎直矩形，暫不支援旋轉、傾斜、背景模糊、特殊混合模式或圓角以外的蒙版。
- 列表可拖動但鬆手後無慣性：`row` 橫拉，`column` 和 `grid` 縱拉，`free` 可雙向拉，按 `itemW` 或 `itemH` 逐步移動。`scrollMode: none` 或同時使用 `edge` 和 `loop` 時不可拖動。
- 列表可顯示系統、遊戲、提示或數字範圍，目前不能列出成就或設定條目。
- 設定和鍵盤維持自己的佈局，仍可由 `colors`、`accent`、`fonts` 調整。
- Carts 主題的 3D 卡帶不能用作元素。
