# B站直播间工具 bilibili_tool

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/compiler_support#cpp20)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: Linux](https://img.shields.io/badge/Platform-Linux-lightgrey.svg)](https://www.linux.org/)

一个功能强大的B站直播间管理工具，支持状态监控、弹幕发送、自动问候和录播功能。

如果想要Windows版本的可以去这里：[BAIYUmr_allday_send_tool_v1](https://github.com/BAIYUmeteor/BAIYUmr_allday_send_tool_v1)

## 📖 功能特性

### 🎯 核心功能

- **实时状态监控** - 后台线程监控直播间开播/下播状态变化
- **弹幕发送** - 支持向直播间发送弹幕
- **自动问候** - 主播开播时自动发送问候语
- **录制直播** - 支持自动录制直播间视频（FLV/TS格式）
- **用户凭证管理** - 支持保存和加载B站登录凭证

### 🚀 高级特性

- **后台监控** - 监控在独立线程运行，不影响主界面操作
- **自动录播** - 检测到开播自动开始录制
- **多画质支持** - 支持标清、高清、超清、蓝光、原画等多种画质
- **进度显示** - 实时显示录制进度和状态
- **安全存储** - 用户凭证加密存储在本地文件

## 📦 依赖要求

### 系统要求
- **操作系统**: Linux (Ubuntu 20.04+, Debian 10+, CentOS 8+)
- **编译器**: GCC 10+ 或 Clang 12+
- **CMake**: 3.10+
- **C++标准**: C++20

### 依赖库

#### 必需依赖

- **libcurl** - HTTP请求库
  ```bash
  # Ubuntu/Debian
  sudo apt-get install libcurl4-openssl-dev
  
  # CentOS/RHEL
  sudo yum install libcurl-devel
  ```

- **FFmpeg** - 音视频处理库
  ```bash
  # Ubuntu/Debian
  sudo apt-get install ffmpeg libavformat-dev libavcodec-dev libavutil-dev libswresample-dev libswscale-dev
  
  # CentOS/RHEL
  sudo yum install ffmpeg-devel
  ```

- **nlohmann-json** - JSON解析库
  ```bash
  # nlohmann-json (header-only)
  sudo apt-get install nlohmann-json3-dev          
  ```

- **pkg-config** - 构建配置工具
  ```bash
  sudo apt-get install pkg-config  # Ubuntu/Debian
  sudo yum install pkgconfig        # CentOS/RHEL
  ```

## 🛠️ 编译安装

### 从源码编译

1. **克隆仓库**
   ```bash
   git clone https://github.com/yourusername/bilibili_tool.git
   cd bilibili_tool
   ```

2. **创建构建目录**
   ```bash
   mkdir build && cd build
   ```

3. **配置项目**
   ```bash
   cmake ..
   ```

4. **编译**
   ```bash
   # 使用全部CPU核心加速编译
   make -j$(nproc)
   ```

5. **运行程序**
   ```bash
   ./bilibili_tool
   ```

### 使用 vcpkg (推荐)

如果安装了 vcpkg，可以自动管理依赖：

```bash
# 在项目根目录执行
vcpkg install
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg-root]/scripts/buildsystems/vcpkg.cmake
make -j$(nproc)
```

## 🎮 使用指南

### 初次运行

1. **启动程序**
   ```bash
   ./bilibili_tool
   ```

2. **输入直播间ID**
   程序启动后会提示输入直播间房间号，例如：`3907588`

3. **设置账号凭证**（可选但推荐）
   - 选择菜单选项 `3. 设置账号凭证`
   - 按提示登录B站网页版并获取Cookie
   - 输入以下值：
     - `SESSDATA` - 登录凭证
     - `bili_jct` - CSRF令牌
     - `buvid3` - 设备标识
     - `DedeUserID` - 用户ID

### 主菜单功能

```
=== B站直播间工具 ===
当前房间: 3907588 | 状态: 直播中
----------------------------------------
1. 刷新直播间状态
2. 发送弹幕
3. 设置账号凭证
4. 更换房间号
5. 启动/停止后台监控
6. 录播设置
7. 调试模式设置
8. 退出程序
----------------------------------------
请选择操作 (1-8):
```

#### 功能说明

- **1. 刷新直播间状态** - 立即获取并显示当前直播间信息
- **2. 发送弹幕** - 向直播间发送弹幕（需要先登录）
- **3. 设置账号凭证** - 配置B站账号Cookie用于登录
- **4. 更换房间号** - 切换到其他直播间
- **5. 启动/停止后台监控** - **核心功能** - 在后台监控直播间状态变化
- **6. 录播设置** - 配置录制参数并开始/停止录制
- **7. 调试模式设置** - 开启/关闭调试日志输出
- **8. 退出程序** - 保存配置并退出

### 后台监控模式（选项5）

这是最核心的功能，可以在后台监控直播间：

1. **启动监控**
   - 选择 `5` 启动后台监控
   - 监控在独立线程运行，**不会阻塞主界面**
   - 期间可以继续使用其他功能

2. **监控功能**
   - 自动检测开播/下播状态变化
   - 开播时自动发送问候语（需开启自动问候）
   - 开播时自动开始录播（需开启自动录播）
   - 下播时自动停止录播

3. **查看状态**
   - 选择 `1` 刷新状态，会显示当前监控状态
   - 或选择 `5` 停止监控，会显示状态摘要

### 录播功能（选项6）

1. **进入录播设置菜单**
   ```
   === 当前录播设置 ===
   当前录播状态: 未录制
   录播时间限制(单位: s, 0表示没有限制): 0
   录播视频大小限制(单位: MB, 0表示没有限制): 0
   当前可用的录播画质: FHD HD SD
   当前默认录播画质: ORIGINAL
   
   === 可选操作 ===
   1. 开始录制
   2. 设置录播时间限制
   3. 设置录播大小限制
   4. 选择默认录播画质
   5. 退出录播设置
   ```

2. **配置录制参数**
   - **时间限制** - 设置录制时长（秒），0为无限制
   - **大小限制** - 设置文件大小（MB），0为无限制
   - **画质选择** - 0-4对应：标清、高清、超清、蓝光、原画

3. **开始录制**
   - 选择 `1` 开始录制
   - 文件会自动保存到 `recordings/` 目录
   - 文件名格式：`主播名_直播标题_年月日_时分秒.ts`

4. **停止录制**
   - 再次选择 `1` 停止录制（如果正在录制）

## 📁 文件结构
```
bilibili_tool/
├── CMakeLists.txt
├── config/
│   ├── app_config.json
│   └── user_credentials.json
├── CONTRIBUTE.md
├── include/
│   ├── BilibiliBasic.h        # B站基础类型定义
│   ├── BilibiliClient.h       # B站API客户端
│   ├── BilibiliToolApp.h      # 主应用程序
│   ├── Config.h               # 配置管理
│   ├── Logger.h               # 日志系统
│   ├── Network.h              # 网络请求封装
│   └── Recorder.h             # 录播功能
├── inl/                       # 内联实现
│   ├── Config.inl             # Config内联函数
│   ├── Logger.inl             # Logger内联函数
│   └── Network.inl            # Network内联函数
├── README.md                  # 该文档
├── recordings/                # 录播视频文件夹
└── src/                       # 实现文件
    ├── BilibiliBasic.cpp      # 基础类型实现
    ├── BilibiliClient.cpp     # API客户端实现
    ├── BilibiliToolApp.cpp    # 主应用实现
    ├── Config.cpp             # 配置实现
    ├── Network.cpp            # 网络实现
    └── Recorder.cpp           # 录播实现
```

## ⚙️ 配置文件

工具会自动创建和读取配置文件：

### `config/user_credentials.json`
存储用户登录凭证（Cookie信息），格式如下：
```json
{
  "sessdata": "your_sessdata_here",
  "bili_jct": "your_bili_jct_here",
  "buvid3": "your_buvid3_here",
  "uid": 12345678
}
```

### `bilibili_tool_config.json`
存储应用配置：
```json
{
  "greeting_msg": "主播开播啦！",
  "auto_greeting": true,
  "recording_enabled": false,
  "debug_mode": false,
  "ffmpeg_path": "ffmpeg",
  "save_path": "./recordings"
}
```

## 🐛 故障排除

### 编译错误

**问题**: `CMake Error: Could not find CURL`
**解决**: 安装libcurl开发包
```bash
sudo apt-get install libcurl4-openssl-dev  # Ubuntu/Debian
sudo yum install libcurl-devel              # CentOS/RHEL
```

**问题**: `fatal error: libavformat/avformat.h: No such file`
**解决**: 安装FFmpeg开发包
```bash
sudo apt-get install libavformat-dev libavcodec-dev libavutil-dev
```

### 运行时错误

**问题**: `Failed to get live room info: API returned error`
**解决**:
1. 检查网络连接
2. 确认房间号正确
3. 验证B站API是否可访问

**问题**: 发送弹幕失败
**解决**:
1. 确认已设置账号凭证（选项3）
2. 检查SESSDATA是否过期（有效期通常几个月）
3. 验证bili_jct是否正确

### 功能限制

1. **人气值不准确** - B站API返回的人气值是综合数据，不是真实观众数
2. **无法获取真实人数** - B站不公开真实在线人数
3. **Cookie有效期** - SESSDATA过期后需要重新获取
4. **API限流** - 频繁请求可能触发B站限流机制

## 🔧 高级配置

### 自定义问候语

编辑 `config/app_config.json`(第一次运行了程序才会有)：
```json
{
  "greeting_msg": "主播你来啦！我是你的铁粉！"
}
```

### 自动录播配置
```json
{
  "recording_enabled": true,
  "save_path": "/path/to/your/recordings"
}
```

### Debug调试模式

在程序运行时选择选项 `7. 调试模式设置` 开启Debug模式，会显示：
- API请求和响应详情
- JSON解析过程
- FFmpeg详细日志
- 内部状态变化

## 📝 日志文件

程序运行日志默认输出到控制台。重要操作（如录制开始/结束）会显示 `[INFO]` 标签，错误会显示 `[ERROR]` 标签。

## 🤝 贡献指南

欢迎贡献代码、报告Bug或提出功能建议！请查看 [CONTRIBUTE.md](CONTRIBUTE.md) 了解详细流程。

## 📄 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 🙏 致谢

- [FFmpeg](https://ffmpeg.org/) - 强大的音视频处理框架
- [curl](https://curl.se/) - 可靠的HTTP客户端库
- [nlohmann/json](https://github.com/nlohmann/json) - 简洁的JSON处理库
- Bilibili开放平台 - 提供了丰富的API接口

## 📞 联系方式

如有问题或建议，欢迎通过以下方式联系：

- GitHub Issues: 提交Issue
- Email: npuzhongpeilin@gmail.com

---

⭐ 如果喜欢这个项目，请给个Star！
💻 欢迎Fork并提交Pull Request！