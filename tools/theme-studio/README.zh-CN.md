# Banana Theme Studio 中文使用说明

双击 `tools/theme-studio/index.html` 打开本地编辑器。请保留整个主题工作室目录，以便浏览器加载同目录的字体、图片和 WASM 预览。首次使用默认 English，在右上方切换简体中文或繁體中文。浏览器允许时会记住选择。

从「文件」打开模板、主题 JSON、文件夹或 ZIP。在「图层」选视图、屏幕和元素，在「元素」调整属性。「预览设置」可切换 RG DS 和 RG DS Plus。「检查」可定位文件和表达式问题，「优化」可预览性能修复。完整操作流程请打开内置「指南」。

「保存 .json」只下载 JSON。「导出」下载包含已附加资源的 ZIP，解压至存储卡的 `banana/themes/`，然后从掌机的主题设置中选择。界面语言独立于主题内容，字段、枚举、表达式、主题名称和用户内容沿用原始格式。需要本地主题目录或发送到掌机时，可运行 `python tools/theme-studio/serve.py`。

贡献翻译时，编辑 `locales/zh-Hans.tsv` 或 `locales/zh-Hant.tsv`，保持英文键、编号占位符和示例代码。运行 `python tools/theme-studio/make-locales.py` 更新离线资源。指南源文件在 `locales/<语言代码>/`，修改后运行 `python tools/theme-studio/make-templates.py`。运行 `node tools/theme-studio/tests/i18n.test.js` 检查生成资源和语言回退。

TSV 沿用 BananaOS 的四列：part、context、英文原文、译文。当前界面按英文原文匹配，context 供译者阅读。英文与译文列中的换行、制表符和反斜杠使用文件头说明的转义。长篇指南继续用 Markdown。
