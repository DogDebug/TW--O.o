# 拾页 · Markdown 笔记

![拾页预览界面](../docs/notes.png)

在 Qt Creator 选择 `InkNotes`。首次打开时笔记库为空。点「新建」开始记录，或用「导入 JSON」选择 [example.json](example.json)，载入截图中的四篇示例。

| 快捷键 | 操作 |
| --- | --- |
| Ctrl+N | 新建笔记 |
| Ctrl+F | 搜索标题、标签和正文，英文忽略大小写 |
| Ctrl+E | 切换 Markdown 编辑和预览 |
| Ctrl+S | 立即保存 |

## 课堂演示

1. 导入示例，搜索「网络」，打开匹配的笔记。清空搜索，检查标题、标签色点和更新时间。
2. 新建笔记，输入标题、标签和正文。用 `## 小标题`、`**重点**` 和行内代码体验高亮，按 Ctrl+E 看预览。
3. 停止输入约 600 毫秒后查看底部保存状态。关闭再打开程序，检查正文是否仍在。
4. 导出全部笔记，删除其中一篇，再导入刚才的备份。只有缺失的那篇会恢复。标题、标签、正文、时间四项完全相同的记录会跳过，修改过的版本会作为另一篇保留。

## 代码导读

- `Notebook` 继承 `QAbstractListModel`，用不同角色暴露标题、标签、正文和更新时间。增加或删除前后成对通知视图，内容更新发送 `dataChanged`。
- `Editor` 左侧用 `QListView` 和自定义委托绘制列表。搜索使用 `QSortFilterProxyModel`，选中行用 `mapToSource` 映射到源模型，避免筛选后误改其他笔记。编辑时保留当前筛选结果，下次更改搜索词再过滤。
- `MarkdownHighlighter` 使用正则和跨行状态标记标题、列表、引用、加粗和代码。预览使用 Qt 自带的 Markdown 解析器，不自动加载外部图片。
- 每次编辑先更新内存中的模型，重启单次定时器，停止编辑后再用 `QSaveFile` 原子保存。退出时主动写入未保存修改。读取失败时禁止覆盖原库，`QLockFile` 防止两个应用实例同时写入。
- Linux 默认数据文件是 `~/.local/share/QtPractice/InkNotes/notes.json`，由 `QStandardPaths` 定位。导入导出的最近目录保存在 `QSettings`。笔记和导出文件为本地明文 JSON，不要存入密码。
