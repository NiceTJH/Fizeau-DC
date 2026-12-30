# Fizeau-DC 发布流程

本项目以 **Fizeau-DC** 发布，代码基线为 Fizeau v2.8.3，版本从 `2.8.3` 开始迭代。发布包命名格式为：

```text
Fizeau-DC-<FZ_VERSION>-<短commit哈希>.zip
```

### 1. 准备发布提交

1. AI 完成代码改动并检查差异后自动提交，确认工作区干净，避免发布包文件名出现 `-dirty`。
2. 确认 `Makefile` 中的 `FZ_VERSION` 使用项目版本号（当前为 `2.8.3`）。
3. 确认 sysmodule 与 overlay 使用同一批源码构建，发布时一起更新。

### 2. 生成发布说明并推送 tag

发布说明提前写入 annotated tag 的 tag message。AI 根据上一个发布 tag 到当前提交的范围生成 Markdown 发布说明，例如：

```bash
cd /Users/tangjiahui/NiceTJH/Fizeau-DC
git tag -a v2.8.3-dc <release-commit> -m "Fizeau-DC 2.8.3" -m "<AI生成的发布说明>"
git push origin v2.8.3-dc
```

也可以是：

```bash
git tag -a v2.8.3-dc <release-commit> -F /tmp/fizeau-dc-release-notes.md
git push origin v2.8.3-dc
```

发布 tag 必须指向包含当前发布 workflow 的实际发布提交；后续提交或归档不要移动已经推送的 tag。后续版本沿用 `v<FZ_VERSION>-dc` 命名。

普通代码提交不推送 tag；只有推送 tag 才会触发远程发布构建，普通分支 push 和 pull request 不会触发。

### 3. 自动构建和发布

推送 tag 后，GitHub Actions 的 `.github/workflows/main.yml` 会：

1. 递归检出子模块并读取完整 tag 历史。
2. 执行 `make -C common` 和 `make dist`。
3. 读取 annotated tag message，生成 `release_notes.md`。
4. 把 `out/Fizeau-DC-<FZ_VERSION>-<短commit哈希>.zip` 上传为 workflow artifact。
5. 自动创建对应 tag 的 GitHub Release，附加发布包，并把 AI 写入 tag message 的发布说明作为 Release body。

查看构建和发布结果：

- Actions：https://github.com/NiceTJH/Fizeau-DC/actions
- Releases：https://github.com/NiceTJH/Fizeau-DC/releases

Release 由 workflow 自动创建，不需要手动新建 Release 或重复上传附件。

### 4. 发布结果校验

从 Actions artifact 或 GitHub Release 下载发布包后确认：

```bash
unzip -l Fizeau-DC-*.zip
shasum -a 256 Fizeau-DC-*.zip
```

发布包应包含：

- `atmosphere/contents/0100000000000F12/exefs.nsp`
- `atmosphere/contents/0100000000000F12/toolbox.json`
- `atmosphere/contents/0100000000000F12/flags/boot2.flag`
- `switch/.overlays/Fizeau.ovl`
- `switch/Fizeau/Fizeau.nro`
- `config/Fizeau/config.ini`（根级 `dc = 100`）
- `LICENSE`

AI 需要检查 Actions 构建结果和 GitHub Release 结果，确认 tag、标题、发布包文件名和 body 中的发布说明正确。

### 注意事项

- 发布说明必须写入 annotated tag message；使用 lightweight tag 时 workflow 会生成保底说明，不会包含详细的发布说明。
- 发布说明需要包含：基于 Fizeau v2.8.3、全局 DC 调光、sysmodule 与 overlay 必须同批更新，以及保留匹配固件的 `nvnflinger_cmu` IPS 补丁提示。
- 仓库不包含 `misc/patches/*.ips`；发布包内的 `atmosphere/exefs_patches/nvnflinger_cmu/` 为空。用户需要保留 SD 卡上已有且与固件匹配的补丁，或从官方 Fizeau v2.8.3 Release 获取。
- 发布包遵循 GPL-2.0-or-later，发布时附带 `LICENSE` 并提供对应源码。
- 版本号、包名和 tag 以实际发布提交为准；发布 tag 推送前先确认目标 commit 与发布包文件名中的短哈希一致。
- 发布 tag 必须继续指向实际构建发布包的提交，后续不要移动该 tag。
