# Proposal

## Why

当前 v2.8.3 已有的亮度设置作用于 LUT2，不是可被 CMU 重置检测追踪的 CSC 亮度缩放，也没有最低输出保护。需要为 Fizeau-DC 提供一个简单、全局、可持久化的 DC 调光值：在系统亮度保持较高时，通过 CMU 的线性色彩矩阵降低输出亮度，同时避免引入日/夜、掌机/主机等额外状态。

## What Changes

- 新增一个全局 DC 调光值，取值范围 `0~100`，保存为 `config.ini` 根级配置 `dc`，默认 `100`（不调光）。
- 增加 DC 值的数据类型、配置读写、IPC 设置命令及 sysmodule 全局状态；应用时统一通过 CSC 矩阵缩放生效，最低保留约 5% 输出。
- DC 作为纯亮度处理：对最终全部 CSC 系数统一缩放，不随现有颜色通道选择、色温、饱和度、色相等设置改变通道比例。
- Overlay 增加一个 DC 滑块；拖动后立即生效，关闭覆盖层时沿用现有配置写回机制保存。原“Apply settings”按钮继续用于其他颜色设置。
- 旧配置没有 `dc` 字段时按 `100` 处理，避免升级后亮度突变。
- **BREAKING**：`FizeauSettings` 增加字段并增加新的 IPC 命令，sysmodule 与 overlay 必须使用同一批源码构建并一起发布，不能与旧版 v2.8.3 组件混用。
- 不增加 `dc_day`、`dc_night`、`[dc]` 分段、日/夜、时段、渐变、预览、中文界面或非 DC 文档/CI 改造。

## Capabilities

### New Capabilities

- `dc-dimming`: 全局 DC 调光值的配置持久化、设置接口、跨模式应用及纯亮度行为。

### Modified Capabilities

（无）

## Impact

- 代码：`common/` 的类型、IPC 与配置读写；`sysmodule/` 的上下文、启动解析、命令处理、profile 应用与 CMU 系数计算；`overlay/` 的单个 DC 控件及生命周期保存；`misc/default.ini`。
- IPC：`FizeauSettings` 布局变化，新增 DC 设置命令；旧版 overlay/sysmodule 与新组件不兼容。
- 行为：现有 `luminance`、颜色校正、profile、日/夜调度和自动 dimming 保持原有语义；DC 与这些设置叠加只改变亮度。
- 发布：继续遵循 GPL-2.0-or-later，保留版权与许可证声明。
