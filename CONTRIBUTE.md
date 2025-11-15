# 贡献指南 CONTRIBUTING

非常感谢您对 bilibili_tool 项目的关注！我们欢迎各种形式的贡献，包括代码、文档、Bug报告和功能建议。

## 📋 贡献类型

### 🐛 报告Bug

如果发现Bug，请按照以下步骤提交Issue：

1. **搜索现有的Issue** - 确认该Bug未被报告过
2. **创建新Issue** - 使用 Bug Report 模板
3. **提供详细信息** - 包括：
   - 问题描述（清晰简洁）
   - 复现步骤
   - 预期行为 vs 实际行为
   - 系统信息（OS, 编译器版本）
   - 错误日志/截图
   - 相关配置文件（脱敏后）

### 💡 功能建议

有新功能想法？欢迎提出！

1. **先搜索** - 确认该功能未被提出过
2. **创建Feature Request Issue** - 使用适当的模板
3. **描述你的需求** - 包括：
   - 功能描述
   - 使用场景
   - 期望的API/界面设计
   - 参考实现（如果有）

### 🔧 代码贡献

#### 开发环境搭建

1. **Fork仓库** - 点击GitHub右上角的Fork按钮
2. **克隆到本地**
3. **创建功能分支**
   ```bash
   git checkout -b feature/your-feature-name
   # 或 bugfix/issue-number
   # 或 docs/your-doc-change
   ```

4. **安装依赖** - 参见 README.md 的依赖要求

5. **构建项目**

6. **测试你的改动**
   ```bash
   ./bilibili_tool  # 实际测试功能
   ```

#### 代码规范

##### 编码风格

- **C++标准**: C++20
- **缩进**: 4个空格（不使用Tab）
- **命名规范**:
  - 类/结构体: `PascalCase`
  - 函数/方法: `camelCase`
  - 变量: `snake_case`
  - 常量: `UPPER_SNAKE_CASE`
- **注释**: 使用Doxygen风格，中英文均可

示例：
```cpp
/// @brief 获取直播间信息
/// @param room_id 直播间ID
/// @return 直播间信息结构体
LiveRoomInfo getLiveRoomInfo(int room_id);
```

##### 代码组织

- **单文件单职责** - 每个文件只负责一个模块
- **最小化包含头文件** - 只在.h中包含必要头文件，其他在.cpp中
- **前向声明** - 尽可能使用前向声明减少依赖
- **RAII原则** - 资源自动管理

##### 错误处理

- **使用异常** - 对于运行时错误使用std::exception
- **错误码** - 对于可恢复错误使用ErrorCode枚举
- **日志记录** - 错误必须记录到日志系统

示例：
```cpp
try {
    auto info = client->getLiveRoomInfo(room_id);
} catch (const std::exception& e) {
    Logger::error("获取直播间信息失败: {}", e.what());
    throw;
}
```

##### 线程安全

- **原子变量** - 共享状态使用std::atomic
- **互斥锁** - 复杂数据使用std::mutex保护
- **避免死锁** - 按固定顺序获取锁
- **最小化锁范围** - 只锁必要的代码块

#### 提交信息规范

请遵循 [Conventional Commits](https://www.conventionalcommits.org/) 规范：

- `feat:` - 新功能
- `fix:` - Bug修复
- `docs:` - 文档更新
- `style:` - 代码格式/风格调整（不影响功能）
- `refactor:` - 代码重构（不修复Bug也不添加功能）
  
- `perf:` - 性能优化
- `test:` - 添加或修改测试
- `chore:` - 构建过程或辅助工具变动

示例：
```bash
git commit -m "feat: 添加后台监控功能
git commit -m "fix: 修复stop_requested状态未重置问题
git commit -m "docs: 更新README安装说明
```

#### Pull Request流程

1. **确保代码同步**
   ```bash
   git fetch upstream
   git checkout main
   git merge upstream/main
   git checkout your-feature-branch
   git rebase main  # 或 git merge main
   ```

2. **推送到你的Fork**
   ```bash
   git push origin feature/your-feature-name
   ```

3. **创建Pull Request**
   - 在GitHub上进入你的Fork
   - 点击 "Compare & pull request"
   - 填写PR模板：
     - **标题**: 简明扼要描述改动（50字符以内）
     - **描述**: 详细说明改动内容、原因和影响
     - **关联Issue**: 使用 `Fixes #123` 或 `Closes #456` 关联相关Issue
   - 提交PR

4. **PR审核**
   - 维护者会审核你的代码
   - 可能提出修改建议（changes requested）
   - 根据反馈修改代码并推送更新

5. **PR合并**
   - 审核通过后会被合并
   - 感谢你的贡献！🎉

### 📚 文档贡献

文档改进同样重要！包括：

- **README.md** - 使用指南、安装说明
- **API文档** - 函数、类、参数说明
- **示例代码** - 演示如何使用功能
- **FAQ** - 常见问题解答

#### 文档编写规范

- **清晰简洁** - 用简单语言描述复杂概念
- **代码示例** - 关键功能提供完整示例
- **中英双语** - 重要文档提供中英文版本
- **版本控制** - 更新日志记录改动

#### 示例：

```markdown
### 功能名称

**描述**: 这个功能用来做什么

**使用方法**:
```cpp
// 代码示例
auto result = recorder->recordSync(url, params);
```

**参数说明**:
- `url` - 直播间URL
- `params` - 录制参数

**返回值**:
- `ErrorCode::SUCCESS` - 成功
- 其他错误码 - 失败原因

**注意事项**:
- 确保输出目录存在且有写权限
```

### 🧪 测试贡献

虽然项目目前没有单元测试框架，但欢迎添加测试：

- **单元测试** - 为每个模块编写测试
- **集成测试** - 测试功能组合
- **性能测试** - 测试高负载情况
- **手动测试** - 提供测试用例和步骤

## 🔍 代码审查

所有贡献都会经过代码审查（Code Review）：

### 审查标准

1. **正确性** - 代码逻辑是否正确
2. **可读性** - 代码是否易于理解
3. **性能** - 是否存在明显性能问题
4. **安全性** - 是否有安全隐患
5. **一致性** - 是否符合项目规范
6. **测试** - 是否有相关测试

### 常见审查意见

- "请添加更详细的注释"
- "这个函数太长，建议拆分"
- "使用RAII管理资源"
- "添加错误处理"
- "变量命名不够清晰"
- "考虑线程安全问题"


## 🆘 需要帮助？

遇到困难？可以：

1. **查看FAQ** - 常见问题解答
2. **搜索Issue** - 可能已有解决方案
3. **创建Issue** - 详细描述问题
4. **加入讨论** - 在Discussions中提问

## 📄 贡献者协议

通过贡献代码，您同意：

1. 您的代码使用与项目相同的MIT许可证
2. 您有权贡献此代码（不侵犯他人版权）
3. 项目维护者可以修改您的贡献
4. 您不会就您的贡献向项目维护者追责

## 🙏 致谢

感谢所有贡献者！项目的发展离不开社区的支持!
## 📚 参考资源

- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/) - C++最佳实践
- [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html) - 编码风格参考
- [CMake Documentation](https://cmake.org/documentation/) - CMake文档
- [FFmpeg Documentation](https://www.ffmpeg.org/documentation.html) - FFmpeg文档
- [GitHub Docs](https://docs.github.com/) - GitHub使用指南

---

💝 **再次感谢你的贡献！** 每一份努力都让这个项目变得更好！