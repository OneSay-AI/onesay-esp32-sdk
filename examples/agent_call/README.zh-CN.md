# AI Agent通话示例

[English](README.md) | [简体中文](README.zh-CN.md)

完整字段说明请见[英文README](README.md)。

本ESP-IDF应用使ESP32设备成为AI Agent语音对话的麦克风和扬声器。设备在所有者创建的长期委托下自己发起Agent通话：把`device_agent_profile`设为`call`（即所在环境的实时AI Agent；BOX-3参考示例从NVS键`agent_prof`读取）后，示例调用`onesay_esp32_device_agent_call_start`（若房间准备中或遇到可重试5xx，按`retry_after_ms`或100 ms起始指数退避至最长5 s并加0–100 ms随机抖动，最多9次）并通过`onesay_esp32_device_agent_call_connect_audio`加入房间，发送回声消除后的麦克风音频并播放Agent语音。需要所属环境已开启设备发起通话能力。

未设置`device_agent_profile`时，示例使用`onesay_esp32_rtc_prepare`与`onesay_esp32_rtc_connect_audio`建立通用RTC音频连接，并按加入令牌权限发布麦克风。

本应用不包含GPIO、I2S、编解码器、BSP、回声消除、Wi-Fi或NVS代码。

## 配置

实现`onesay_agent_call_configure`：

- **必须具备回声消除：** 仅当采集路径输出经回声消除的PCM时将`capture.echo_cancelled`设为`true`，否则示例与SDK会在联网前拒绝启动（`ONESAY_ERR_AUDIO_CAPTURE`）。
- **房间仅含该设备与Agent：** 设备会播放房间内的所有音轨，需设置`room_device_and_agent_only`为`true`。
- **设备自身不授予任何权限：** 长期委托由设备所有者通过用户同意创建与撤销。

## 通话与重连

示例不设通话时长上限：通话持续至Agent结束、服务端关闭通话、额度用完或用户按键挂断；`agent_idle_end_ms`默认`0`（关闭）。LiveKit重连期间（`RECONNECTING`），通话会等待并在重连后继续，不额外请求中枢API；重连期间按键仍可挂断，空闲计时暂停。当LiveKit报告终止失败（如`"Participant Removed"`或`"Room Closed"`）时，摘要以`ended`与`failure_reason`记录，并通过`onesay_esp32_device_agent_call_read`补充`call_state`与`end_reason`。

## 构建

示例为独立工程模板：复制到新目录并将SDK放入`components/onesay`，在已激活ESP-IDF 6.0.2环境的终端中运行：

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_app ] || cp -r onesay-esp32-sdk/examples/agent_call ~/my_app
[ -d ~/my_app/components/onesay ] || git clone --branch v0.1.12 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_app/components/onesay
cd ~/my_app
python -m pip install idf-component-manager==3.1.2
idf.py set-target esp32s3
idf.py build
```

该命令安装`idf-component-manager` 3.1.2并默认按生产环境构建（配置中选择`ONESAY_ENVIRONMENT_PRODUCTION`使用SDK内置地址）。如需连接其他地域节点，请在运行`idf.py set-target`前于`sdkconfig.defaults`中追加`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`和`CONFIG_ONESAY_CUSTOM_REALTIME_URL`，并选择`ONESAY_ENVIRONMENT_CUSTOM`。

**RTC需要PSRAM。** 本示例自带`partitions.csv`（1.9 MiB factory应用分区）；集成Opus与回声消除的板级固件体积会超过ESP-IDF默认的1500 KiB单应用分区表，请保留足够大的应用分区并在板级默认配置中启用PSRAM。

## 运行

```bash
idf.py -p <port> flash monitor
```

请保持串口日志为`WARN`级别，避免记录地址或标识符。
