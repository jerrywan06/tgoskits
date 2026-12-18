# ROS 2 消息与服务验收

两个独立 C++ 节点使用 ROS 2 Humble。发布者等待指定话题和服务都被发现，然后在 `/starry/sequence` 上用 Reliable QoS 依次发送 UInt32 消息 1 至 N。发送前先用一次 Trigger 往返确认双方就绪。订阅者逐条检查顺序。收到最后一条后，它通过 `/starry/receipt` 的 Trigger 服务返回实际接收数量。乱序、重复、超时和错误回执均导致验收失败。

## 1. Ubuntu 22.04 上的原生验证

原生构建使用本机的 ROS 2 Humble 和 Fast DDS，方便单独核对消息字段和服务语义。[StarryOS 应用验证](../README.md) 使用项目私有的 Cyclone DDS 运行库。

### 1.1 本机工作区

从本目录执行以下命令。需要 `colcon`、C++17 编译器及 ROS 2 的 `rclcpp`、`std_msgs`、`std_srvs`、`sensor_msgs`、`rosidl_default_generators`、`rmw_fastrtps_cpp`。

```bash
source /opt/ros/humble/setup.bash
colcon build --merge-install --packages-select starry_ros2_demo --cmake-args -DCMAKE_BUILD_TYPE=Release
source install/local_setup.bash
../scripts/test_nodes.sh "$PWD/install/lib/starry_ros2_demo" 10 30
```

脚本默认在 ROS 域 74 上使用 Fast DDS 的 UDPv4 回环传输。可用 `ROS_DOMAIN_ID` 切换到空闲域，用 `NODE_LOG_DIR` 指定两个进程的日志目录。要在不同主机上分别启动两个节点，请设置两端可达的 Fast DDS 网络配置。

成功运行会打印 `LISTENER_PASS count=10`、`TALKER_PASS count=10` 和 `TOPIC_AND_SERVICE_PASS count=10`。

## 2. 多订阅者与基准测试

接口参数由 `demo::options` 解析，发布者与订阅者需要选择相同的通信参数。

### 2.1 话题和服务

两端使用相同的环境变量。在三个订阅者模式下，一个监听进程通过同一个 ROS 2 context 创建三个命名节点。每个节点独立核对完整序列，并通过自己的 Trigger 服务回执。发布者先逐个确认服务就绪，再等待每个节点确认接收总数。

| 环境变量 | 可选值 | 默认值 |
| --- | --- | --- |
| `STARRY_SUBSCRIBERS` | `1`、`3` | `1` |
| `STARRY_PAYLOAD_BYTES` | `0` 使用 UInt32，`16..16384` 开启计时 | `0` |
| `STARRY_QOS` | `reliable`、`best_effort` | `reliable` |
| `STARRY_PERIOD_MS` | 两次发布之间的等待毫秒数，`0` 连续发送 | `20` |

例如，下面的命令让三个节点各自接收 32 条 1024 字节的消息。

```bash
STARRY_SUBSCRIBERS=3 STARRY_PAYLOAD_BYTES=1024 STARRY_QOS=reliable STARRY_PERIOD_MS=5 \
  ../scripts/test_nodes.sh "$PWD/install/lib/starry_ros2_demo" 32 30
```

计时模式使用 `/starry/benchmark` 上的 `std_msgs/msg/UInt8MultiArray`。`data` 的前 16 字节按小端序记录两个 64 位整数，分别是序号和发布前的单调时钟纳秒数。后续每个字节使用序号和偏移生成，接收端逐字节校验。序号从 1 开始，两种 QoS 均要求每个订阅者按序收到全部消息。Trigger 服务使用 ROS 2 默认的可靠服务 QoS。

每个节点的 `BENCHMARK` 行给出消息数、消息速率、应用负载字节速率和均值、p95、p99 单向延迟。速率的测量区间从第一条消息发布前到该节点最后一次接收回调开始。延迟使用发布者和订阅者共享的单调时钟，适用于同一主机或同一客机。百分位数使用排序后的最近秩。每个 `SUBSCRIBER_RECEIPT` 和 `SUBSCRIBER_PASS` 都带节点编号，额外的两个服务名为 `/starry/receipt_2` 和 `/starry/receipt_3`。

### 2.2 传感器和设备状态消息

当 `STARRY_PAYLOAD_BYTES=0` 时，两端可用 `STARRY_SENSOR` 选择以下消息。它们使用合成输入，每个订阅节点独立验证序列和全部字段，成功后返回 Trigger 回执和 `SENSOR_PASS`。

| 取值 | 话题 | 类型与内容 |
| --- | --- | --- |
| `image` | `/starry/image` | `sensor_msgs/msg/Image`，64×48 的 mono8 图像，逐像素检验图案 |
| `imu` | `/starry/imu` | `sensor_msgs/msg/Imu`，单位四元数、角速度、加速度及三组协方差 |
| `status` | `/starry/status` | `starry_ros2_demo/msg/DeviceStatus`，序号、坐标系名、电池电压和就绪标志 |

例如，`STARRY_SENSOR=image STARRY_SUBSCRIBERS=3 ../scripts/test_nodes.sh "$PWD/install/lib/starry_ros2_demo" 12 30` 启动三个图像订阅节点。IMU 和图像的模拟采样时钟从第 1 秒开始，每个序号增加 1 秒。未设置 `STARRY_SENSOR` 时，节点按标准序号或计时模式运行。

自定义消息定义在 [DeviceStatus.msg](src/starry_ros2_demo/msg/DeviceStatus.msg)。本机构建通过 ROSIDL 生成并注册标准类型支持。独立 ARM64 构建直接链接官方生成的 Cyclone DDS introspection 描述符，构建时使用仓库中的三个生成源文件。修改消息定义后，在已加载 Humble 环境的本目录运行 `./regenerate-status.sh` 更新这些文件。

## 3. ARM64 交叉构建

运行 `cargo xtask starry app qemu -t ros2-dds --arch aarch64` 时，`prebuild.sh` 会准备目标 sysroot 并调用交叉编译脚本。安装 Ubuntu 的 `g++-aarch64-linux-gnu` 后，在本目录执行下列命令。它使用目标 sysroot 内的 Humble 头文件和共享库，并将节点安装到同一 sysroot。

```bash
./cross-build.sh /path/to/arm64-sysroot
```

若使用解压到自定义位置的 GNU 交叉工具链，可通过 `CROSS_CXX` 指定编译器路径，通过 `CROSS_GCC_SYSROOT` 指定其 glibc 链接脚本使用的系统根。解压到 x86_64 主机的 Ubuntu 交叉工具链还需要将其 `usr/lib/x86_64-linux-gnu` 放入 `LD_LIBRARY_PATH`，供汇编器加载 libopcodes。两个二进制的目标路径为 `/opt/ros/humble/lib/starry_ros2_demo/{listener,talker}`。

节点命令行形式为 `listener [count [timeout_seconds]]` 和 `talker [count [timeout_seconds]]`。两端采用相同计数，默认 10 条、30 秒。需要增大消息数时，同时留足发现与收发时间。客户端每条消息间隔约 20 毫秒。
