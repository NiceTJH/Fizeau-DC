# AGENTS.md

## Fizeau-DC 发布流程

Fizeau-DC 的发布流程维护在 [docs/RELEASE.md](docs/RELEASE.md)。

涉及版本发布、创建 tag、触发 GitHub Actions 远程构建或创建 GitHub Release 时，先阅读并遵循该文档。

## 安装流程

安装或指导用户安装插件前，先阅读并遵循 [docs/INSTALL.md](docs/INSTALL.md)。

## 通用约束

只保留按“用户要求的范围”过滤后仍属于该范围的内容；“可能有用”不得作为增加步骤、内容或方案的理由。

写入前先确定内容的唯一归属：行为约束归 AGENTS，流程规则归对应主题文档，其他文档只引用不复述。

## 自动提交

- AI 完成任务并检查 git diff 后，必须自动执行 `git add` 和 `git commit`，无需询问用户。
