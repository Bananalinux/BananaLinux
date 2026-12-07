# 颜色键

`base` 选择 `dark` 或 `light` 基础调色板，`accent` 设置强调色。`colors` 覆盖单独的颜色键。允许 `#rgb`、`#rrggbb` 和 `#rrggbbaa`，其中末两位从 `00`（透明）到 `ff`（不透明）。

| 部分 | 示例 |
|---|---|
| 屏幕与点阵 | `screenBg`、`screenBand`、`screenFrame`、`ditherA`、`ditherB` |
| 文字与边线 | `ink`、`muted`、`line`、`edge`、`navy`、`red` |
| 面板与按钮 | `panelBand`、`panelBody`、`panelLow`、`chipBand`、`chipBody` |
| 游戏架及封面 | `sheetBase`、`trackBg`、`slotOn`、`frameBorder`、`frameBg` |
| 收藏、键盘和选择 | `favBorder`、`favInk`、`kbdBg`、`kbdInk`、`onPick`、`onPickAccent` |

颜色也会影响设置页及屏幕键盘。搭配浅色背景时，确保文字颜色有足够对比度。表达式中通过 `palette.<name>` 引用颜色。完整清单见 English 下的 Colour keys。
