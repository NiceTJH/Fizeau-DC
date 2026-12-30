# Fizeau-DC 发布流程

### 1. 准备发布

- 工作区必须干净。
- 确认 `Makefile` 的 `FZ_VERSION` 是本次发布版本。
- sysmodule 与 overlay 使用同一批源码构建。

### 2. 创建并推送 tag

AI 根据上一个发布 tag 到当前提交的变更生成发布说明，写入 annotated tag message：

```bash
git tag -a v<FZ_VERSION>-dc <release-commit> -F /tmp/release-notes.md
git push origin v<FZ_VERSION>-dc
```

- `<release-commit>` 必须包含当前发布 workflow。
- 普通代码提交不推送 tag；只有推送 tag 才触发发布构建。
- tag 推送后不要移动。

### 3. 自动构建和发布

GitHub Actions 会自动：

1. 构建并将 `out/Fizeau-DC-<FZ_VERSION>-<短commit哈希>.zip` 上传为 artifact。
2. 读取 tag message 作为发布说明。
3. 创建 GitHub Release，附加发布包和发布说明。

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
