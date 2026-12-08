# 制作自己的主题

主题可以更换菜单的颜色、图片与声音，也可以重新安排元素的位置和动画。只想换颜色时，改几行文本就够了。主题仅在选中后生效。

- [更换颜色](#change-colours)
- [重新布局](#rearrange-menu)
- [分享主题](#share-theme)

## 开始之前

主题位于存储卡的 `banana/themes/`，即连接掌机后看到的 BANANA 驱动器。通过网络访问时，请在 Windows 文件资源管理器中打开 `\\<address>\banana`，或在 Mac 上打开 `smb://<address>/banana`。

建议复制并重命名现有主题后再修改。新卡已包含 `ocean.json`、`sakura.json`、`terminal.json`、`sunset.json` 和布局主题 `canvas.json`，系统原件位于 `/usr/share/banana/themes`。卡上同文件名的主题会覆盖内置版本。

进入「设置 → 显示与声音 → 主题」后，主题按 `name` 显示。修改当前主题后重新选择即可载入。选择 Dark 可以恢复默认外观。若主题无法读取，菜单会使用 Dark，并将原因记录至 `banana/logs/banana-ui.log`。

## 1. 更换颜色 {#change-colours}

复制 `ocean.json` 为 `cherry.json`，例如：

```jsonc
{
  "name": "Cherry",
  "author": "you",
  "base": "dark",
  "accent": "#e04f6d"
}
```

`name` 是设置列表中的名称，`base` 可为 `dark` 或 `light`，`accent` 设置选中项、徽标及启动画面的香蕉颜色。将文件放进 `banana/themes/` 后选择 Cherry。若要覆盖部分颜色，再添加 `"colors": {"screenBg": "#1b0d12", "ink": "#ffe9ee"}`。颜色写作 `#rgb`、`#rrggbb` 或 `#rrggbbaa`，后两位不透明度从 `00` 到 `ff`。详见[颜色键](../system/rootfs/usr/share/banana/themes/README.txt)。设置界面和屏幕键盘也使用这些颜色，浅背景应搭配深文字。

### 自定义图片、字体和声音

```jsonc
{
  "background": { "top": "cherry/top.png", "bottom": "cherry/bottom.png" },
  "logo": "cherry/logo.png",
  "icons": { "nds": "cherry/ds.png", "gba": "cherry/gba.png" },
  "fonts": { "regular": "cherry/MyFont.ttf", "medium": "cherry/MyFont-Medium.ttf" },
  "sounds": { "scroll": "cherry/tick.wav", "fav": "off" }
}
```

把资源放进主题 JSON 旁的同名子目录，并写相对路径，如 `cherry/top.png`。`background` 铺满两个屏幕，`logo` 位于下屏顶部，`icons` 根据系统 ID 替换图标。TTF 可换正文及标题字体，WAV 用作菜单音效，`"off"` 静音。图片格式是 PNG 或 JPEG，单边最长 4096 像素。缺失资源对应的部分继续使用默认样式；音效在下次启动菜单时生效。

## 2. 重新布局 {#rearrange-menu}

带 `screens` 的布局主题能决定整个菜单画什么、画在哪里、大小颜色和运动方式。可以复制 `canvas.json` 学习，也可以直接用编辑器。

## 3. 使用主题编辑器

网页版可从[上游页面](https://jorrefog.github.io/BananaLinux/theme-studio/)使用，本地则直接双击 `tools/theme-studio/index.html`。网页在本机处理主题，直接打开文件也可用 WASM 原生菜单引擎预览双屏、模拟按键与触摸。选择主题文件夹或 ZIP 可同时导入资源。导出的 ZIP 可直接解压到 `banana/themes/`。需要自己的主题目录或「发送到掌机」时，再运行 `python3 tools/theme-studio/serve.py`。

桌面版使用 `python3 tools/theme-studio-desktop/theme_studio.py` 启动，需要 Python 3 和 PySide6（`pip install PySide6`）。

- 选择视图：`home` 是系统列表，`library` 是游戏库，`launch` 是启动画面，`all` 覆盖所有视图。每种视图均可分别设计上下屏。
- 选择元素后可修改位置、尺寸、颜色、文字和字体，预览立即更新。桌面版支持拖动和缩放元素，并能吸附到边缘、中线、其他元素或网格。
- 从「添加」面板插入图形、文字、图片、组、游戏网格、系统轮播、按钮提示、时钟或电池等元素。
- 在图层列表排序；越靠后的内容越晚绘制。保存下载 JSON，复制时须同时带上资源目录。
- 「优化」会找出耗时或耗电的原因，例如读取 `time` 导致静止时持续重绘。安全修复保持画面像素一致，其余由你选择。

建议将主题放在仓库之外，例如 `~/BananaThemes`。可用 `python3 tools/theme-studio/serve.py --themes ~/BananaThemes` 指定网页版主题目录。

## 4. 主题的组成

两个屏幕叫 `top` 和 `bottom`，逻辑尺寸都是 640×480。因此 `"x": 320, "y": 240` 是中心。RG DS Plus 将同一份布局放大绘制。

| 元素 | 用途 |
|---|---|
| 矩形 | 纯色、渐变、圆角、边框或阴影 |
| 文字 | 设置字体、尺寸、颜色及换行 |
| 图片 | 将资源适配到一个方框 |
| 组 | 将其他元素集中起来，例如带内容的面板 |
| 列表 | 为系统、游戏或按钮提示重复使用同一元素 |

列表在绘制时会注入当前项的数据，一套元素即可画出整个游戏架。属性可用值，也可用 `=` 表达式，文字内用花括号插值：

```jsonc
"fill": "=sel ? '#000080' : '#c0c0c0'",
"text": "{game.title}",
"scale": "=sel ? 1.1 : 1"
```

`sel` 表示是否选中，`game.title` 是游戏名。编辑器会显示求值结果，桌面版还可补全名称。`vars` 可定义多个地方共用的值，`components` 可定义多处复用的元素；改一次，引用处全部更新。

## 5. 到掌机上试用

复制 JSON 和资源目录到 `banana/themes/`，在主题设置中选择，或重新选择以载入变更。也可打开「设置 → 网络 → 文件共享」，在同一 Wi-Fi 中将文件复制到共享目录，或使用编辑器发送功能。

## 6. 分享主题 {#share-theme}

将 JSON 与资源目录打包为 ZIP，可参考 [banana-themes](https://github.com/jesussaves-ai/banana-themes) 的做法。填写 `name`、`author`，注明对应的 BananaOS 版本。图片和字体请使用自制素材或许可允许分享的资源。

## 7. 排查问题

- 主题没有出现在设置中：检查文件后缀是 `.json`，且直接位于 `banana/themes/`。
- 菜单显示默认深色：文件解析失败，常见原因是漏逗号。查看 `banana/logs/banana-ui.log`。
- 局部不正常：临时在主题顶层加入 `"debug": true` 查看上屏红字，完成后移除。
- 文字难读或画面跑出边界：检查前景背景对比度，并以 640×480 逻辑尺寸核对位置。
- 列表为空：确认卡上 `roms/` 中相应系统有游戏。

## 8. 下一步

- [布局主题参考](THEMES.md)列出各元素、属性及表达式功能。
- [canvas.json](../system/rootfs/usr/share/banana/themes/canvas.json) 是完整示例。还可参考 [hillside.json](themes/hillside.json) 的纯形状、[turntable.json](themes/turntable.json) 的自动动画和 [classic.json](themes/classic.json) 的状态栏。
- [颜色键](../system/rootfs/usr/share/banana/themes/README.txt)按用途说明颜色。[THEME-EDITOR.md](THEME-EDITOR.md) 面向编辑器开发者，[theme.schema.json](theme.schema.json) 可用于自动校验。
