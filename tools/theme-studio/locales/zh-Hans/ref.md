# 布局主题参考

`screens` 定义整个菜单布局。每个视图（`home`、`library`、`launch`、`all`）含 `top` 和 `bottom` 元素列表。`launch` 缺失时使用游戏库布局，`all` 覆盖在各视图上。两台设备都使用 640 × 480 逻辑坐标，RG DS Plus 按 1.6 倍绘制。

| 类型 | 常用字段 |
|---|---|
| `rect` | `fill`、`gradient`、`radius`、`border`、`shadow` |
| `text` | `text`、`font`、`size`、`align`、`wrap` |
| `image` | `src`、`fallback`、`fit`（如 `contain`、`cover`） |
| `group` | `children`、`layout`（`row` 或 `column`）、`gap`、`padding` |
| `list` | `item`、`source`（`systems`、`games`、`hints`、`range`）、`direction`、`scrollMode` |

共有属性包括位置 `x`、`y`，尺寸 `w`、`h`，以及 `anchor`、`opacity`、`visible`、`if`、`clip`、`states`、`smooth` 和 `onTap`。`states` 中的 `when` 为真时覆盖属性。可用 `components` 定义重复使用的元素，通过 `use` 和 `with` 引用及传参。

属性可使用常量、以 `=` 开头的表达式或带花括号的模板，例如 `"scale": "=sel ? 1.1 : 1"` 或 `"text": "{game.title}"`。常见引用有 `sys.name`、`game.title`、`item.name`、`battery`、`clock` 和 `palette.ink`。使用 `vars` 定义自己的值。读取 `time` 会持续重绘，应只在确实需要持续动画时使用。

`input` 按视图绑定按钮，例如 `"input": {"library": {"down": "next"}}`。`hints` 定义按钮说明，`behavior` 控制启动、滚动和动画稳定时间。START 和 SELECT 仍由系统处理。

此页是中文速查。完整字段、函数签名、按钮动作和限制见 English 下的 Reference。
