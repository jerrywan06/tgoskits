#pragma once

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/u_int32.hpp"
#include "std_msgs/msg/u_int8_multi_array.hpp"
#include "std_srvs/srv/trigger.hpp"

namespace demo {
using Clock = std::chrono::steady_clock;
using Message = std_msgs::msg::UInt32;
using TimedMessage = std_msgs::msg::UInt8MultiArray;
using Receipt = std_srvs::srv::Trigger;
constexpr char topic[] = "/starry/sequence";
constexpr char timed_topic[] = "/starry/benchmark";
constexpr char service[] = "/starry/receipt";

struct Options {
  unsigned count = 10;
  unsigned timeout_seconds = 30;
  unsigned subscribers = 1;
  unsigned payload_bytes = 0;
  unsigned period_ms = 20;
  std::string sensor;
  std::string qos_name = "reliable";
};

inline unsigned integer_arg(const std::string &value, unsigned minimum, unsigned maximum) {
  unsigned parsed{};
  auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
  if (result.ec != std::errc{} || result.ptr != value.data() + value.size() ||
      parsed < minimum || parsed > maximum) {
    throw std::invalid_argument("expected an integer between " + std::to_string(minimum) + " and " + std::to_string(maximum));
  }
  return parsed;
}

inline Options options(int argc, char **argv) {
  auto args = rclcpp::remove_ros_arguments(argc, argv);
  if (args.size() > 3) {
    throw std::invalid_argument("usage: node [count [timeout_seconds]] [--ros-args ...]");
  }
  Options result;
  if (args.size() >= 2) result.count = integer_arg(args[1], 1, 100000);
  if (args.size() == 3) result.timeout_seconds = integer_arg(args[2], 1, 3600);
  if (const char *value = std::getenv("STARRY_SUBSCRIBERS")) {
    result.subscribers = integer_arg(value, 1, 3);
    if (result.subscribers == 2) throw std::invalid_argument("STARRY_SUBSCRIBERS must be 1 or 3");
  }
  if (const char *value = std::getenv("STARRY_PAYLOAD_BYTES")) {
    result.payload_bytes = integer_arg(value, 0, 16384);
    if (result.payload_bytes && result.payload_bytes < 16)
      throw std::invalid_argument("STARRY_PAYLOAD_BYTES must be 0 or 16..16384");
  }
  if (const char *value = std::getenv("STARRY_PERIOD_MS"))
    result.period_ms = integer_arg(value, 0, 3600000);
  if (const char *value = std::getenv("STARRY_QOS")) {
    result.qos_name = value;
    if (result.qos_name != "reliable" && result.qos_name != "best_effort")
      throw std::invalid_argument("STARRY_QOS must be reliable or best_effort");
  }
  if (const char *value = std::getenv("STARRY_SENSOR")) {
    result.sensor = value;
    if (result.sensor != "image" && result.sensor != "imu" && result.sensor != "status" && !result.sensor.empty())
      throw std::invalid_argument("STARRY_SENSOR must be image, imu, or status");
    if (!result.sensor.empty() && result.payload_bytes != 0)
      throw std::invalid_argument("STARRY_SENSOR requires STARRY_PAYLOAD_BYTES=0");
  }
  return result;
}

inline rclcpp::NodeOptions node_options() {
  return rclcpp::NodeOptions()
      .start_parameter_services(false)
      .start_parameter_event_publisher(false)
      .enable_rosout(false);
}

inline rclcpp::QoS qos(const Options &options) {
  rclcpp::QoS profile(rclcpp::KeepLast(32));
  profile.transient_local();
  return options.qos_name == "reliable" ? profile.reliable() : profile.best_effort();
}

inline std::string numbered(const std::string &base, unsigned id) {
  return id == 1 ? base : base + "_" + std::to_string(id);
}

inline uint64_t monotonic_ns() {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count();
}

inline void write_le64(std::vector<uint8_t> &bytes, size_t start, uint64_t value) {
  for (size_t i = 0; i < 8; ++i) bytes[start + i] = static_cast<uint8_t>(value >> (8 * i));
}

inline uint64_t read_le64(const std::vector<uint8_t> &bytes, size_t start) {
  uint64_t value = 0;
  for (size_t i = 0; i < 8; ++i) value |= static_cast<uint64_t>(bytes[start + i]) << (8 * i);
  return value;
}

inline uint8_t payload_byte(uint64_t sequence, size_t offset) {
  return static_cast<uint8_t>(sequence + offset);
}

inline std::string receipt_text(unsigned count) {
  return "received=" + std::to_string(count);
}

template <typename Run>
int main_for(int argc, char **argv, Run run) {
  try {
    auto config = options(argc, argv);
    rclcpp::init(argc, argv);
    int status = run(config);
    rclcpp::shutdown();
    return status;
  } catch (const std::exception &error) {
    std::cerr << "DEMO_ERROR " << error.what() << std::endl;
    return 1;
  }
}
}  // namespace demo
