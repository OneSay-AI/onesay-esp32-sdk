# ESP32-S3-BOX-3 AI Agent通话：参考示例

[English](README.md) | [简体中文](README.zh-CN.md)

本参考示例在[`examples/agent_call`](../agent_call)基础上集成ESP32-S3-BOX-3板级层，使开发板成为OneSay AI Agent的麦克风和扬声器。完整操作流程请见[快速入门](../../docs/QUICKSTART.zh-CN.md)。

**仅为参考示例，不代表对该开发板的产品支持。** 自有硬件的音频调优与质量由固件侧负责。

**仅限乐鑫（Espressif）芯片运行。** 本示例依赖构建时获取的乐鑫组件（`esp-sr`、`esp_codec_dev`），遵循乐鑫条款，仅限用于乐鑫产品。

## 板级层增加的内容

- 麦克风采集（含针对扬声器的回声消除）
- 扬声器播放
- Wi-Fi联网
- 可信UTC时间（SNTP）
- NVS凭据存储

## 配置

所有地址、身份和音量均来自NVS配置，切勿将密钥硬编码进源码或固件。

在仓库外复制`nvs.example.csv`为`nvs.csv`，替换全部占位值后生成并烧录（切勿提交填好的`nvs.csv`）：

```bash
cp nvs.example.csv nvs.csv
# 替换nvs.csv中的每个占位值，然后：
python make_nvs.py nvs.csv nvs.bin
python -m esptool --chip esp32s3 write-flash 0x9000 nvs.bin
```

请在已激活ESP-IDF环境的终端中运行。`make_nvs.py`调用ESP-IDF的`nvs_partition_gen.py`生成`partitions.csv`中`0x6000`字节的`nvs`分区，若存在残留占位符或非十六进制`dev_secret`则拒绝生成并清理`nvs.bin`。

NVS键（`onesay_board`命名空间）：

| 键 | 说明 |
| --- | --- |
| `wifi_ssid`、`wifi_pass` | Wi-Fi凭据；开放网络省略`wifi_pass` |
| `dev_secret`（二进制） | 十六进制设备密钥，用于换取短期Bearer，并在`standing`模式下上报设备能力（有效300秒，240秒内复用） |
| `dev_id`、`prj_id`、`penv_id`、`app_id` | 设备、项目、环境与应用ID |
| `src_id` | 麦克风音频源ID |
| `agent_prof`（可选） | 在长期委托下由设备发起通话的Agent预设：`call`，即设备所在环境的实时AI Agent（OneSay目前提供的唯一预设）。设置后无需`room_id`、`rtc_app_sess`、`rtc_conn_dlg`和`key_rtc_conn` |
| `room_id`、`rtc_app_sess`、`rtc_conn_dlg`、`key_rtc_conn` | 房间、AppSession、RTC连接委托与用户同意幂等键（至少8字符）；仅在未设置`agent_prof`时使用 |
| `environment`（可选） | `0`表示`ONESAY_ENVIRONMENT_CUSTOM`（按字符`'0'`映射，需在`idf.py set-target`前在`sdkconfig.defaults`中配置两个地址）；省略或其他值均使用生产环境（`ONESAY_ENVIRONMENT_PRODUCTION`） |
| `spk_volume`（可选） | `0`到`100`（默认`70`） |
| `ntp_server`（可选） | SNTP时间服务器（默认`pool.ntp.org`） |
| `label_lang`（可选） | AI标识的语言：`zh`（默认）、`en`或`ja`；仅在显示标识的固件中读取 |
| `mic_check`（可选） | 设为`1`时输出30秒麦克风电平并在联网前停止 |
| `barge_vad`（可选） | 设为`1`时在本地计时插话耗时并写入通话摘要（默认关闭；实际打断由服务端VAD触发） |

`python setup_codec_board.py`从ESP Component Registry下载`tempotian/codec_board` 1.0.2、校验SHA-256哈希并应用ESP-IDF 6补丁（需`PATH`中包含`patch`）。

**明文NVS存储。** `make_nvs.py`生成未加密NVS分区（`dev_secret`与`wifi_pass`以明文存放在Flash中）。量产硬件请启用ESP-IDF的NVS加密和Flash加密。

**板级运行时行为。** 板级层不设通话时长上限和空闲超时，通话持续至Agent结束、连接关闭或按下`BOOT`键。固件默认启用性能优化（`CONFIG_COMPILER_OPTIMIZATION_PERF=y`）。如需每秒输出诊断行（`ONESAY_BOARD_UPLINK`与`ONESAY_BOARD_LEVEL`），请在`idf.py set-target`前在`sdkconfig.defaults`中设置`CONFIG_BOX3_BOARD_DIAGNOSTICS=y`。

**就绪提示音。** 连接后在首次收到Agent音频前（最长75秒），麦克风发送静音，随后播放短促提示音提示可以说话。请调整`spk_volume`避免扬声器参考信号削波。

**AI标识。** 开发板可以在每次通话期间用屏幕说明正在说话的是AI：`AI生成语音`、`AI-generated voice`或`AI生成音声`。部分地区的规定要求显示。由`sdkconfig.defaults`中的一行决定，请在`idf.py set-target`之前设置：

- `CONFIG_ONESAY_AI_VOICE_LABEL="on"`：从开始连接前到通话结束，标识一直点亮。屏幕无法启动的开发板不会发起通话，并打印原因。
- `CONFIG_ONESAY_AI_VOICE_LABEL="off"`：屏幕保持熄灭。

不写这一行时按`"off"`构建，构建输出和启动日志都会提示。写成其他值时构建会停止。程序无法发现屏幕或排线损坏，请在每块开发板上看一次屏幕。

## 构建和运行

在已激活ESP-IDF 6.0.2环境的终端中（按乐鑫[v6.0.2快速入门](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.0.2/esp32s3/get-started/index.html)安装），复制示例并按生产环境构建：

```bash
cd ~
[ -d onesay-esp32-sdk ] || git clone --branch v0.2.0 https://github.com/OneSay-AI/onesay-esp32-sdk.git
[ -d ~/my_call ] || cp -r onesay-esp32-sdk/examples/box3_agent_call ~/my_call
[ -d ~/my_call/components/onesay ] || git clone --branch v0.2.0 https://github.com/OneSay-AI/onesay-esp32-sdk.git ~/my_call/components/onesay
cd ~/my_call
python -m pip install idf-component-manager==3.1.2
python setup_codec_board.py
idf.py set-target esp32s3
idf.py build
idf.py -p <port> flash monitor
```

NVS中省略`environment`键时，固件默认连接OneSay内置生产环境地址。如需连接其他地域节点，请在运行`idf.py set-target`前于`sdkconfig.defaults`中追加`CONFIG_ONESAY_CUSTOM_CONTROL_API_URL`与`CONFIG_ONESAY_CUSTOM_REALTIME_URL`，并将NVS键`environment`设为`0`。

请保持串口日志为`WARN`级别，避免记录地址或标识符。

### 使用BOOT键连续通话

设置`agent_prof`后，每通结束都会打印`ONESAY_AGENT_CALL {json}`与`ONESAY_BOARD_NEXT_CALL press BOOT to start the next call`。通话中按**BOOT**键挂断（`"end":"button"`），再按一次**BOOT**键即可不重启直接发起下一通通话（Wi-Fi、NVS与音频编解码器保持在线）。若Wi-Fi/时间同步失败或RTC会话无法释放，请复位开发板。`mic_check`模式运行一次后停止。

## 开发板连不上Wi-Fi时

30秒未获取到IP时，`ONESAY_BOARD_CONFIG`报告`"network":3`并打印脱敏扫描摘要（绝不含网络名称与密码）：

`ONESAY_BOARD_WIFI_FAIL {"scan":"ok","ssid_found":true,"access_points":1,"channel":6,"authmode":"WPA2_WPA3_PSK","rssi":-58,"threshold":"WPA2_PSK","associated":false,"disconnects":6,"reason":15,"first_reason":2,"reasons":[2,15],"pass_len":9,"max_tx_qdbm":80,"reset":"USB","hint":"check_password"}`

`reason`为最后一次ESP-IDF断开原因，`first_reason`为首次原因，`reasons`按顺序列出前四种不同原因，`threshold`为最低安全模式（WPA2），`pass_len`为密码长度，`max_tx_qdbm`为发射功率上限（单位0.25 dBm，`80`即20 dBm），`reset`为上次复位原因（`BROWNOUT`提示供电问题）。

| `hint` | 检查项 |
|---|---|
| `ssid_not_found_on_2_4_ghz` | 未扫描到网络（ESP32-S3仅支持2.4 GHz）：确认路由器已开启2.4 GHz、检查`wifi_ssid`大小写并靠近路由器 |
| `check_password` | 握手失败：检查`wifi_pass` |
| `security_mode` | 路由器`authmode`弱于`threshold`：将路由器设为WPA2或WPA2/WPA3 |
| `weak_signal` | 信号过弱（`rssi`）：靠近路由器 |
| `no_ip_address` | 已关联但未获IP：检查路由器DHCP和设备过滤 |
| `no_auth_reply` | 可见网络但认证/关联无响应：检查路由器MAC过滤、天线及USB供电/数据线 |
| `see_reason` | 在ESP-IDF的`wifi_err_reason_t`（`esp_wifi_types_generic.h`）中查询`reasons` |
