# LVGL 翻译应用项目

基于 LVGL 图形库和腾讯云机器翻译 API 的嵌入式翻译应用，支持在 Linux 帧缓冲设备上运行。

## 📋 项目简介

本项目是一个基于 LVGL 图形界面库开发的翻译应用，通过腾讯云机器翻译 API 实现多语言翻译功能。应用运行在 Linux 帧缓冲设备上，提供友好的图形用户界面。

## 🛠️ 技术栈

- **图形界面**: LVGL (Light and Versatile Graphics Library)
- **翻译服务**: 腾讯云机器翻译 API (TextTranslate)
- **开发语言**: C/C++
- **平台**: Linux 帧缓冲设备 (/dev/fb0)
- **网络请求**: libcurl
- **加密算法**: OpenSSL (HMAC-SHA256, SHA256)

## ✨ 功能特性

- 🎨 现代化的 LVGL 图形用户界面
- 🌍 支持多语言翻译（基于腾讯云机器翻译）
- 📝 文本输入和翻译结果显示
- 🔄 实时翻译功能
- 💾 翻译历史记录（可选）
- 🎯 简洁直观的用户体验

## 📅 六天开发计划

### 第一天：项目环境搭建和基础框架
- [x] 配置 LVGL 开发环境
- [x] 配置腾讯云 API 调用环境（参考 `usrCode/Json/sample.c`）
- [x] 搭建项目基础框架
- [x] 配置编译环境和依赖库（libcurl, OpenSSL）
- [x] 测试帧缓冲设备显示

**交付物**: 可编译运行的基础项目框架

### 第二天：腾讯云 API 集成
- [x] 封装腾讯云 API 签名 v3 功能（基于 `usrCode/Json/sample.c`）
- [x] 实现机器翻译 API 调用模块
- [x] 实现 JSON 解析功能（解析翻译结果）
- [x] 添加错误处理和日志记录
- [x] 单元测试 API 调用功能

**交付物**: 可独立调用的翻译 API 模块

### 第三天：LVGL 界面设计 - 基础布局
- [x] 设计主界面布局（输入框、输出框、按钮）
- [x] 实现文本输入组件
- [x] 实现翻译结果显示组件
- [x] 实现语言选择下拉菜单
- [x] 实现翻译按钮和清除按钮
- [x] 添加界面样式和主题

**交付物**: 完整的 UI 界面布局

### 第四天：界面与 API 集成
- [x] 连接 UI 组件与翻译 API
- [x] 实现翻译按钮点击事件处理
- [x] 实现输入文本获取和结果显示
- [x] 添加加载动画（翻译进行中）
- [x] 实现错误提示界面
- [x] 优化用户体验（防抖、输入验证）

**交付物**: 可完整工作的翻译应用

### 第五天：功能优化和增强
- [x] 添加翻译历史记录功能
- [x] 实现复制翻译结果功能
- [x] 优化界面响应速度
- [x] 添加常用语言快捷选择
- [x] 实现界面主题切换（可选）
- [x] 性能优化和内存管理

**交付物**: 功能完善的翻译应用

### 第六天：测试、文档和发布准备
- [ ] 全面功能测试
- [ ] 边界情况测试（网络错误、API 错误等）
- [ ] 性能测试和优化
- [ ] 编写用户使用文档
- [ ] 代码注释和清理
- [ ] 准备发布版本

**交付物**: 可发布的完整项目

## 🚀 快速开始

### 环境要求

- Linux 系统（支持帧缓冲设备）
- GCC 编译器
- Make 构建工具
- libcurl 开发库
- OpenSSL 开发库
- LVGL 库（已包含在项目中）

### 安装依赖

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y build-essential libcurl4-openssl-dev libssl-dev
```

#### CentOS/RHEL
```bash
sudo yum install -y gcc make curl-devel openssl-devel
```

### 配置腾讯云 API

1. 获取腾讯云 API 密钥：
   - 访问 [腾讯云控制台](https://console.cloud.tencent.com/cam/capi)
   - 创建 API 密钥，获取 `SecretId` 和 `SecretKey`

2. 设置环境变量：
```bash
export TENCENTCLOUD_SECRET_ID="your_secret_id"
export TENCENTCLOUD_SECRET_KEY="your_secret_key"
```

3. 或者创建 `.env` 文件（需要代码支持）：
```bash
TENCENTCLOUD_SECRET_ID=your_secret_id
TENCENTCLOUD_SECRET_KEY=your_secret_key
```

### 编译项目

```bash
# 克隆项目（如果使用 git）
git clone <repository-url>
cd lv_port_linux_frame_buffer-master

# 初始化子模块
git submodule update --init --recursive

# 编译项目
make
```

### 运行应用

```bash
# 确保已设置腾讯云 API 密钥环境变量
export TENCENTCLOUD_SECRET_ID="your_secret_id"
export TENCENTCLOUD_SECRET_KEY="your_secret_key"

# 运行应用
sudo ./main  # 可能需要 root 权限访问 /dev/fb0
```

## 📁 项目结构

```
lv_port_linux_frame_buffer-master/
├── main.c                 # 主程序入口
├── Makefile              # 编译配置
├── lv_conf.h            # LVGL 配置文件
├── lv_drv_conf.h        # LVGL 驱动配置文件
├── lvgl/                # LVGL 库源码
├── lv_drivers/          # LVGL 驱动（帧缓冲、输入设备）
├── usrCode/             # 用户代码目录
│   └── Json/
│       └── sample.c     # 腾讯云 API 调用示例
├── usrLib/              # 用户库目录
└── README.md            # 项目说明文档
```

## 🔧 配置说明

### LVGL 配置

编辑 `lv_conf.h` 文件可以配置 LVGL 的各项参数：
- 显示缓冲区大小
- 内存池大小
- 功能模块开关
- 主题配置

### 帧缓冲设备配置

默认使用 `/dev/fb0`，分辨率 800x480。如需修改，请编辑 `main.c` 中的显示驱动配置。

### 腾讯云 API 配置

API 调用相关配置在 `usrCode/Json/sample.c` 中：
- 服务地址: `tmt.tencentcloudapi.com`
- API 版本: `2018-03-21`
- 接口名称: `TextTranslate`

## 📖 API 使用示例

参考 `usrCode/Json/sample.c` 中的实现，该文件展示了：
- 腾讯云 API 签名 v3 的完整实现
- HMAC-SHA256 签名算法
- HTTP POST 请求发送
- JSON 响应处理

### 关键函数说明

- `sha256_hex()`: SHA256 哈希计算
- `hmac_sha256()`: HMAC-SHA256 签名计算
- `get_utc_date()`: UTC 日期格式化
- `write_callback()`: HTTP 响应回调处理

## 🐛 常见问题

### 1. 无法访问帧缓冲设备
**问题**: 提示无法打开 `/dev/fb0`
**解决**: 使用 `sudo` 运行程序，或添加用户到 `video` 组：
```bash
sudo usermod -a -G video $USER
```

### 2. 编译错误：找不到 curl/openssl
**问题**: 缺少开发库
**解决**: 安装对应的开发包（见"安装依赖"部分）

### 3. API 调用失败
**问题**: 返回认证错误
**解决**: 
- 检查环境变量是否正确设置
- 确认 SecretId 和 SecretKey 有效
- 检查网络连接

### 4. 显示异常
**问题**: 界面显示不正常
**解决**: 
- 检查帧缓冲设备分辨率配置
- 确认 LVGL 缓冲区大小设置合理
- 查看 `lv_conf.h` 中的配置

## 📝 开发注意事项

1. **API 密钥安全**: 不要将密钥硬编码在代码中，使用环境变量或配置文件
2. **内存管理**: LVGL 使用静态内存分配，注意缓冲区大小设置
3. **网络请求**: 添加超时和重试机制，处理网络异常情况
4. **错误处理**: 完善错误处理逻辑，提供友好的错误提示
5. **性能优化**: 注意翻译请求的频率，避免频繁调用 API

## 📄 许可证

请查看项目根目录下的 LICENSE 文件。

## 🔗 相关链接

- [LVGL 官方文档](https://docs.lvgl.io/)
- [腾讯云机器翻译 API 文档](https://cloud.tencent.com/document/product/551)
- [腾讯云 API 签名 v3 文档](https://cloud.tencent.com/document/product/213/30654)
- [Linux 帧缓冲设备文档](https://www.kernel.org/doc/html/latest/fb/)

## 👥 贡献

欢迎提交 Issue 和 Pull Request！

## 📧 联系方式

如有问题或建议，请通过 Issue 反馈。

---

**开发状态**: 🚧 开发中

**最后更新**: 2024年
