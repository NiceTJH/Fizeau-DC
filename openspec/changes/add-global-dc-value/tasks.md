# Tasks

## 1. 公共数据类型、配置与 IPC

- [x] 1.1 在 `common/include/types.h` 增加 `DcDimming` 类型及 `MIN_DC = 0`、`MAX_DC = 100`、`DEFAULT_DC = 100`，验证常量值和类型定义正确。
- [x] 1.2 在 `common/include/fizeau.h` 的 `FizeauSettings` 末尾增加 `dc` 字段，并在命令枚举末尾增加 DC 设置命令及 C 接口；验证现有字段和命令顺序未被重排，命令编号追加在最后。
- [x] 1.3 在 `common/src/fizeau.c` 增加 `SetDc` 的 IPC 客户端封装；验证命令 ID 与头文件一致且只传递 DC 值。
- [x] 1.4 在 `common/include/config.hpp`、`common/src/config_parse.cpp`、`common/src/config.cpp` 增加单个根级 `dc` 成员、解析、范围限制、序列化及重置默认值；验证缺失键得到 100、越界值限制到 0～100、`Config::make()` 会写回 `dc`，且 application 的配置读写不会丢失该键。
- [x] 1.5 在 `misc/default.ini` 根级增加 `dc = 100`，只在根级增加该键；验证没有新增 `dc_day`、`dc_night`、`[dc]` 或非 DC 默认值改动。

## 2. sysmodule 应用

- [x] 2.1 在 `sysmodule/src/context.hpp` 增加全局 `dc` 状态，在 `sysmodule/src/main.cpp` 启动解析成功后从配置复制该值；验证初始值为 100，且没有迁入源仓库的 `ConfigReader`、profile 默认值重置或昼夜时间同步。
- [x] 2.2 在 `sysmodule/src/server.cpp` 增加 `SetDc` 命令处理：限制范围、更新 `context.dc`、调用 `profile.apply()`；验证新命令位于现有命令之后且不会修改其他命令语义。
- [x] 2.3 在 `sysmodule/src/profile.cpp` 的应用路径中把 `settings.dc` 设置为 `context.dc`，不增加日/夜解析或插值；验证 v2.8.3 的显示时钟检查和 `timeout == 0` 判断仍保留。
- [x] 2.4 在 `sysmodule/src/nvdisp.cpp` 的 `calculate_cmu()` 中，在最终 CSC 系数确定后对所有 9 个系数统一乘 DC 系数，系数使用 `0.05 + 0.95 * (clamp(dc, 0, 100) / 100)^2.2`；验证缩放覆盖全部通道、100 时为 1、0 时约为 0.05，并确认 v2.8.3 的 `if (!external)` 修复仍保留。

## 3. Overlay 控件与保存

- [x] 3.1 在 `overlay/src/gui.hpp`、`overlay/src/gui.cpp` 增加一个 DC 滑块及标题，初始值从 `config.dc` 读取；验证只有一个 DC 控件，默认显示 100，没有中文界面、重置按钮或预览命令。
- [x] 3.2 在滑块值变化时更新 `config.dc` 并调用新增的 `SetDc` IPC，使变化立即生效；验证无需点击“Apply settings”或重启，且原有“Apply settings”对颜色 profile 的行为保持不变。
- [x] 3.3 保留 overlay 析构时现有的 `Config::write()` 保存流程并确认根级 `dc` 被写回；验证正常关闭后重新读取能得到最新 DC 值，且未改动其他配置项的保存位置。

## 4. 许可证说明与集成审查

- [x] 4.1 在相关修改文件中保留 GPL-2.0-or-later 文件头、版权声明，并在 README 的 License/来源说明中写明基于 averne/Fizeau v2.8.3 与 Fizeau-DC 的 DC 修改来源；验证构建发布说明明确 sysmodule/overlay 必须同批更新。
- [x] 4.2 逐条对照 `specs/dc-dimming/spec.md` 的场景进行静态差异审查：根级持久化、跨模式保持、越界处理、CSC 公式、纯亮度、即时生效、旧配置默认 100、原有 luminance 不变；按用户要求不执行构建和浏览器测试。
- [x] 4.3 运行 `openspec validate add-global-dc-value --strict`（不构建项目），验证 spec、design、tasks 和 proposal 的格式与引用有效。

## Workflow follow-up

- 实现审查通过后，由用户在允许时另行安排 sysmodule 与 overlay 的同批构建、发布包验证和硬件验证。
- 满足项目审查要求后，再按 OpenSpec 流程归档该 change。
