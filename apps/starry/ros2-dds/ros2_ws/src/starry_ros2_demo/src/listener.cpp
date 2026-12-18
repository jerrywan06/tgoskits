#include "sensors.hpp"
#include "status.hpp"

#include <algorithm>
#include <iomanip>
#include <numeric>

using namespace std::chrono_literals;

struct Subscriber {
  const demo::Options &options;
  unsigned id;
  rclcpp::Node::SharedPtr node;
  rclcpp::SubscriptionBase::SharedPtr subscription;
  rclcpp::Service<demo::Receipt>::SharedPtr service;
  unsigned received = 0;
  bool failed = false;
  bool replied = false;
  uint64_t first_sent_ns = 0;
  uint64_t last_arrival_ns = 0;
  std::vector<uint64_t> latency_ns;

  Subscriber(const demo::Options &config, unsigned subscriber_id)
      : options(config), id(subscriber_id),
        node(std::make_shared<rclcpp::Node>(demo::numbered("starry_listener", id),
                                             demo::node_options())) {
    if (options.payload_bytes) {
      latency_ns.reserve(options.count);
      subscription = node->create_subscription<demo::TimedMessage>(
          demo::timed_topic, demo::qos(options), [this](demo::TimedMessage::ConstSharedPtr msg) {
            receive_timed(*msg);
          });
    } else if (options.sensor == "image") {
      subscription = node->create_subscription<demo::Image>(
          "/starry/image", demo::qos(options), [this](demo::Image::ConstSharedPtr msg) {
            receive_sensor(*msg, demo::image_sample);
          });
    } else if (options.sensor == "imu") {
      subscription = node->create_subscription<demo::Imu>(
          "/starry/imu", demo::qos(options), [this](demo::Imu::ConstSharedPtr msg) {
            receive_sensor(*msg, demo::imu_sample);
          });
    } else if (options.sensor == "status") {
      subscription = node->create_subscription<demo::DeviceStatus>(
          "/starry/status", demo::qos(options), [this](demo::DeviceStatus::ConstSharedPtr msg) {
            if (*msg != demo::status_sample(received + 1)) {
              failed = true;
              std::cerr << "INVALID_STATUS id=" << id << " expected=" << received + 1 << std::endl;
              return;
            }
            if (accept_sequence(msg->sequence) && id == 1)
              std::cout << "RECEIVED " << received << std::endl;
          });
    } else {
      subscription = node->create_subscription<demo::Message>(
          demo::topic, demo::qos(options), [this](demo::Message::ConstSharedPtr msg) {
            if (accept_sequence(msg->data) && id == 1)
              std::cout << "RECEIVED " << received << std::endl;
          });
    }
    service = node->create_service<demo::Receipt>(
        demo::numbered(demo::service, id), [this](demo::Receipt::Request::SharedPtr,
                                                  demo::Receipt::Response::SharedPtr response) {
          response->success = received == options.count && !failed;
          response->message = demo::receipt_text(received);
          if (response->success) replied = true;
          if (id == 1)
            std::cout << "SERVICE_REPLY success=" << response->success
                      << " " << response->message << std::endl;
        });
  }

  bool accept_sequence(uint64_t sequence) {
    if (failed) return false;
    if (sequence != received + 1 || received == options.count) {
      std::cerr << "OUT_OF_ORDER id=" << id << " expected=" << received + 1
                << " actual=" << sequence << std::endl;
      failed = true;
      return false;
    }
    ++received;
    return true;
  }

  template<typename T>
  void receive_sensor(const T &message, T (*make_sample)(unsigned)) {
    unsigned expected = received + 1;
    if (!(message == make_sample(expected))) {
      failed = true;
      std::cerr << "INVALID_SENSOR id=" << id << " type=" << options.sensor
                << " expected=" << expected << std::endl;
      return;
    }
    if (accept_sequence(message.header.stamp.sec) && id == 1)
      std::cout << "RECEIVED " << received << std::endl;
  }

  void receive_timed(const demo::TimedMessage &msg) {
    const uint64_t arrival = demo::monotonic_ns();
    if (msg.data.size() != options.payload_bytes) {
      failed = true;
      std::cerr << "INVALID_PAYLOAD_SIZE id=" << id << " bytes=" << msg.data.size() << std::endl;
      return;
    }
    const uint64_t sequence = demo::read_le64(msg.data, 0);
    const uint64_t sent = demo::read_le64(msg.data, 8);
    if (sent == 0 || sent > arrival) {
      failed = true;
      std::cerr << "INVALID_TIMESTAMP id=" << id << std::endl;
      return;
    }
    for (size_t i = 16; i < msg.data.size(); ++i) {
      if (msg.data[i] != demo::payload_byte(sequence, i)) {
        failed = true;
        std::cerr << "CORRUPT_PAYLOAD id=" << id << " sequence=" << sequence << std::endl;
        return;
      }
    }
    if (!accept_sequence(sequence)) return;
    if (received == 1) first_sent_ns = sent;
    last_arrival_ns = arrival;
    latency_ns.push_back(arrival - sent);
  }

  void report() {
    std::cout << "SUBSCRIBER_PASS id=" << id << " node=" << node->get_name()
              << " count=" << received << std::endl;
    if (!options.sensor.empty()) {
      const char *type = "starry_ros2_demo/msg/DeviceStatus";
      if (options.sensor == "image") type = "sensor_msgs/msg/Image";
      if (options.sensor == "imu") type = "sensor_msgs/msg/Imu";
      std::cout << "SENSOR_PASS id=" << id << " type=" << type << " count=" << received << std::endl;
    }
    if (latency_ns.empty()) return;
    std::sort(latency_ns.begin(), latency_ns.end());
    const auto percentile_us = [&](size_t pct) {
      size_t rank = (latency_ns.size() * pct + 99) / 100;
      return latency_ns[rank - 1] / 1000.0;
    };
    // Rate covers the first publication through this subscriber's last callback.
    const double seconds = (last_arrival_ns - first_sent_ns) / 1e9;
    const double rate = seconds > 0 ? received / seconds : 0;
    double mean_us = std::accumulate(latency_ns.begin(), latency_ns.end(), 0.0) / received / 1000;
    std::cout << std::fixed << std::setprecision(3) << "BENCHMARK id=" << id
              << " subscribers=" << options.subscribers << " qos=" << options.qos_name
              << " payload_bytes=" << options.payload_bytes << " count=" << received
              << " elapsed_ms=" << seconds * 1000 << " messages_per_s=" << rate
              << " bytes_per_s=" << rate * options.payload_bytes << " mean_us=" << mean_us
              << " p95_us=" << percentile_us(95) << " p99_us=" << percentile_us(99) << std::endl;
  }
};

static int listen(demo::Options options) {
  const auto deadline = demo::Clock::now() + std::chrono::seconds(options.timeout_seconds);
  std::vector<std::unique_ptr<Subscriber>> subscribers;
  rclcpp::executors::SingleThreadedExecutor executor;
  for (unsigned id = 1; id <= options.subscribers; ++id) {
    subscribers.push_back(std::make_unique<Subscriber>(options, id));
    executor.add_node(subscribers.back()->node);
  }
  std::cout << "LISTENER_READY count=" << options.count << std::endl;
  auto drain_deadline = demo::Clock::time_point::max();
  while (rclcpp::ok() && demo::Clock::now() < std::min(deadline, drain_deadline)) {
    executor.spin_some(2ms);
    if (std::any_of(subscribers.begin(), subscribers.end(), [](const auto &s) { return s->failed; }))
      return 1;
    if (drain_deadline == demo::Clock::time_point::max() &&
        std::all_of(subscribers.begin(), subscribers.end(), [](const auto &s) { return s->replied; }))
      drain_deadline = demo::Clock::now() + 2s;
    std::this_thread::sleep_for(1ms);
  }
  for (const auto &s : subscribers) {
    if (!rclcpp::ok() || !s->replied || s->failed) {
      std::cerr << "LISTENER_FAIL id=" << s->id << " received=" << s->received
                << " replied=" << s->replied << std::endl;
      return 1;
    }
    s->report();
  }
  std::cout << "LISTENER_PASS count=" << options.count << std::endl;
  return 0;
}

int main(int argc, char **argv) {
  return demo::main_for(argc, argv, listen);
}
