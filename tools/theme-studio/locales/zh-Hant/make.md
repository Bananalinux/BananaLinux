# 製作自己的主題

主題可以更換選單的顏色、圖片與聲音，也可以重新安排元素的位置和動畫。只想換顏色時，改幾行文字就夠了。主題僅在選中後生效。

- [更換顏色](#change-colours)
- [重新佈局](#rearrange-menu)
- [分享主題](#share-theme)

## 開始之前

主題位於儲存卡的 `banana/themes/`，即連線掌機後看到的 BANANA 驅動器。透過網路訪問時，請在 Windows 檔案資源管理器中開啟 `\\<address>\banana`，或在 Mac 上開啟 `smb://<address>/banana`。

建議複製並重新命名現有主題後再修改。新卡已包含 `ocean.json`、`sakura.json`、`terminal.json`、`sunset.json` 和佈局主題 `canvas.json`，系統原件位於 `/usr/share/banana/themes`。卡上同檔名的主題會覆蓋內建版本。

進入「設定 → 顯示與聲音 → 主題」後，主題按 `name` 顯示。修改當前主題後重新選擇即可載入。選擇 Dark 可以恢復預設外觀。若主題無法讀取，選單會使用 Dark，並將原因記錄至 `banana/logs/banana-ui.log`。

## 1. 更換顏色 {#change-colours}

複製 `ocean.json` 為 `cherry.json`，例如：

```jsonc
{
  "name": "Cherry",
  "author": "you",
  "base": "dark",
  "accent": "#e04f6d"
}
```

`name` 是設定列表中的名稱，`base` 可為 `dark` 或 `light`，`accent` 設定選中項、徽標及啟動畫面的香蕉顏色。將檔案放進 `banana/themes/` 後選擇 Cherry。若要覆蓋部分顏色，再新增 `"colors": {"screenBg": "#1b0d12", "ink": "#ffe9ee"}`。顏色寫作 `#rgb`、`#rrggbb` 或 `#rrggbbaa`，後兩位不透明度從 `00` 到 `ff`。詳見[顏色鍵](../system/rootfs/usr/share/banana/themes/README.txt)。設定介面和螢幕鍵盤也使用這些顏色，淺背景應搭配深文字。

### 自定義圖片、字型和聲音

```jsonc
{
  "background": { "top": "cherry/top.png", "bottom": "cherry/bottom.png" },
  "logo": "cherry/logo.png",
  "icons": { "nds": "cherry/ds.png", "gba": "cherry/gba.png" },
  "fonts": { "regular": "cherry/MyFont.ttf", "medium": "cherry/MyFont-Medium.ttf" },
  "sounds": { "scroll": "cherry/tick.wav", "fav": "off" }
}
```

把資源放進主題 JSON 旁的同名子目錄，並寫相對路徑，如 `cherry/top.png`。`background` 鋪滿兩個螢幕，`logo` 位於下屏頂部，`icons` 根據系統 ID 替換圖示。TTF 可換正文及標題字型，WAV 用作選單音效，`"off"` 靜音。圖片格式是 PNG 或 JPEG，單邊最長 4096 畫素。缺失資源對應的部分繼續使用預設樣式；音效在下次啟動選單時生效。

## 2. 重新佈局 {#rearrange-menu}

帶 `screens` 的佈局主題能決定整個選單畫什麼、畫在哪裡、大小顏色和運動方式。可以複製 `canvas.json` 學習，也可以直接用編輯器。

## 3. 使用主題編輯器

網頁版可從[上游頁面](https://jorrefog.github.io/BananaLinux/theme-studio/)使用，本地則直接雙擊 `tools/theme-studio/index.html`。網頁在本機處理主題，直接開啟檔案也可用 WASM 原生選單引擎預覽雙屏、模擬按鍵與觸控。選擇主題資料夾或 ZIP 可同時匯入資源。匯出的 ZIP 可直接解壓到 `banana/themes/`。需要自己的主題目錄或「傳送到掌機」時，再執行 `python3 tools/theme-studio/serve.py`。

桌面版使用 `python3 tools/theme-studio-desktop/theme_studio.py` 啟動，需要 Python 3 和 PySide6（`pip install PySide6`）。

- 選擇檢視：`home` 是系統列表，`library` 是遊戲庫，`launch` 是啟動畫面，`all` 覆蓋所有檢視。每種檢視均可分別設計上下屏。
- 選擇元素後可修改位置、尺寸、顏色、文字和字型，預覽立即更新。桌面版支援拖動和縮放元素，並能吸附到邊緣、中線、其他元素或網格。
- 從「新增」面板插入圖形、文字、圖片、組、遊戲網格、系統輪播、按鈕提示、時鐘或電池等元素。
- 在圖層列表排序；越靠後的內容越晚繪製。儲存下載 JSON，複製時須同時帶上資源目錄。
- 「最佳化」會找出耗時或耗電的原因，例如讀取 `time` 導致靜止時持續重繪。安全修復保持畫面畫素一致，其餘由你選擇。

建議將主題放在倉庫之外，例如 `~/BananaThemes`。可用 `python3 tools/theme-studio/serve.py --themes ~/BananaThemes` 指定網頁版主題目錄。

## 4. 主題的組成

兩個螢幕叫 `top` 和 `bottom`，邏輯尺寸都是 640×480。因此 `"x": 320, "y": 240` 是中心。RG DS Plus 將同一份佈局放大繪製。

| 元素 | 用途 |
|---|---|
| 矩形 | 純色、漸變、圓角、邊框或陰影 |
| 文字 | 設定字型、尺寸、顏色及換行 |
| 圖片 | 將資源適配到一個方框 |
| 組 | 將其他元素集中起來，例如帶內容的面板 |
| 列表 | 為系統、遊戲或按鈕提示重複使用同一元素 |

列表在繪製時會注入當前項的資料，一套元素即可畫出整個遊戲架。屬性可用值，也可用 `=` 表示式，文字內用花括號插值：

```jsonc
"fill": "=sel ? '#000080' : '#c0c0c0'",
"text": "{game.title}",
"scale": "=sel ? 1.1 : 1"
```

`sel` 表示是否選中，`game.title` 是遊戲名。編輯器會顯示求值結果，桌面版還可補全名稱。`vars` 可定義多個地方共用的值，`components` 可定義多處複用的元素；改一次，引用處全部更新。

## 5. 到掌機上試用

複製 JSON 和資源目錄到 `banana/themes/`，在主題設定中選擇，或重新選擇以載入變更。也可開啟「設定 → 網路 → 檔案共享」，在同一 Wi-Fi 中將檔案複製到共享目錄，或使用編輯器傳送功能。

## 6. 分享主題 {#share-theme}

將 JSON 與資源目錄打包為 ZIP，可參考 [banana-themes](https://github.com/jesussaves-ai/banana-themes) 的做法。填寫 `name`、`author`，註明對應的 BananaOS 版本。圖片和字型請使用自制素材或許可允許分享的資源。

## 7. 排查問題

- 主題沒有出現在設定中：檢查檔案字尾是 `.json`，且直接位於 `banana/themes/`。
- 選單顯示預設深色：檔案解析失敗，常見原因是漏逗號。檢視 `banana/logs/banana-ui.log`。
- 區域性不正常：臨時在主題頂層加入 `"debug": true` 檢視上屏紅字，完成後移除。
- 文字難讀或畫面跑出邊界：檢查前景背景對比度，並以 640×480 邏輯尺寸核對位置。
- 列表為空：確認卡上 `roms/` 中相應系統有遊戲。

## 8. 下一步

- [佈局主題參考](THEMES.md)列出各元素、屬性及表示式功能。
- [canvas.json](../system/rootfs/usr/share/banana/themes/canvas.json) 是完整示例。還可參考 [hillside.json](themes/hillside.json) 的純形狀、[turntable.json](themes/turntable.json) 的自動動畫和 [classic.json](themes/classic.json) 的狀態列。
- [顏色鍵](../system/rootfs/usr/share/banana/themes/README.txt)按用途說明顏色。[THEME-EDITOR.md](THEME-EDITOR.md) 面向編輯器開發者，[theme.schema.json](theme.schema.json) 可用於自動校驗。
