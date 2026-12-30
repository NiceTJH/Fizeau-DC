# Fizeau-DC 发布流程

### 1. 确定发布版本

- 发布前必须更新 `Makefile` 的 `FZ_VERSION`，遵循 SemVer。
- 用户指定 Minor 或 Major 时按指定级别递增；未指定时默认递增 Patch。
  - Patch：`2.8.3` → `2.8.4`
  - Minor：`2.8.3` → `2.9.0`
  - Major：`2.8.3` → `3.0.0`
- 提交版本修改，确保工作区干净。
- sysmodule 与 overlay 使用同一批源码构建。
- 发布 tag 必须与版本一致：`v<FZ_VERSION>`，例如 `FZ_VERSION = 2.8.4` 对应 tag `v2.8.4`。

### 2. 创建并推送发布 tag

AI 根据上一个发布 tag 到当前提交的变更生成发布说明，写入 annotated tag message：

```bash
git tag -a v<FZ_VERSION> <release-commit> -F /tmp/release-notes.md
git push origin v<FZ_VERSION>
```

- `<release-commit>` 必须包含当前发布 workflow 和本次版本修改。
- 普通代码提交不推送 tag；只有推送 tag 才触发发布构建。
- tag 推送后不要移动。

### 3. 自动构建和发布

GitHub Actions 会自动：

1. 校验 tag 与 `Makefile` 的 `FZ_VERSION` 一致；不一致时构建失败。
2. 构建并将 `out/Fizeau-DC-<FZ_VERSION>-<短commit哈希>.zip` 上传为 artifact。
3. 读取 tag message 作为发布说明。
4. 创建 GitHub Release，附加发布包和发布说明。

- Actions：https://github.com/NiceTJH/Fizeau-DC/actions
- Releases：https://github.com/NiceTJH/Fizeau-DC/releases

不要手动创建 Release 或重复上传附件。

### 4. 检查发布结果

- Actions 构建成功，GitHub Release 已创建。
- Release 的 tag、标题、发布包和发布说明正确。
- 发布包包含 `exefs.nsp`、`toolbox.json`、`boot2.flag`、`Fizeau.ovl`、`Fizeau.nro`、`config.ini` 和 `LICENSE`。

### 注意事项

- 发布说明包含：基于 Fizeau v2.8.3、全局 DC 调光、sysmodule 与 overlay 必须同批更新。
- 仓库不包含 `misc/patches/*.ips`；发布包内的 `nvnflinger_cmu` 目录为空。用户需保留 SD 卡上匹配固件的 IPS 补丁，或从官方 Fizeau v2.8.3 Release 获取。
- 发布包遵循 GPL-2.0-or-later，发布时提供对应源码。
