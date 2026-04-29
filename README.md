## InkFlow（墨迹清单）v1.0 预发布

InkFlow 是一个基于 Qt 6 Widgets + C++17 + SQLite 的 Windows 桌面清单应用，当前主分支目标为 v1.0 发布就绪。

### 主要能力（v0.9 基线）

- 任务新增、编辑、删除、完成状态切换
- 撤销/重做（`QUndoStack`）
- SQLite 持久化与排序/筛选
- 侧边栏、折页编辑、粒子与过渡动画
- 托盘、提醒、导入导出、专注计时与同步快照

### v1.0 发布目标

- Windows 安装包（含静默安装/卸载）
- 自动更新最小闭环（检查、下载、校验、提示）
- 崩溃采集（minidump）与日志落盘
- 发布验收清单（安装、升级、回滚、崩溃验证）

### 构建（开发者）

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="E:/Qt/6.11.0/msvc2022_64"
cmake --build build --config Release
```

> 如果你使用 MinGW 或不同 Qt 安装路径，请改为自己的 Kit 与 `CMAKE_PREFIX_PATH`。

### 打包（v1.0 流程）

1. 先生成 Release 可执行文件
2. 运行 `scripts/package_release.ps1` 收集运行时并产出发布目录
3. 使用 Inno Setup（可选）生成安装包

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\package_release.ps1 -BuildDir .\build -Config Release
```

### 自动更新元数据

应用默认读取 `updates/update.json` 作为版本元数据（可改为你的服务器 URL）。示例字段：

```json
{
  "version": "1.0.0",
  "url": "https://example.com/InkFlow-1.0.0.zip",
  "sha256": "HEX_SHA256",
  "notes": "Release notes"
}
```

### 崩溃与日志位置

- 数据库：`%AppData%/InkFlow/inkflow.db`
- 应用日志：`%AppData%/InkFlow/logs/`
- 崩溃 dump：`%AppData%/InkFlow/logs/crash/`

### 升级与回滚建议

- 升级前备份 `%AppData%/InkFlow`
- 覆盖安装后先验证数据库可读、任务可编辑
- 若更新失败，使用上一个安装包重新安装并恢复备份数据

