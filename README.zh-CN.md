<picture><source media="(prefers-color-scheme: dark) and (max-width: 600px)" srcset="assets/banner-dark-640.png"><source media="(prefers-color-scheme: light) and (max-width: 600px)" srcset="assets/banner-light-640.png"><source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark-1280.png"><img alt="OneSay ESP32 SDK：面向ESP-IDF固件的实时语音" src="assets/banner-light-1280.png" width="100%"></picture>

# OneSay ESP32 SDK

为ESP-IDF固件接入OneSay语音能力：基于WebSocket的语音任务、RTC实时音频，以及由设备发起的AI Agent语音对话。

**预览版** · ESP-IDF 6.0.2 · ESP32-S3 · 接口协议 5 · [English](README.md) | [简体中文](README.zh-CN.md)

> 预览期间API可能变化。

**仅限乐鑫芯片。** OneSay自身源码采用Apache-2.0许可证。构建时ESP-IDF会获取乐鑫组件（包含`esp_peer`等闭源二进制文件），这些组件受乐鑫条款约束，仅限用于乐鑫产品。详见[许可证](#许可证)。

## 功能

| 能力 | 说明 |
| --- | --- |
| 语音任务 | 基于TLS WebSocket的任务客户端，提供有序事件、确认、重连重放和明确的溢出处理 |
| RTC音频 | 加入房间，通过采集回调发布16 kHz单声道PCM，并通过渲染回调接收解码音频（8、12、16、24或48 kHz，单声道或双声道） |
| RTC数据、流与RPC | 基于加入令牌权限的房间数据包、数据流接收与RPC本地配置 |
| AI Agent | 在所有者的长期委托下由设备发起Agent通话，使开发板成为Agent的麦克风与扬声器 |
| 中枢API | 接口协议5客户端，用于设备激活兑换、短期Token兑换与设备能力上报 |

通过`CONFIG_ONESAY_RTC_ENABLED`启用RTC。公开头文件仅暴露OneSay自有类型。

## 固件侧需要提供的内容

本SDK是协议与连接组件，不包含I2S、GPIO、DMA、编解码器、NVS或Wi-Fi驱动。固件侧需要自行提供：

- **音频采集与播放**，包括硬件回声消除（AEC）与增益调节。
- **凭据安全存储**，用于保存兑换后的设备密钥。
- **Wi-Fi联网与可信UTC时间**（SNTP），在建立连接前就绪。

## 环境要求

- **严格要求ESP-IDF v6.0.2。** 请按乐鑫[v6.0.2快速入门](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.0.2/esp32s3/get-started/index.html)安装。构建时会拒绝其他版本，且不支持链接时优化（LTO）。文档中的每条`python`和`idf.py`命令均需在已激活ESP-IDF环境的终端中运行（`. $IDF_PATH/export.sh`，Windows下运行`export.ps1`或`export.bat`）。
- **`idf-component-manager==3.1.2`。** 在运行`idf.py set-target`前执行：`python -m pip install idf-component-manager==3.1.2`。
- **带PSRAM的ESP32-S3**（用于RTC；已声明ESP32-P4目标）。
- **强制TLS证书校验。** 中枢API和WebSocket连接需要ESP-IDF证书包（`esp_crt_bundle_attach`）或固定服务器证书，RTC同样使用证书包校验。请在`sdkconfig.defaults`中加入以下两行：

  ```text
  CONFIG_MBEDTLS_HAVE_TIME=y
  CONFIG_MBEDTLS_HAVE_TIME_DATE=y
  ```

  证书校验无法关闭（开启`CONFIG_ESP_TLS_INSECURE`或`CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY`会导致构建失败）。修改`sdkconfig.defaults`后，请执行`idf.py fullclean`或删除`sdkconfig`以重新生成配置。
- **OneSay账号和项目。** 默认使用内置生产环境地址（`ONESAY_ENVIRONMENT_PRODUCTION`，Kconfig默认选中`CONFIG_ONESAY_REGION_PRIMARY`），无需配置URL。如需编译`cell2`区域端点（`https://api.onesay.cloud/v1`与`wss://realtime.onesay.cloud/v1`，来自`onesay_esp32_regions.h`，不会将未选中区域主机编入固件），请在运行`idf.py set-target`前在`sdkconfig.defaults`或menuconfig的`OneSay -> OneSay Production region`中启用`CONFIG_ONESAY_REGION_CELL2=y`。如需连接自定义地址，请在运行`idf.py set-target`前于`sdkconfig.defaults`中设置`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`（`https://...`）和`CONFIG_ONESAY_CUSTOM_REALTIME_URL`（`wss://...`），并选择`ONESAY_ENVIRONMENT_CUSTOM`。

## 安装

将本组件克隆到ESP-IDF项目的`components/onesay`目录（依赖项由ESP-IDF组件管理器在构建时自动解析）：

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git components/onesay
```

本SDK通过GitHub分发，未发布至ESP Component Registry。

## 快速入门

`examples/`下的每个目录均为独立工程模板。复制示例到新目录、放入`components/onesay`，即可按生产环境构建：

```bash
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
cd onesay-esp32-sdk
cp -r examples/voice_button ~/my_voice
git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_voice/components/onesay
cd ~/my_voice
python -m pip install idf-component-manager==3.1.2
idf.py set-target esp32s3
idf.py build
```

如需连接其他地域节点，请在运行`idf.py set-target`之前将节点地址追加至`sdkconfig.defaults`：

```bash
cat >> sdkconfig.defaults <<'EOF'
CONFIG_ONESAY_CUSTOM_CONTROL_API_URL="<中枢API地址>"
CONFIG_ONESAY_CUSTOM_REALTIME_URL="<Realtime地址>"
EOF
```

ESP32-S3-BOX-3上的完整AI Agent语音通话步骤请阅读[快速入门](docs/QUICKSTART.zh-CN.md)。

核心调用：

| 目标 | 函数 |
| --- | --- |
| 打开音频前上报设备能力 | `onesay_esp32_control_publish_capabilities` |
| 在语音任务中写入PCM音频 | `onesay_client_write_audio`、`onesay_client_dispatch` |
| 发起并接入设备发起的AI Agent通话 | `onesay_esp32_device_agent_call_start`、`onesay_esp32_device_agent_call_connect_audio` |
| 准备并连接通用RTC音频会话 | `onesay_esp32_rtc_prepare`、`onesay_esp32_rtc_connect_audio` |
| 接收Agent语音 | 入会后自动完成；LiveKit按加入令牌权限订阅音轨，并将解码PCM送入渲染回调 |

## 示例

| 示例 | 说明 |
| --- | --- |
| [`examples/voice_button`](examples/voice_button) | 独立语音任务（听写）模板 |
| [`examples/rtc_smoke`](examples/rtc_smoke) | 端到端语音任务与RTC音频会话检查 |
| [`examples/agent_call`](examples/agent_call) | 与板级硬件解耦的AI Agent设备端通话示例 |
| [`examples/box3_agent_call`](examples/box3_agent_call) | ESP32-S3-BOX-3参考示例：在`agent_call`基础上集成编解码器、AEC、Wi-Fi、SNTP与NVS |

## 文档

- [快速入门：在ESP32-S3-BOX-3上与AI Agent对话](docs/QUICKSTART.zh-CN.md)
- [组件参考（英文）](docs/COMPONENT.md)
- [OneSay开发者文档与API参考](https://developers.onesay.com/zh-CN/)
- [更新日志](CHANGELOG.zh-CN.md)

## 安全

请假定固件二进制、符号、协议及所有连接材料均可被观察和复现。SDK内的检查不授予任何权限，所有鉴权、用户同意、委托与额度检查均由OneSay服务端统一执行。

切勿在固件中硬编码平台或服务商密钥，也不要在日志中输出真实凭据。

报告安全漏洞请见[SECURITY.zh-CN.md](SECURITY.zh-CN.md)。

## 参与贡献

请见[CONTRIBUTING.zh-CN.md](CONTRIBUTING.zh-CN.md)。

## 联系方式

- SDK咨询：`sdk@onesay.com`
- 安全报告：`security@onesay.com`（见[SECURITY.zh-CN.md](SECURITY.zh-CN.md)）

## 许可证

OneSay自身源代码采用Apache License 2.0，详见[LICENSE](LICENSE)与[NOTICE](NOTICE)。

第三方软件保留各自许可证并列于[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)，包括LiveKit ESP32 SDK和乐鑫组件。承载RTC ICE/SRTP路径的`esp_peer`为乐鑫闭源二进制文件，条款限定仅可用于乐鑫产品。
