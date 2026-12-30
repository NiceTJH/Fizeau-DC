# Fizeau-DC 安装说明

本文件供 agent 指导或执行 Fizeau-DC 插件安装时使用。下文路径中的变量必须先由实际值替换：

```bash
RELEASE_ZIP=/path/to/Fizeau-DC-<version>-<commit>.zip
SD_ROOT=/path/to/sd/card/root
BACKUP_DIR=/path/to/backup/directory
```

如果 SD 卡未挂载，停止操作并要求用户提供 `SD_ROOT`；不要猜测路径。

## 1. 检查前置条件

1. 确认目标设备运行最新版 Atmosphère，固件版本为 9.0.0 或更高。
2. 确认使用 Tesla 覆盖层时已安装 Tesla-Menu 和 ovlloader。
3. 确认 SD 卡已有与当前固件匹配的 `atmosphere/exefs_patches/nvnflinger_cmu/*.ips`。
   如缺失，停止安装，让用户从官方 Fizeau v2.8.3 发布包获取匹配补丁。
4. 确认 `RELEASE_ZIP` 是完整的 Fizeau-DC 发布包，且文件存在。

## 2. 备份现有安装

将以下现有路径复制到 SD 卡之外的 `BACKUP_DIR`，保持目录结构；不存在则跳过：

- `atmosphere/contents/0100000000000F12/`
- `switch/.overlays/Fizeau.ovl`
- `switch/.overlays/DC-Dimming.ovl`（旧 Fizeau_DC 入口，存在则备份）
- `switch/Fizeau/Fizeau.nro`
- `config/Fizeau/config.ini`
- `atmosphere/exefs_patches/nvnflinger_cmu/`

不要删除或改动 SD 卡上的 `atmosphere/exefs_patches/nvnflinger_cmu/`。

## 3. 检查发布包

执行并确认输出包含以下条目：

```bash
unzip -l "$RELEASE_ZIP"
```

必须包含：

- `atmosphere/contents/0100000000000F12/exefs.nsp`
- `atmosphere/contents/0100000000000F12/toolbox.json`
- `atmosphere/contents/0100000000000F12/flags/boot2.flag`
- `switch/.overlays/Fizeau.ovl`
- `switch/Fizeau/Fizeau.nro`
- `config/Fizeau/config.ini`
- `LICENSE`

缺少任一必需文件时停止。

## 4. 合并安装

不要删除或清空 SD 卡的 `atmosphere/`、`switch/` 或 `config/` 目录。

升级自 Fizeau_DC 或更早的 Fizeau 时，先删除旧入口和不属于本发布包的旧 ABI 覆盖层副本（不存在则跳过）：

```bash
rm -f "$SD_ROOT/switch/.overlays/DC-Dimming.ovl"
```

`Fizeau.ovl` 由本发布包覆盖；不要保留任何其他 `*Fizeau*.ovl` 旧副本，旧组件的 IPC 结构不兼容，混用可能崩溃或写坏配置。

如果用户已有 `config/Fizeau/config.ini` 且需要保留设置，安装时排除该文件：

```bash
unzip -o "$RELEASE_ZIP" -d "$SD_ROOT" -x 'config/Fizeau/config.ini'
```

否则正常合并解压：

```bash
unzip -o "$RELEASE_ZIP" -d "$SD_ROOT"
```

必须保留已有的 `atmosphere/exefs_patches/nvnflinger_cmu/*.ips`。发布包中的该目录为空，合并解压不应删除已有 IPS 文件。

## 5. 校验安装结果

确认核心文件存在：

```bash
for f in \
  atmosphere/contents/0100000000000F12/exefs.nsp \
  atmosphere/contents/0100000000000F12/toolbox.json \
  atmosphere/contents/0100000000000F12/flags/boot2.flag \
  switch/.overlays/Fizeau.ovl \
  switch/Fizeau/Fizeau.nro \
  LICENSE; do
  test -f "$SD_ROOT/$f" || { echo "MISSING: $f"; exit 1; }
done
```

确认没有旧覆盖层残留：

```bash
if [ -e "$SD_ROOT/switch/.overlays/DC-Dimming.ovl" ]; then
  echo "REMOVE: switch/.overlays/DC-Dimming.ovl"
  exit 1
fi
```

确认 sysmodule、overlay 和独立程序与发布包一致：

```bash
for f in \
  atmosphere/contents/0100000000000F12/exefs.nsp \
  switch/.overlays/Fizeau.ovl \
  switch/Fizeau/Fizeau.nro; do
  test "$(unzip -p "$RELEASE_ZIP" "$f" | shasum -a 256 | cut -d' ' -f1)" = \
       "$(shasum -a 256 "$SD_ROOT/$f" | cut -d' ' -f1)" || exit 1
done
```

确认 `config/Fizeau/config.ini` 存在。如果它是用户原有配置，应仍保留；如果是新安装，应来自发布包。

确认补丁目录仍有 `.ips` 文件：

```bash
find "$SD_ROOT/atmosphere/exefs_patches/nvnflinger_cmu" -maxdepth 1 -name '*.ips' -type f
```

没有输出时停止安装并报告，不能继续重启。

## 6. 重启并验证

1. 安全弹出 SD 卡并放回主机，重启主机。
2. 按 `L + 方向键下 + 方向键右` 打开 Tesla 菜单，应看到 **Fizeau-DC**。
3. 打开覆盖层，确认顶部出现 `DC dimming` 滑块。
4. 调整 DC 值，确认亮度立即变化。
5. 正常关闭覆盖层并重新打开，确认 DC 值保持。
6. 确认重启后 DC 值仍保持；切换掌机/主机、profile、白天/夜晚时 DC 值不变。

## 7. 失败处理与回滚

出现以下任一情况时停止并报告：缺少前置条件、缺少 IPS、发布包文件不完整、文件复制失败、校验失败。

回滚时从 `BACKUP_DIR` 恢复：

- `atmosphere/contents/0100000000000F12/`
- `switch/.overlays/Fizeau.ovl`
- `switch/.overlays/DC-Dimming.ovl`
- `switch/Fizeau/Fizeau.nro`
- `config/Fizeau/config.ini`

回滚时不要删除 `atmosphere/exefs_patches/nvnflinger_cmu/`。

如从 Fizeau_DC 升级，回滚时恢复 `switch/.overlays/DC-Dimming.ovl`，并删除本版本安装的 `switch/.overlays/Fizeau.ovl`。

禁止把不同版本的 `exefs.nsp` 与 `Fizeau.ovl` 混用；两者必须来自同一个发布包。也不要保留旧版 `DC-Dimming.ovl` 或改名残留的旧版 `*Fizeau*.ovl`。
