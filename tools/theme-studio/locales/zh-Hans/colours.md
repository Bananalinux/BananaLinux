# Banana 主题颜色键

主题是存储卡 `banana/themes` 中的 JSON 文件，例如 `banana/themes/my-theme.json`。在「设置 → 显示与声音 → 主题」中按 `name` 选择。可以复制 `ocean.json`、`sakura.json` 或 `terminal.json` 修改；系统原件在 `/usr/share/banana/themes`。存储卡中的同名文件覆盖原件。0.5.0 内置的十个布局主题为 `comic-panel`、`coral-reef`、`felt-table`、`neon-arcade`、`oak-bookshelf`、`orbital-hud`、`paper-notebook`、`phosphor-terminal`、`swiss-poster`、`vinyl-lounge`，均可在 Theme Studio 中打开。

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

`name` 缺省时显示文件名，`author` 暂不显示。基础调色板 `base` 可为 `dark` 或 `light`。强调色影响选中项、徽标和启动画面，可填单个颜色（自动计算各色调）、`yellow`、`blue`、`red`、`green`、`purple`、`pink`，或显式写出 `base`、`light`、`dark`、`band`、`low` 五个颜色。没有指定的颜色保持基础调色板值。

背景 PNG 或 JPEG 铺满两屏（RG DS 640×480，RG DS Plus 1024×768），`dither` 控制点阵。字体用 TTF，徽标适配到下屏顶部的边框。图标建议约 128×128 的 PNG，用 `nds`、`gba`、`gbc`、`gb`、`snes`、`nes`、`megadrive`、`n64`、`psx`、`pico-8`、`ports` 等系统 ID；完整 ID 见 `banana/systems.conf.default`。音效用 WAV，可设 `scroll`、`select`、`back`、`fav`、`ready`、`insert` 或 `"off"`，在菜单重启后生效。

资源可用相对主题 JSON 的路径或完整路径。建议在 JSON 旁为主题放一个资源子目录。资源不可用时仅其对应位置恢复默认。颜色支持 `#rgb`、`#rrggbb`、`#rrggbbaa`，后两位是 00 到 ff 的不透明度。支持 `//` 和 `/* */` 注释。主题无法读取时显示 Dark，原因记录在 `banana/logs/banana-ui.log`。

## 按用途查找颜色

| 部位 | 键及用途 |
|---|---|
| 屏幕 | `screenBg` 背景，`screenBand` 顶条，`screenFrame` 屏边，`ditherA`、`ditherB` 点阵，`rule` 细线 |
| 文字 | `ink` 正文，`muted` 次要文字，`line` 暗线与文字，`edge` 亮轮廓，`navy` 最亮文字，`red` 警告 |
| 面板 | `panelBand`、`panelBody`、`panelLow` 是大面板的顶条、主体、底边；`chipBand`、`chipBody` 是小面板和按钮；`bubbleBand`、`bubbleBody`、`bubbleLow` 是架上的对话气泡 |
| 游戏架 | `sheetBase`、`sheetHi`、`sheetLo` 架上的底板，`trackBg`、`trackHi`、`trackShade` 滚动轨道，`railBg` 导轨，`slotOn` 选中槽，`faceMuted` 未选中的面键，`floor` 图片下方阴影，`glint` 图片反光 |
| 封面 | `frameBorder`、`frameBg` 封面边框，`slotDark`、`slotLip` 卡槽，`cartLabel` DS 游戏图标下的标签 |
| 收藏 | `favBorder`、`favBand`、`favBody`、`favInk` |
| 其他 | `meterBg` 电池和进度条，`brandBg` 徽标背景，`kbdBg`、`kbdInk` 键盘按钮和字符，`blackish`、`shade35`、`shade40`、`shade45` 阴影 |
| 设置 | `onPick` 选中行文字，`onPickAccent` 选中行高亮文字；也使用 `ink`、`muted`、`line`、`edge`、`screen*`、`ditherA/B`、`panel*`、`bubble*`、`slotOn`、`kbd*` |

## 布局主题

带 `screens` 的主题根据系统、游戏、选中项、时钟、电池等数据，决定两屏每个元素的布局、外观和动画。参见 `canvas.json`、[制作主题](../../../../../docs/MAKE-A-THEME.md) 和[布局主题参考](../../../../../docs/THEMES.md)。

主题颜色和字体适用于 Dark/Light（ROCKNIXDS Pixel）及设置页。Carts 主题仍使用自己的外观。同目录的 `theme-builder.html` 可在浏览器中制作带实时预览的主题。
