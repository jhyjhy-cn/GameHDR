# GameHDR

在 Windows 11 上运行名单中的游戏（默认仅 PUBG）时自动开启指定显示器的 HDR。切回桌面时保持开启，最后一个游戏退出后关闭。适合平时使用 SDR 的桌面环境。

## 使用

1. 使用 Windows 11 24H2 或更新版本、支持 HDR 的显示器和驱动。下载 [Release](https://github.com/jhyjhy-cn/GameHDR/releases/latest) 中的 GameHDR.exe，放入可写目录，或按下文自行编译。
2. 默认匹配 P2710V。如需自定义，请将 [GameHDR.example.ini](GameHDR.example.ini) 复制到程序旁并改名为 `GameHDR.ini`，填写 Windows 报告的显示器友好名称，修改后重启程序。若有多台同名显示器，只操作首个匹配项。
3. 双击运行。没有窗口和托盘图标。需要登录自启时，按 Win+R 输入 `shell:startup`，在该目录创建指向程序的快捷方式。

```ini
[Display]
Name=P2710V

[Games]
TslGame.exe=1
```

**注意**　没有目标游戏时程序会关闭指定屏幕的 HDR，包括手动开启的 HDR。切换时可能短暂黑屏。此工具只控制系统 HDR，不保证游戏有原生 HDR 画面。

## 游戏名单

- 在 `[Games]` 下每行填写一个进程文件名和开关，例如 `TslGame.exe=1`。使用任务管理器“详细信息”中的完整文件名，不含路径，忽略大小写。同名进程都会匹配。程序不注入游戏。
- 1 表示启用，0 表示禁用。没有配置文件、缺少该节或该节为空时，仅匹配 PUBG。要禁用全部，请保留 `TslGame.exe=0` 并禁用其他条目。此时程序仍会关闭 HDR。
- 保存后下一次扫描生效，通常最多等 15 秒。显示器名称仍需重启生效。含中文的配置请保存为带 BOM 的 UTF-16 LE。
- 开关值不合法或名单过长（缓冲区为 4096 个宽字符）时，程序报告 Error=13，暂停切换并自动重试。旧版不读取游戏名单，升级时请使用包含此功能的版本或自行编译。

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

测试时先确认空闲为 SDR，启动名单外的游戏确认仍为 SDR，再临时添加第二个游戏并启动两个目标游戏。切到桌面、退出第一个游戏后均应保持 HDR，退出第二个后应恢复 SDR。请同时检查其他显示器未发生变化。

[MIT License](LICENSE)
