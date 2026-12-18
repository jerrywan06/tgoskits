# StarryOS 上的 ROS 2 Humble 话题与服务

这个应用通过 Cyclone DDS 连接两个独立的 AArch64 用户态进程。发布者发出带序号的消息，订阅者逐条验证，再通过独立的 Trigger 服务返回接收总数。一次完整收发会用到 glibc 动态加载、ROS 类型支持插件、DDS 发现、多线程同步、跨进程传输和进程回收。应用入口由 TGOSKits 的 Starry 应用运行器发现。[运行配置](qemu-aarch64.toml) · [消息定义和节点代码](ros2_ws/src/starry_ros2_demo/)

## 1. 在 QEMU 中运行

从 TGOSKits 仓库根目录执行命令。推荐在装好仓库 Rust 工具链、QEMU、`rust-objcopy` 和 AArch64 构建依赖的 Ubuntu 22.04 x86_64 主机上运行。应用还使用 Python 3、curl、dpkg-deb、flock 和 GNU 基础工具。首次构建需联网。

### 1.1 默认验收

应用使用仓库自带的 StarryOS 和 Alpine 根文件系统。默认测试在单次启动中运行一对节点，发送 32 条 UInt32 消息。节点启动失败、消息次序异常、缺少回执或非零退出都会使应用验收失败。

```sh
cargo xtask starry app qemu -t ros2-dds --arch aarch64
```

串口中的 `DDS_PEERS_MATCHED` 表示发布者已发现订阅者和服务。第一条 `SERVICE_READY success=0 received=0` 表示服务已可达，此时订阅者还在等待数据。只有收齐后才返回 `SERVICE_RESPONSE success=1 received=32`。客体脚本检查两个退出码，再输出 `STARRY_ROS2_PASSED`。[发布与服务查询](ros2_ws/src/starry_ros2_demo/src/talker.cpp) · [接收与校验](ros2_ws/src/starry_ros2_demo/src/listener.cpp) · [客体脚本](guest/run.sh)

### 1.2 可选负载与连续验证

`scripts/run.py` 从同一份 QEMU 配置生成临时运行参数，调用 `cargo xtask starry app qemu`，并从真实串口记录再次核对每轮的序号、每个订阅者的回执和退出码。参数脚本使用 Python 3.11 的 tomllib，较早的 Python 3 需要安装 toml。默认日志写到 `target/ros2-dds/logs/run.log`，可通过 `--log` 指定路径。

```sh
app=apps/starry/ros2-dds
python3 "$app/scripts/run.py" --rounds 30 --count 64 --log target/ros2-dds/logs/reliability.log
python3 "$app/scripts/run.py" --subscribers 3 --rounds 3 --count 64 --sensor image
python3 "$app/scripts/run.py" --subscribers 3 --rounds 3 --count 64 --sensor imu
python3 "$app/scripts/run.py" --subscribers 3 --rounds 3 --count 64 --sensor status
```

每轮启动一对独立进程并分配新的单播端口。三个订阅节点共享监听进程和执行器，各自维护序号、状态和服务。服务查询可以在截止时间内重复请求，每次超时都会删除待处理请求。整轮失败直接上报。图像和惯性数据由程序合成，设备状态使用自定义的 `DeviceStatus.msg`。[节点参数与消息布局](ros2_ws/README.md)

## 2. 性能和跨系统互通

计时测试在同一客体内读取单调时钟。跨系统测试用双方的序列和回执判定正确性，避免比较不同系统的时间戳。

### 2.1 载荷、时延与吞吐量

`benchmark.py` 对 16 B、1 KiB、16 KiB 三种载荷分别执行 Reliable 和 Best Effort 测试，每组使用 3 个订阅节点。每个订阅者单独输出平均时延、P95、P99 和交付速率。开启 `--plot` 需要 Matplotlib，省略时只生成 CSV 和串口记录。

```sh
python3 apps/starry/ros2-dds/scripts/benchmark.py --plot
python3 apps/starry/ros2-dds/scripts/run.py --payload-bytes 128 --period-ms 100 \
  --count 18001 --node-timeout 2600 --log target/ros2-dds/logs/endurance.log
```

基准结果写入 `target/ros2-dds/benchmark/`。速率按首条发出到末条订阅回调入口的时间计算，包含发送间隔和调度开销。两类 QoS 的验收均要求完整序列，Best Effort 下可据此观察实际丢包。长时间测试在同一对节点上连续传输，结束时核对完整载荷和回执。

### 2.2 Ubuntu 与 StarryOS 互换角色

宿主端使用独立的 amd64 Humble 依赖和同一套节点源码。构建需要 g++。测试器通过 QEMU 用户态网络和临时回环端口转发连接两个系统，逐次交换发布者与订阅者的角色。程序在客体输出就绪标记后启动宿主端节点。两个方向的原始记录都保存在 `target/ros2-dds/host-interop/logs/`。

```sh
bash apps/starry/ros2-dds/scripts/build-host-interop.sh
python3 apps/starry/ros2-dds/scripts/test-host-interop.py --count 32
```

宿主端配置使用 TCP 单播并按已建立连接的地址回复，客体通过 `10.0.2.2` 访问宿主。该案例覆盖同一物理机器上的两套操作系统。实体板卡、跨物理机传输和局域网组播仍需单独验证。[互通测试器](scripts/test-host-interop.py) · [宿主配置](scripts/host-interop.xml) · [客体配置](guest/interop.xml)

## 3. 构建与兼容性

`prebuild.sh` 只准备应用运行文件，内核构建、根文件系统副本、文件注入和 QEMU 生命周期统一交给 TGOSKits。镜像副本由应用运行器在本轮结束后清理，节点和依赖可以通过清理 `target/ros2-dds` 中对应的构建缓存重新生成。

### 3.1 依赖和缓存

`fetch-arm64-sdk.py` 逐包校验 SHA-256 并将 deb 内容解压到项目目录。交叉构建脚本从目标 SDK 获取头文件、类型支持和共享库。运行库缓存的键覆盖依赖清单、节点、生成的类型支持和构建脚本。配置与客体脚本每次从源码重新注入。[构建脚本](prebuild.sh) · [依赖清单](scripts/arm64-packages.lock)

### 3.2 系统兼容清单

本案例用实际 ROS 通信观察系统行为。与已有 glibc 动态加载和消息代理应用相比，额外验证了 DDS 端点发现、类型化数据序列化、独立服务请求与回执关联，以及跨架构 ROS 互通。验收失败时按最后出现的标记定位执行阶段。

| 检查项 | 当前实现及可观察结果 |
| --- | --- |
| 运行库加载 | Alpine 上并存 AArch64 glibc 和 Humble 运行库，库路径限定于客体脚本，节点成功创建后输出就绪标记。 |
| 线程同步与网卡枚举 | 直接使用仓库内核的线程等待与接口枚举能力，节点通过原生 glibc 和 Cyclone DDS 建立连接。 |
| 大样本传输 | 客体内 UDP 最大报文为 1,400 字节，DDS 分片为 1,200 字节。订阅端逐字节校验计时载荷。 |
| 发现和服务 | 通过独立的单播端口发现对端，使用 `DDS_PEERS_MATCHED`、`SERVICE_READY` 和 `SUBSCRIBER_RECEIPT` 区分各阶段。 |
| 退出和清理 | 客体 shell 用 `wait` 回收两个子进程，检查退出码。测试超时由 QEMU 运行器判定。 |

## 4. AArch64 QEMU 验收记录

本次使用 TGOSKits `dev` 的 `59a19995`、Rust nightly-2026-11-13、QEMU 6.2 和 v0.0.18 AArch64 Alpine 镜像。所有客体测试都从 `cargo xtask starry app qemu` 进入。数据只描述该环境下的一次验证，重跑时请记录工具版本和调度条件。

| 场景 | 实测结果 |
| --- | --- |
| 独立冷启动 | 10 次，每次 32 条，全部完成话题和服务闭环 |
| 同一客体内重新启动节点 | 30 轮，每轮 64 条，1,920 条按序收到，服务查询超时重试 0 次 |
| 一发三订 | 编号、Image、Imu、DeviceStatus 各 3 轮，每轮每节点 64 条，所有节点独立确认 |
| 吞吐与时延 | 两种 QoS、三种消息大小，每组 100 条，3 个订阅者合计完成 1,800 次交付 |
| Ubuntu 与 StarryOS 互通 | 两个方向各 32 条，话题和服务均通过 |
| 持续收发 | 128 字节，配置间隔 100 ms，18,001 条完整收到，耗时 1,842.09 秒 |

持续收发时，订阅端测得平均时延 4.83 ms，P95 为 12.12 ms，P99 为 20.28 ms。发布端收到 `SERVICE_RESPONSE success=1 received=18001`，两个进程退出码均为 0。六组性能测试中的每个订阅者各有一条统计记录，交付速率为 43.67 至 46.96 条/秒。该速率包含配置的发送间隔，适用于同参数复测。
