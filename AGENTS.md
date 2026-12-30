# AGENTS.md

## Fizeau-DC 发布流程

Fizeau-DC 的发布流程维护在 [docs/RELEASE.md](docs/RELEASE.md)。

涉及版本发布、创建 tag、触发 GitHub Actions 远程构建或创建 GitHub Release 时，先阅读并遵循该文档。

## 通用约束

只保留按“用户要求的范围”过滤后仍属于该范围的内容；“可能有用”不得作为增加步骤、内容或方案的理由。

写入前先确定内容的唯一归属：行为约束归 AGENTS，流程规则归对应主题文档，其他文档只引用不复述。

## 自动提交与发布

- AI 完成任务并检查 git diff 后，必须自动执行 `git add` 和 `git commit`，无需询问用户。
- 普通代码提交不推送 tag。
- 用户要求发布新版本时，AI 自动根据上一个发布 tag 到当前提交的范围生成发布说明，写入 annotated tag message，创建并推送 `v<FZ_VERSION>-dc` tag。
- 推送 tag 后由 GitHub Actions 自动构建并创建 GitHub Release；AI 需要检查 Actions 构建和 Release 结果。
