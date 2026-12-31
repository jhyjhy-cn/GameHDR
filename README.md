# GameHDR

在 Windows 11 上运行 PUBG、原神或 QQ 飞车时自动开启指定显示器的 HDR。切回桌面时保持开启，最后一个游戏退出后关闭。适合平时使用 SDR 的桌面环境。

## 使用

1. 使用 Windows 11 24H2 或更新版本、支持 HDR 的显示器和驱动。下载 [Release](https://github.com/jhyjhy-cn/GameHDR/releases/latest) 中的 GameHDR.exe，放入可写目录，或按下文自行编译。
2. 默认匹配 P2710V。其他型号请在程序旁创建 `GameHDR.ini`，填写 Windows 报告的显示器友好名称，修改后重启程序。若有多台同名显示器，只操作首个匹配项。
3. 双击运行。没有窗口和托盘图标。需要登录自启时，按 Win+R 输入 `shell:startup`，在该目录创建指向程序的快捷方式。

```ini
[Display]
Name=P2710V
```

**注意**　没有目标游戏时程序会关闭指定屏幕的 HDR，包括手动开启的 HDR。切换时可能短暂黑屏。此工具只控制系统 HDR，不保证游戏有原生 HDR 画面。

| 游戏 | 进程 |
| --- | --- |
| PUBG | TslGame.exe |
| 原神国服 | YuanShen.exe |
| QQ 飞车 | QQ飞车 目录下 Releasephysx27 或 Releasephysx27_64 中的 GameApp.exe |

QQ 飞车进程路径无法读取时可能按进程名匹配。工具仅查询进程和显示配置，不注入游戏。其他游戏需修改源码的 game 函数并重新编译。

## 状态与退出

- 在程序目录执行 `./GameHDR.exe status | Out-String` 可用 PowerShell 查看实时状态。旁边的 `status.txt` 在状态变化时更新。Playing、HDR 和 Active 分别表示游戏运行、系统 HDR 开关和实际 HDR 模式。Error=1168 时请检查显示器名称和连接。
- 退出所有游戏后，在任务管理器结束 GameHDR.exe，再移除启动快捷方式即可停用。强制结束程序会保留当时的 HDR 状态。
- 使用前台窗口事件和进程退出通知。后台启动可能等待最多约 15 秒补查。切换后、部分错误或退出通知不可用时，每 2 秒复查。
- 初始化结束后请求 Windows 修剪一次工作集，后续按需调页，不重复修剪。工作集会随使用增加，不能视作固定内存上限。可用任务管理器或 PowerShell 分别查看工作集与私有提交量。

## 编译与验证

安装 MSVC x64 工具和 Windows SDK 10.0.26100.0。在 Visual Studio 的 x64 Developer PowerShell 中执行以下命令。先停止同目录的旧进程，避免覆盖运行中的文件。

```powershell
cl.exe -nologo -utf-8 -W4 -O1 -MT -DUNICODE -D_UNICODE GameHDR.cpp user32.lib -Fe:GameHDR.exe -link -subsystem:windows
```

测试时先确认空闲为 SDR，再启动两个目标游戏。切到桌面、退出第一个游戏后均应保持 HDR，退出第二个后应恢复 SDR。请同时检查其他显示器未发生变化。

[MIT License](LICENSE)
