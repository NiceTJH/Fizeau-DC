<div align="center">
  <img src="application/icon.jpg" width="96" alt="Fizeau-DC logo">

  # Fizeau-DC

  *适用于 Nintendo Switch 的全局 DC 调光与显示色彩控制*

  **中文** | [English](README.en.md)

  [![构建状态](https://img.shields.io/github/actions/workflow/status/NiceTJH/Fizeau-DC/main.yml?style=flat-square&label=build)](https://github.com/NiceTJH/Fizeau-DC/actions)
  [![发布版本](https://img.shields.io/github/v/release/NiceTJH/Fizeau-DC?style=flat-square)](https://github.com/NiceTJH/Fizeau-DC/releases/latest)
  [![许可证](https://img.shields.io/badge/license-GPL--2.0--or--later-blue?style=flat-square)](LICENSE)

  [功能](#功能) • [安装](#安装) • [使用](#使用) • [配置](#配置) • [构建](#构建)
</div>

## 项目概述

Fizeau-DC 是基于 [averne/Fizeau](https://github.com/averne/Fizeau) v2.8.3 的 Nintendo Switch 显示调节工具。它通过 Tegra CMU 调整色彩和亮度，并新增一个保存在 `config.ini` 中的全局 DC 调光值。

项目包含 boot2 sysmodule、Tesla-Menu 覆盖层，以及可选的独立 NRO。

## 功能

- **全局 DC 调光** — 单个 0～100 的全局值保存于 `config.ini`，默认 100（关闭）。
- **纯亮度控制** — DC 在线性空间统一缩放最终 CSC 矩阵，最低保留约 5% 输出。
- **实时调整** — 修改覆盖层滑块后立即生效；关闭覆盖层时保存该值。
- **色彩控制** — 色温、饱和度、色相，以及可选择的颜色通道。
- **色调映射** — 可配置的对比度、伽马、亮度和色彩范围。
- **颜色滤镜** — 可选择只保留红色、绿色或蓝色。
- **定时设置** — 支持白天/夜晚配置以及平滑的黄昏/黎明过渡。
- **两种入口** — Tesla 覆盖层便于快速调整，另有可选的独立程序。

## 安装

### 环境要求

- 最新版 [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) CFW
- Switch 固件 9.0.0 或更高版本
- 使用覆盖层需要安装 [Tesla-Menu](https://github.com/WerWolv/Tesla-Menu) 和 [ovlloader](https://github.com/WerWolv/nx-ovlloader)
- 与当前固件匹配的 `nvnflinger_cmu` IPS 补丁

### 安装步骤

1. 从 [发布页](https://github.com/NiceTJH/Fizeau-DC/releases/latest) 下载最新版本的 zip。
2. 将压缩包内容合并到 SD 卡根目录。
3. 如需保留原有设置，请保留现有的 `config/Fizeau/config.ini`。
4. 重启主机。
5. 按 `L + 方向键下 + 方向键右` 打开 Tesla 菜单，选择 **Fizeau-DC**。

> [!IMPORTANT]
> 发布包不包含 `nvnflinger_cmu` IPS 补丁。请保留 SD 卡上已有的匹配补丁，或从官方 Fizeau v2.8.3 发布包获取。

> [!IMPORTANT]
> sysmodule（`exefs.nsp`）和覆盖层（`Fizeau.ovl`）必须来自同一个 Fizeau-DC 发布版本并一起更新，不能与旧版 Fizeau 组件混用。

> [!IMPORTANT]
> 从 Fizeau_DC 升级时，请先删除 `switch/.overlays/DC-Dimming.ovl`，并删除 `switch/.overlays/` 下任何改名残留的旧版 `*Fizeau*.ovl`。旧组件的 IPC 结构不兼容，混用可能导致崩溃或配置损坏。

## 使用

打开覆盖层后，可使用方向键或触摸屏操作：

- **DC 调光** — 顶部滑块控制全局 DC 亮度，按 `Y` 可重置为 100。
- **DC 调整立即生效** — 不需要重启，也不需要点击“Apply settings”。
- **应用设置** — 原按钮仍用于应用颜色配置。
- **系统亮度** — 想要类 DC 的调光效果，建议保持较高的系统亮度，再通过 DC 值降低亮度。

可选的独立程序位于 `switch/Fizeau/Fizeau.nro`。

## 配置

配置文件按以下优先级保存于 `/switch/Fizeau/config.ini` 或 `/config/Fizeau/config.ini`。

全局 DC 值是根级配置项：

```ini
dc = 100
```

- 范围：`0`～`100`
- `100`：不进行 DC 调光
- `0`：最低输出，约为 5%
- 缺少 `dc`：默认使用 `100`

DC 值是全局设置，不按 profile 或白天/夜晚分别保存。

## 构建

构建需要 [devkitA64](https://devkitpro.org/wiki/devkitPro_pacman)、`switch-glm` 和 `rsync`。

```bash
git clone --recursive https://github.com/NiceTJH/Fizeau-DC.git
cd Fizeau-DC

make -C common -j"$(nproc)"
make dist -j"$(nproc)"
```

发布 zip 生成在 `out/` 目录。也可以使用 Docker 构建脚本：

```bash
bash build-docker.sh
```

发布版本由 `Makefile` 中的 `FZ_VERSION` 控制。推送匹配的 tag 会触发远程构建和发布，具体见 [docs/RELEASE.md](docs/RELEASE.md)。

## 项目结构

| 路径 | 用途 |
|---|---|
| `application/` | 可选的独立 NRO |
| `sysmodule/` | boot2 sysmodule |
| `overlay/` | Tesla-Menu 覆盖层 |
| `common/` | 公共类型、IPC、配置与颜色算法 |
| `lib/` | 子模块与依赖 |
| `misc/` | 默认配置与工具脚本 |
| `docs/` | 发布文档 |

## 工作原理

Fizeau-DC 通过 Tegra CMU 的三个阶段处理显示输出：

1. **LUT1** 将 8 位 sRGB 输入转换为线性光。
2. **CSC** 应用色彩与 DC 计算。
3. **LUT2** 将修正后的线性输出映射回 sRGB。

DC 值作为统一倍率作用于最终 CSC 系数。因此它只影响亮度；同时 CSC 的变化会被 CMU 重置检测追踪，在显示重新初始化后可以重新应用 DC。

> [!NOTE]
> 这里的 DC 调光是通过 CMU 进行的数字显示信号缩放，不是直接控制面板背光或 PWM。

## 致谢

- [averne/Fizeau](https://github.com/averne/Fizeau) — 上游项目及原始实现
- Fizeau-DC 贡献者 — 全局 DC 调光实现与发布自动化
- [zakiph27](https://github.com/zakiph27) — 图标与测试

Fizeau-DC 是遵循 GPL-2.0-or-later 的自由软件，完整条款见 [LICENSE](LICENSE)。
