# ScrollShift

[English](README.en.md)

ScrollShift 是一个极简的 macOS 滚轮方向修正工具。它保留触摸板的“自然滚动”，同时把传统鼠标滚轮反转为常见的 Windows 式方向，解决“触摸板和鼠标手感相反”的问题。

它不追求大而全，只做一件事：让普通鼠标滚轮和触摸板方向一致，并保持极低的后台占用。

## 两种独立安装包

ScrollShift 提供两个互不依赖的安装包，用户只需要二选一。

| 维度 | 全量版 `ScrollShift.app` | Lite 版 `ScrollShiftLite.app` |
| --- | --- | --- |
| 界面 | 菜单栏图标 + 开关 | 纯后台，无菜单栏图标 |
| 控制方式 | 图形菜单直接切换 | 默认开启，随登录自动运行 |
| 适合人群 | 希望可视化控制 | 追求极致轻量、几乎无感 |
| 安装包 | `ScrollShift-v0.1.0-macOS.dmg` | `ScrollShiftLite-v0.1.0-macOS.dmg` |

两个包不会互相切换，也不需要同时安装。

## 功能

- 反转传统鼠标滚轮的滚动方向
- 保留触摸板的自然滚动
- 菜单栏图标和开关
- 支持开机自启
- 单文件实现，无 Electron、无 Web 服务、无多余框架
- 极低内存和 CPU 占用

## 适用场景

如果你希望：

- 触摸板保持 macOS 的“自然滚动”
- 鼠标滚轮使用 Windows 式方向
- 两者在物理直觉上保持一致
- 后台常驻工具尽量轻量

那么 ScrollShift 就是为你准备的。

## 系统要求

- macOS 13.0 或更高版本
- Apple Silicon 或 Intel
- 需要授予“辅助功能”权限

## 安装

按需下载其中一个版本：

- 全量版：`ScrollShift-v0.1.0-macOS.dmg`
- Lite 版：`ScrollShiftLite-v0.1.0-macOS.dmg`

安装步骤相同：

1. 双击打开镜像
2. 将对应的 `.app` 拖入 `Applications`
3. 启动应用
4. 在系统提示中授予“辅助功能”权限

全量版会常驻在 macOS 右上角菜单栏中；Lite 版不会显示菜单栏图标。


## 使用

菜单栏图标提供：

- **反向滚动**：开启或关闭鼠标滚轮方向反转
- **开机自启**：切换登录时自动启动
- **退出 ScrollShift**：退出应用

建议配合系统设置中的“自然滚动”使用；如果你关闭了系统自然滚动，也建议同时关闭 ScrollShift，避免方向被再次反转。

## 构建

```sh
make clean
make app
```

生成可安装镜像：

```sh
make dmg
```

仅构建命令行守护进程：

```sh
make
```

构建 Lite 版安装镜像：

```sh
make lite-dmg
```

## 技术说明

ScrollShift 使用 macOS 的 `CGEventTap` 监听滚轮事件，并只处理传统的、非连续的滚轮输入。对于触摸板产生的连续滚动事件，ScrollShift 会直接放行，因此不会干扰触摸板手势。

核心实现位于 [main.c](main.c) 和 [App/main.m](App/main.m)。

当前版本使用 `kCGScrollWheelEventIsContinuous` 区分滚轮和触摸板，这是轻量且有效的方案，适合普通有线或无线鼠标。

Lite 版二进制只链接 `CoreGraphics`、`CoreFoundation` 和 `ApplicationServices`，不加载 `AppKit`，因此比常规菜单栏模式更省内存。

## 性能

在一台 Apple Silicon Mac 上实测：

| 指标 | 全量版 | Lite 版 |
| --- | --- | --- |
| 空闲内存 | 约 10 MB RSS | 约 2 MB RSS |
| CPU 占用 | 约 0% | 约 0% |
| 常驻组件 | 菜单栏应用 | 后台守护进程 |
| 主要依赖 | AppKit、CoreGraphics 等 | CoreGraphics、CoreFoundation、ApplicationServices |
| 安装包体积 | 约 54 KB | 约 50 KB |

两个版本都没有观察到长时间后台运行的内存增长。

相比常见菜单栏应用，ScrollShift 的目标是做到“足够小，小到不需要在意”。

## 已知限制

- Magic Mouse 和部分厂商驱动可能会产生连续滚动事件，当前版本可能无法正确识别
- 如果关闭系统“自然滚动”，建议同时关闭 ScrollShift
- 尚未做针对所有鼠标型号的设备级识别

## 后续计划

- 增加可选的 HID 设备识别
- 增加对 Magic Mouse 的更好支持
- 提供更完善的图标和安装体验
- 保持核心实现极简

## 开源协议

[Apache License 2.0](LICENSE)
