# 中文化变更记录

## 第一期 · 2026-12-08

- 上游基线为 [18768e24](https://github.com/JorreFog/BananaLinux/commit/18768e24)。初始检出的 `215b57ee` 至此没有 Theme Studio 变更。
- GitHub 检索了 `studio`、`theme-studio` 和 `i18n`。未见同范围的编辑器国际化 PR。已合入的 [#372](https://github.com/JorreFog/BananaLinux/pull/372) 和已关闭的 [#373](https://github.com/JorreFog/BananaLinux/pull/373) 针对掌机系统语言资源。[#287](https://github.com/JorreFog/BananaLinux/pull/287) 涉及设置名称及编辑器用语，后续同步时需复查。
- 网页编辑器支持英文、简体中文、繁体中文与英文回退。语言脚本可直接由 `file://` 加载。覆盖工具栏、属性元数据、模板说明、指南、检查和优化面板，并更新静态站点打包清单。
- 通过离线 Chromium 三语切换、未应用 JSON 保留、双屏像素（640×480 与 1024×768）、JSON 导入及 ZIP 往返、1024 像素窗口下顶栏及优化对话框溢出检查。原版 JS 表达式 27 项、优化 80 项、18 个示例的模式校验，以及新增语言测试通过。原版 WASM 测试在两种尺寸均完成绘制。
- 待完成：中文内置指南当前是速查版，完整英文参考继续保留。部分拼接诊断、浏览器和原生引擎返回的错误细节仍可能夹有英文。需要人工校对繁体地区用语，并在 Firefox、Linux 原生构建环境和实机补测。当前 Windows 缺少 Firefox 和原生构建工具，服务器测试的渲染请求返回 HTTP 500，C++ 与 WASM 像素对照及表达式 C++ 对照未执行。
