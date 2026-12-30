# Design

## Context

请先阅读 `proposal.md` 的 Why 和 `specs/dc-dimming/spec.md` 的行为契约。当前项目的基线是上游 Fizeau v2.8.3（`5bf3f0d`），其架构如下：

- `common/` 定义 `FizeauSettings`、IPC 命令、配置解析与序列化；配置文件的根级保存全局键，`[profileN]` 保存 profile，颜色设置以白天/夜晚成对保存。
- `sysmodule/src/main.cpp` 在启动时把配置解析到 `Context`；`ProfileManager::apply()` 根据当前显示模式、profile 和昼夜时段构造 `FizeauSettings`，再调用 `DisplayController::apply_color_profile()`。
- `DisplayController::calculate_cmu()` 依次把色温、对比度、饱和度、色相写入 CSC 系数，然后生成 LUT1/LUT2，并应用现有 `luminance` 和 `color range`。
- 现有 `luminance` 作用于 LUT2，是伽马后的输出增益；CMU 重置检测比较的是 CSC 影子值。
- overlay 通过 `Config` 读取并写回 `config.ini`，通过 IPC 修改 sysmodule 状态；原有“Apply settings”按钮调用 `Config::apply()` 发送当前 profile。overlay 的析构函数通过现有 `Config::write()` 保存配置。
- 独立 `application/` 也使用 `Config` 读取配置并在退出时写回，因此新增的根级 DC 字段必须能被该类原样保留，避免其保存配置时丢失 DC 值。

本变更参考的源实现是 `~/tjh/Fizeau-DC` 的 `1e9b050`（基于 v2.8.2 的 DC 实现）。目标项目是 v2.8.3，上游在这两个版本之间修改了 `sysmodule/src/nvdisp.cpp` 和 `sysmodule/src/profile.cpp`；本次只移植需要的 DC 计算，不整文件回退。

## Goals / Non-Goals

**Goals:**

- 一个全局 `dc` 值（0～100），持久化在 `config.ini` 根级，默认 100（不调光）。
- DC 通过 CSC 矩阵缩放生效，最低保留约 5% 输出，并在掌机、主机、所有 profile、所有昼夜时段使用同一值。
- DC 是纯亮度缩放：不改变色温、饱和度、色相或通道间的相对比例，不受 `components` 通道选择影响。
- overlay 提供单个 DC 滑块，调整后立即生效，正常关闭时沿用现有配置保存流程。
- 保留 v2.8.3 的上游修复、现有 `luminance` 和所有颜色/profile 配置语义。
- 新组件同批发布，保持 GPL-2.0-or-later 许可证与上游署名。

**Non-Goals:**

- 不实现 `dc_day`、`dc_night`、`[dc]` 配置段、掌机/主机或白天/夜晚独立 DC 值。
- 不实现时段、渐变、独立预览命令、`DcConfig`、`DcPreview`。
- 不迁移源仓库的中文界面、重置按钮、自动应用改造、非 DC 的 UI 修复、文档、CI 或诊断报告。
- 不替换或改变现有 `luminance` 的 LUT2 行为。
- 不在本次 change 中决定 Fizeau-DC 的具体后续版本号、包名或品牌视觉；这些属于发布层工作和后续版本节奏。

## Decisions

### 1. 全局根级配置值而不是 profile 字段

采用 `config.ini` 根级 `dc = <0..100>`，`Config` 增加单个 `dc` 成员，默认 `DEFAULT_DC = 100`（实现时以项目既有命名风格定义常量）。`Config::ini_handler` 仅处理根级 `dc`，`Config::make()` 在根级输出它。

理由：需求明确只保存一个全局值；根级键天然跨越 profile、掌机/主机、白天/夜晚，且不会污染现有 `[profileN]` 格式。相比把值放进 `FizeauSettings` 的 day/night 字段再同步，根级方案没有多份副本和同步问题。

替代方案：复用 `FizeauSettings.dc` 并存成 `dc_day = dc_night`。该方案仍然产生 profile 粒度和两份来源，切换 profile 时会改变 DC，不满足单一全局值，放弃。

配置加载时对缺失键使用默认 100，对越界值限制到 0～100。旧配置缺少该键时保持原亮度；下一次正常保存会写出 `dc` 键。

### 2. DC 数据类型、IPC 和上下文

- `types.h` 增加 `DcDimming`（`uint8_t`）及 `MIN_DC = 0`、`MAX_DC = 100`、`DEFAULT_DC = 100`。
- `FizeauSettings` 在现有字段末尾追加 `DcDimming dc`，尽量不改变已有字段顺序；由于 IPC 结构整体大小改变，仍属于 **BREAKING**，sysmodule 与 overlay 必须同时构建发布。
- `FizeauCommandId` 在枚举末尾追加一个 `FizeauCommandId_SetDc`，不重排现有命令编号；`fizeau.h`/`fizeau.c` 增加对应 C 接口。
- `Context` 增加一个 `DcDimming dc = DEFAULT_DC`。sysmodule 启动解析成功后把 `config.dc` 写入 `context.dc`；覆盖层从 `config.ini` 读取初始显示值。
- `server.cpp` 的 `SetDc` 处理把请求值限制到 0～100，更新 `context.dc` 后调用 `profile.apply()`。不需要 `GetDc`：overlay 已有配置文件读取路径，sysmodule 启动时也会读取同一个持久化值。

理由：仅新增一个最小设置命令，不把 DC 混入现有 profile 的 SetProfile 语义。把命令 ID 追加在末尾可避免现有命令编号变化。

替代方案：通过 `SetProfile` 把 DC 写入每个 profile。会引入 profile 副本、切换 profile 的同步问题，并且与“全局单一值”冲突，放弃。

### 3. 应用路径：全局覆盖 + 最终 CSC 统一缩放

`ProfileManager::apply()` 在按原有逻辑得到 day/night/dimming 的 `settings` 之后，把 `settings.dc` 设置为当前 `context.dc`。这样无论当前实际使用哪个 profile、白天还是夜晚、掌机还是主机，DC 都相同；现有 `luminance`、颜色和自动 dimming 计算不被改动。

`DisplayController::calculate_cmu()` 保留 v2.8.3 的全部颜色计算，在最终 9 个 CSC 系数写入 `Cmu` 之后，将每个 CSC 系数统一乘以：

```
dc_pct    = clamp(dc, 0, 100) / 100
dc_factor = 0.05 + 0.95 * dc_pct^2.2
```

系数缩放覆盖全部 9 个 CSC 项，包括因 `components` 选择而保留默认单位矩阵的行/列。这样 DC 始终是三通道等比例缩放；即使颜色通道选择只启用红色，绿色和蓝色也一起变暗，不产生 DC 造成的偏色。由于这是矩阵的统一标量倍数，色温、饱和度、色相等已计算的相对系数保持不变；DC 与 `luminance`、颜色范围、自动 dimming 的叠加只改变亮度。

注意：源实现的 DC 缩放发生在条件复制 CSC 系数之前，只影响启用的通道；本设计有意在最终系数上缩放，以保证纯亮度并满足规格中的通道场景。这是与源行为的唯一有意差异。

`nvdisp.cpp` 的 v2.8.3 修复（外接屏幕判断）与 `profile.cpp` 的 v2.8.3 修复（按当前显示头检查时钟、`timeout == 0` 判断）必须保留，不整文件覆盖。

### 4. Overlay 交互和持久化

- `FizeauOverlayGui` 增加一个 DC 滑块和对应标题，初始进度取自 `config.dc`；控件放在现有设置列表的显著位置。
- 滑块值变化时更新 `config.dc` 并调用新增的 `SetDc` IPC，使 sysmodule 立即 `profile.apply()`；不需要应用按钮或重启。
- 保留原来的“Apply settings”按钮和 `Config::apply()`，它继续只发送颜色 profile。DC 不改变这个按钮的语义。
- 正常关闭 overlay 时，现有析构函数调用 `Config::write()` 将根级 `dc` 写回；重新打开 overlay 和重启 sysmodule 都读取该保存值。
- 不增加中文翻译、重置按钮、预览命令或自动应用整页改造。

### 5. 构建、发布和许可证

sysmodule 与 overlay 共享 `FizeauSettings` 和命令枚举，必须由同一批源码构建并作为同一发布包一起分发。发布说明要明确旧组件混用不受支持，回滚时也要恢复成一对匹配的旧组件。

DC 计算和字段来自 GPL-2.0-or-later 的 Fizeau-DC 源；保留目标项目原有 GPL 文件头、版权声明和 LICENSE，并在修改说明或 README 的 License 段落中注明基于 averne/Fizeau v2.8.3 以及 Fizeau-DC 的 DC 修改来源。发布二进制时继续提供对应源码和 LICENSE。

## Risks / Trade-offs

- **[IPC 结构体尺寸变化]** 旧 overlay 与新 sysmodule 或反之可能错位 → 追加字段和命令时不重排既有内容，发布包强制同批构建；README/发布说明明确不能混用，回滚成对恢复。
- **[纯亮度与源实现行为不同]** 源实现受 `components` 影响，若直接复制可能在部分颜色通道关闭时偏色 → 按设计在最终 9 个 CSC 系数上统一缩放，并在静态审查中确认所有通道都被缩放；不使用源文件的整文件替换。
- **[旧配置升级亮度突变]** 没有 `dc` 的旧配置若默认 0 或 50 会异常变暗 → 默认 100，并只在新配置保存时写出该键；规格中的“缺少 DC 配置”场景覆盖该行为。
- **[异常退出可能丢失最新 DC 保存]** overlay 仅在正常析构时写配置，强制退出或崩溃可能保留旧文件值 → 沿用现有 Fizeau 配置保存语义；正常关闭/重新打开场景必须正常。若未来需要更强持久性，可另行考虑滑块改变时保存或在启动时同步，不在本最小变更中扩展。
- **[低值量化]** QS18 CSC 系数只有有限小数位，极低 DC 值可能有量化影响 → 最低 5% 保护与源实现一致，0～100 输入先限制范围；静态审查确保公式与类型转换正确。
- **[变更验证受限]** 当前按用户要求不构建项目、不启动浏览器测试 → 本轮只完成规划和静态差异审查；构建和硬件验证不在当前执行动作中，发布前由用户安排验证。
- **[许可证遗漏]** 迁移代码可能丢失版权头或二进制发布缺少源码 → 保留 LICENSE 与文件头，增加来源/修改说明，发布时附带源码与许可证。

## Migration Plan

1. 从当前 `master`（v2.8.3，`5bf3f0d`）创建独立实现分支，不导入源仓库历史、不做整树覆盖。
2. 按规格实现公共类型/配置/IPC、sysmodule 应用、overlay DC 控件和必要许可证署名；只取 DC 代码块，保留 v2.8.3 上游修复。
3. 做静态审查：确认根级 `dc` 读写、IPC 命令编号追加在末尾、最终 9 个 CSC 系数统一缩放、默认 100、无日/夜配置和非 DC 文件改动；按用户要求不构建、不启动浏览器。
4. 后续发布时，由同一源码构建 sysmodule 与 overlay，成对发布并更新发布说明；如果回滚，恢复匹配的旧组件和旧配置备份。
