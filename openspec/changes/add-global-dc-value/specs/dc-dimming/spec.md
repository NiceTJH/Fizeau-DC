# Spec Delta

## Purpose

为 Fizeau-DC 提供一个单一、可持久化的全局 DC 调光值，使用户可以在保持较高系统亮度的同时，通过统一降低显示输出亮度实现纯亮度的 DC 调光。

## ADDED Requirements

### Requirement: 全局 DC 值持久化

系统 SHALL 在 `config.ini` 根级保存一个全局 DC 值 `dc`，取值范围为 `0~100`，默认值为 `100`。该值 SHALL 不区分 profile、掌机/主机或白天/夜晚，并 SHALL 在覆盖层正常关闭及重新启动后保持。缺失该配置键时必须使用 `100`，超出范围的值必须限制到 `0~100`。

#### Scenario: 缺少 DC 配置
- **WHEN** 加载的 `config.ini` 没有根级 `dc` 键
- **THEN** 系统使用 `dc = 100`，不改变原有亮度

#### Scenario: DC 值持久化
- **WHEN** 用户将 DC 滑块设置为 50 并正常关闭覆盖层，然后重新启动覆盖层或 sysmodule
- **THEN** DC 值仍为 50

#### Scenario: DC 值跨模式保持
- **WHEN** 用户设置 `dc = 50` 后切换掌机/主机、profile 或白天/夜晚
- **THEN** 当前 DC 值仍为 50

#### Scenario: 越界值处理
- **WHEN** 配置或调用方提供小于 0 或大于 100 的 DC 值
- **THEN** 系统按最接近的边界值 `0` 或 `100` 处理该值

### Requirement: DC 亮度缩放

系统 SHALL 在 CMU 的 CSC 色彩矩阵上应用 DC 缩放，使 `dc = 100` 时不产生额外亮度变化，`dc = 0` 时保留约 5% 的输出，中间值按单调递减的亮度曲线变化。DC SHALL 在掌机和主机、所有 profile 及所有昼夜时段生效。

#### Scenario: DC 为 100
- **WHEN** `dc = 100`
- **THEN** CSC 系数不被额外缩放，显示亮度与未启用 DC 时一致

#### Scenario: DC 为 0
- **WHEN** `dc = 0`
- **THEN** 显示输出保留约 5% 的亮度，而不是完全黑屏

#### Scenario: DC 为 50
- **WHEN** `dc = 50`
- **THEN** 线性 CSC 输出约为未调光时的 25.7%

#### Scenario: 不同设备模式使用同一 DC
- **WHEN** 系统在掌机与主机模式之间切换，或切换 profile、昼夜时段
- **THEN** 使用同一个全局 DC 值应用亮度缩放

### Requirement: DC 为纯亮度处理

DC SHALL 对最终 CSC 系数统一缩放，使所有颜色通道按相同比例变暗，并且 SHALL 不改变色温、饱和度、色相或颜色通道选择产生的相对色彩关系。即使现有颜色通道选择只启用部分通道，DC 仍必须对全部通道均匀生效。

#### Scenario: 默认颜色通道下降低 DC
- **WHEN** 颜色通道选择为全部，用户降低 DC
- **THEN** 红、绿、蓝通道按相同比例变暗，不产生色偏

#### Scenario: 只启用部分颜色通道时降低 DC
- **WHEN** 颜色通道选择只启用了红色，用户降低 DC
- **THEN** 红、绿、蓝通道仍按相同比例变暗，DC 不因通道选择而只作用于部分通道

#### Scenario: 与现有颜色设置共存
- **WHEN** 用户设置色温、饱和度、色相后调整 DC
- **THEN** 这些颜色设置仍按原有方式生效，DC 只叠加亮度缩放

### Requirement: DC 即时生效与控制界面

覆盖层 SHALL 提供一个 DC 滑块，初始值来自已保存的全局 DC 值。用户调整滑块时，新值 SHALL 立即应用到显示，不要求重启或点击“Apply settings”；现有“Apply settings”按钮仍用于其他颜色设置。覆盖层正常关闭时，DC 值 SHALL 通过现有配置写回流程保存。

#### Scenario: 拖动滑块立即生效
- **WHEN** 用户拖动 DC 滑块改变数值
- **THEN** 显示亮度立即按新值变化，无需重启或点击“Apply settings”

#### Scenario: 保存后重新打开
- **WHEN** 用户调整 DC 后正常关闭覆盖层并再次打开
- **THEN** DC 滑块显示上次保存的值，显示亮度也与该值一致

#### Scenario: 其他设置仍使用原应用流程
- **WHEN** 用户修改色温等现有颜色设置并点击“Apply settings”
- **THEN** 原有颜色设置按原流程应用，且当前 DC 值保持生效

### Requirement: DC 组件兼容性

包含 DC 字段的 `FizeauSettings` 及新增 IPC 命令属于同一版本契约，sysmodule 与 overlay SHALL 从同一批源码构建并一起发布。旧版 sysmodule 与新版 overlay、或旧版 overlay 与新版 sysmodule 的组合 MUST NOT 被视为兼容组合。

#### Scenario: 同批组件
- **WHEN** 发布包中的 sysmodule 与 overlay 来自同一批 DC 源码构建
- **THEN** DC 设置、应用和保存正常工作

#### Scenario: 混用旧版组件
- **WHEN** 用户只替换 sysmodule 或只替换 overlay，使新旧版本混用
- **THEN** 该组合不属于受支持配置，发布说明必须要求同时更新两者

### Requirement: 原有设置保持独立

DC SHALL 作为新增设置保留现有 `luminance`、颜色校正、profile、日/夜调度和自动 dimming 的原有语义与配置格式；DC 不得替代或修改这些设置的保存位置和计算规则。旧配置缺少 DC 字段时，原有亮度行为 MUST 保持不变。

#### Scenario: 原有亮度设置不受影响
- **WHEN** 用户调整现有 `luminance`
- **THEN** 其取值、保存位置和 LUT2 亮度行为与 v2.8.3 一致

#### Scenario: 旧配置升级
- **WHEN** v2.8.3 的现有 `config.ini` 被新版本加载
- **THEN** 缺少 `dc` 时默认 `100`，其他配置项和实际亮度不因升级而改变
