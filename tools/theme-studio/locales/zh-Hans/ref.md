# 布局主题

布局主题用 JSON 绘制整个菜单。引擎提供系统、游戏、选中项、时钟和电量等数据，并处理按钮与绘制。主题决定元素的位置、外观与运动。包含 `screens` 的是布局主题，否则是基于 Pixel 外观的颜色主题。新手参见[制作主题](MAKE-A-THEME.md)，完整示例可复制 `/usr/share/banana/themes/canvas.json`，新卡上的副本在 `banana/themes/`。

## 在电脑上试用主题

用 `make ui` 为电脑构建 banana-ui。以下命令用虚构游戏库将主题渲染为 PNG：

```sh
ui/tests/fixture.sh /tmp/fx
ui/banana-ui --headless /tmp/shot- --size 640x480 --assets ui/assets/rnds --banana ui/assets/banana \
    --systems system/rootfs/etc/banana/systems.conf --roms /tmp/fx/roms --data /tmp/fx/data \
    --theme my-theme.json --script "home 0; wait 1000; shot home; press a; wait 1000; shot lib"
```

每个 `shot` 写出 `<prefix><name>-top.png` 和 `-bot.png`。错误以 `banana-ui: theme: ...` 输出。设置 `"debug": true` 后也会在上屏用红字显示。

## 文件结构

```jsonc
{
  "name": "My theme",
  "base": "dark", "accent": "#7c9cff", "colors": { ... }, "fonts": { ... }, // 设置页配色与字体
  "font": "inter", // 文本元素的默认字体
  "vars": { "bg": "#10131c", "hi": "=accent" }, // 表达式可用的命名值
  "components": { "chip": { ... } }, // 可通过 "use": "chip" 复用
  "input": { "library": { "down": "next", "up": "prev" } },
  "hints": { "home": [["A", "Open"], ["Y", "Favorite"]] },
  "behavior": { "launchMs": 900, "scrollMs": 70, "settleMs": 600, "fps": 30, "wrap": false,
                "extraHints": true, "cues": { "insert": 560 } },
  "screens": {
    "home":    { "top": [ ... ], "bottom": [ ... ] },
    "library": { "top": [ ... ], "bottom": [ ... ] },
    "launch":  { "top": [ ... ], "bottom": [ ... ] }, // 可选，未定义时沿用游戏库
    "all":     { "top": [ ... ] } // 画在所有视图上方
  }
}
```

支持 `//`、`/* */` 注释和末尾逗号。两款掌机都用宽 640、高 480 的逻辑单位；RG DS Plus 的 1024×768 屏幕按 1.6 倍清晰绘制文字和形状。

## 值：字面量、表达式与模板

- 字面量，例如 `"x": 20`、`"fill": "#202430"`、`"text": "Systems"`。
- 以 `=` 开头的表达式，例如 `"x": "=320 + pos * 160"`、`"fill": "=sel ? accent : '#202430'"`。
- 带花括号的模板，例如 `"text": "{game.plays} plays · {game.time}"`。用 `{{` 表示花括号。

表达式支持数字、字符串（单引号或双引号）、颜色、算术 `+ - * / %`（`+` 也连接字符串）、比较 `== != < <= > >=`、逻辑 `&& || !` 和 `a ? b : c`。

| 类别 | 函数 |
|---|---|
| 数学 | `min max clamp(v,lo,hi) abs floor ceil round(v,digits) sqrt pow sign mod(a,b) sin cos sind cosd lerp(a,b,t) step(edge,x) smoothstep(a,b,x)` |
| 动画 | `progress(ms_ago, duration)` 输出 0 到 1；`easeIn easeOut easeInOut easeOutBack easeOutElastic bounce` 处理 0 到 1；`pulse(time, period)` 输出 0→1→0 |
| 颜色 | `mix(c1,c2,t) alpha(c,a) lighten(c,t) darken(c,t) rgb(r,g,b) rgba(r,g,b,a) hsl(h,s,l[,a])` |
| 文本 | `upper lower len substr(s,from,n) contains(s,part) replace(s,a,b) pad(n,width[,char]) fixed(n,digits) plural(n,'game') str num` |
| 选择 | `if(c,a,b) pick(i,a,b,c...) either(a,b,...)`，`either` 返回首个非空值 |

颜色可用 `#rgb`、`#rgba`、`#rrggbb`、`#rrggbbaa`、`rgb(...)`、`rgba(...)`、`transparent` 或部分颜色名。

## 表达式可读取的内置值

| 名称 | 含义 |
|---|---|
| `view` | `home`、`library` 或 `launch` |
| `W`, `H`, `screen` | 逻辑尺寸 640×480；上屏为 0，下屏为 1 |
| `time` | 菜单启动后的毫秒数；使用后按 `behavior.fps` 持续重绘，仅适合持续动画 |
| `clock`, `date` | 依设置显示 `13:01` 或 `01:01 PM`，以及类似 `10/02` 的日期 |
| `battery`, `charging`, `batteryMode` | 电量百分比（-1 为未知）、正在充电时为 1、按设置显示 `icon` 或 `text` |
| `online`, `motion`, `brand` | Wi-Fi 在线、设置中的动画选项、版本标识 |
| `accent`, `accent.light/.dark/.band/.low` | 设置或主题的强调色 |
| `palette.<name>` | 调色板颜色，如 `palette.ink` |
| `cursor`, `count`, `scroll` | 当前选中的索引、当前列表长度及平滑滚动位置，移动中可为小数 |
| `moved`, `entered`, `dir` | 距最近一次移动和进视图的毫秒数，以及移动方向（1 或 -1） |
| `launch.progress`, `launch.t` | 启动视图进度（0 到 1）和已过毫秒数 |
| `empty`, `empty.title`, `empty.hint` | 游戏库是否为空，以及空列表标题和提示 |
| `systems.count`, `games.count` | 系统数、游戏数 |
| `sys.*` | 当前系统：`id name maker color icon games played time fav app hasResume resumeTitle resumeEyebrow resumeArt resumeBox resumeCart resumeLabel index` |
| `game.*` | 游戏库或启动视图的当前游戏：`title sub plays last time art box cart label icon rom romIcon achA achB achLabel achProgress fav index systemId systemName` |
| `item.*`, `i`, `n`, `sel`, `rel`, `pos`, `first`, `last`, `ix`, `iy` | 列表项自己的系统或游戏字段（按钮提示用 `key label`）、索引、总数、选中状态、距离选中项的位置（`rel` 为整数，`pos` 平滑过渡）、首尾状态及列表分配的位置 |
| `vars` 中的变量及组件的 `with` 参数 | 自定义值 |

`sys.icon`、`game.art` 等引用返回完整路径，主题资源使用相对于 JSON 的路径。`game.romIcon` 是从 DS ROM 取得的原始图标。

## 元素

元素对象的 `type` 可为 `rect`、`text`、`image`、`group` 或 `list`。省略类型时，由 `children`、`text`、`src`、`source` 依次推断，否则按矩形处理。元素数组等同于组。

| 共有属性 | 作用 |
|---|---|
| `x`, `y`, `w`, `h` | 在父元素内的位置和尺寸，可用单位数或 `"50%"`；矩形与组缺少宽高时填满父元素，文字按行确定尺寸 |
| `right`, `bottom` | 距父元素右侧或底部的距离；例如同时设置 `x` 和 `right` 且省略 `w` 时会拉伸 |
| `anchor`, `ax`, `ay` | `x`、`y` 对应的锚点，如 `center`、`top right`、`bottom` 或 0 至 1 |
| `scale` | 围绕锚点缩放元素与子元素 |
| `opacity` | 0 至 1，与子元素自身的不透明度相乘 |
| `visible`, `if` | 为假时元素及后代都不绘制 |
| `clip` | 裁掉超出元素方框的子内容 |
| `states` | 条件覆盖，例如 `[{"when":"=sel","fill":"#fff","scale":1.1}]`；最后一个匹配项优先 |
| `smooth` | `{"x":120,"scale":90}` 等毫秒时间常数，也可用同一数值作用于 x、y、w、h、opacity、scale |
| `onTap` | 触摸时模拟 `a`、`b`、`left` 等按钮 |
| `use`, `with` | 引用组件，元素自己的属性覆盖组件值；`with: {"label":"Play"}` 可传入表达式名值 |

### rect

`fill`（或 `color`）、`gradient: {"angle":180,"stops":["#000","#123 40%","#fff"]}`（CSS 角度，180 为从上到下）、`radius`（数值、胶囊或圆形用 `"50%"`，也可用 `[tl,tr,br,bl]`）、`border` 与 `borderColor`（或 `border: {"width","color"}`）、`shadow: {"x","y","blur","spread","color"}`。

### text

`text`、`font`、`size`、`color`、`align`（在 `w` 内取 `left`、`center`、`right`）、`valign`（在 `h` 内取 `top`、`middle`、`bottom`）、`upper`、`spacing`（字距）、`wrap`、`maxLines`、`lineHeight`、`ellipsis`（默认开启，超宽时行末省略）、`shadow: {"x","y","color"}`、`outline: {"width","color"}`。字体可定义在 `fonts`（如 `"title":"mine/Title.ttf"`），也可用 `pixel`、`pixel-medium`、`inter`、`inter-medium`、`inter-semibold`、`inter-bold`。

### image

`src`、`fallback`（主资源为空或加载失败时使用）、`fit`（`cover`、`contain`、`fill`、`coverTop`、无平滑拉伸的 `pixel`、整数倍的 `pixelContain`）、`radius`、`tint`（乘色）、`crop`（`cardLabel` 取实物 DS 卡带标签，`noStrip` 裁去封面的白条）、`placeholder`（加载中或无图时使用）。图片解码和适配在后台执行。

### group

`children` 按顺序绘制。组可以像矩形一样用 `fill`、`gradient`、`radius`、`border`、`shadow` 绘制背景。`layout: "row"` 或 `"column"` 顺序排列子元素。支持 `gap`、`padding`、主轴 `justify`（`start`、`center`、`end`、`between`）及交叉轴 `align`（`start`、`center`、`end`）。未指定宽高时按子元素确定尺寸，可制作随文字变宽的标签。

### list

对 `source` 的每项重复绘制一个 `item`。`systems` 为系统，`games` 为当前游戏库，`hints` 为主题提示和系统提示（如 SELECT 搜索），`range` 仅生成 `count` 个带索引 `i` 的项。

| 属性 | 作用 |
|---|---|
| `direction` | `row`、`column`、`grid`（用 `columns`）或 `free`（由 `pos`、`rel` 定位，如 `"x":"=320 + pos * 140"` 和 `"scale":"=1 - abs(pos) * 0.1"`） |
| `itemW`, `itemH`, `gap`, `stepX`, `stepY` | 设定列表项尺寸与间距 |
| `scrollMode` | `center` 让选中项居中，`edge` 仅在将越界时滚动，`none` 不滚动 |
| `loop` | 列表循环；按钮循环见 `behavior.wrap` |
| `flow` | 行按内容宽度、列按内容高度排列，例如按钮提示 |
| `range` | `free` 在选中项两侧各绘制多少距离，默认为 8 |
| `selectedOnTop` | 最后绘制选中项，默认开启 |

只绘制可见项，即使列表有上千游戏。触摸一项先选中，再触摸同一项打开。

## 按钮

`input.<view>.<button>` 可为 `home` 或 `library` 的 `left right up down a b x y l r` 绑定 `prev`、`next`、`first`、`last`、`open`、`back`、`fav`、`resume`、`prevSystem`、`nextSystem`、`none`。例如 `prev:5` 后退五项，可用于网格换行。主页的 `open` 打开系统或启动应用，游戏库则启动游戏；`resume` 恢复该系统上次游玩的游戏。START 和 SELECT 仍由 Banana 处理设置和搜索。

默认操作沿用 Carts 主题。主页方向键和 L/R 移动，A 打开，X 继续，Y 收藏。游戏库左右移动，上下跳十项，L/R 换系统，A 游玩，B 返回，Y 收藏。A 触发 `launch`，时长取 `behavior.launchMs`；`cues` 在指定毫秒播放主题音效（如 `insert`），随后启动游戏。

## 性能

菜单只在平滑滚动和 `smooth` 过渡、移动或换视图后的 `behavior.settleMs`（如 `progress(moved,...)` 动画）、游戏启动过程或读取 `time` 时重绘。形状、文字和适配后的图像会缓存，画面未变化的区域不会再次复制。

## 目前的限制

- 元素保持竖直矩形，暂不支持旋转、倾斜、背景模糊、特殊混合模式或圆角以外的蒙版。
- 列表可拖动但松手后无惯性：`row` 横拉，`column` 和 `grid` 纵拉，`free` 可双向拉，按 `itemW` 或 `itemH` 逐步移动。`scrollMode: none` 或同时使用 `edge` 和 `loop` 时不可拖动。
- 列表可显示系统、游戏、提示或数字范围，目前不能列出成就或设置条目。
- 设置和键盘维持自己的布局，仍可由 `colors`、`accent`、`fonts` 调整。
- Carts 主题的 3D 卡带不能用作元素。
