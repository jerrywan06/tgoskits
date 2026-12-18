#include "sensors.hpp"
#include "status.hpp"

#include <algorithm>
#include <functional>

using namespace std::chrono_literals;

// A Trigger receipt is a read-only query. Retrying it also covers discovery
// overlap between the DDS request writer and the separate response reader.
static bool await_receipt(rclcpp::Client<demo::Receipt> &client,
                          rclcpp::Executor &executor, demo::Clock::time_point deadline,
                          unsigned expected_count, unsigned id) {
  while (rclcpp::ok() && demo::Clock::now() < deadline) {
    auto request = std::make_shared<demo::Receipt::Request>();
    auto pending = client.async_send_request(request);
    auto attempt_deadline = std::min(deadline, demo::Clock::now() + 750ms);
    // Poll a nonblocking executor step while enforcing the application deadline.
    while (rclcpp::ok() && demo::Clock::now() < attempt_deadline &&
           pending.wait_for(0ms) != std::future_status::ready) {
      executor.spin_some(1ms);
      std::this_thread::sleep_for(5ms);
    }
    if (pending.wait_for(0ms) == std::future_status::ready) {
      auto result = pending.get();
      if (result->message == demo::receipt_text(expected_count) &&
          result->success == (expected_count != 0)) {
        if (id == 1)
          std::cout << (expected_count ? "SERVICE_RESPONSE" : "SERVICE_READY")
                    << " success=" << result->success << " " << result->message << std::endl;
        if (expected_count)
          std::cout << "SUBSCRIBER_RECEIPT id=" << id << " success=1 " << result->message << std::endl;
        return true;
      }
    } else {
      client.remove_pending_request(pending);
      std::cout << "RECEIPT_RETRY request=" << pending.request_id << std::endl;
    }
    std::this_thread::sleep_for(20ms);
  }
  return false;
}

static int publish(demo::Options options) {
  auto node = std::make_shared<rclcpp::Node>("starry_talker", demo::node_options());
  rclcpp::PublisherBase::SharedPtr publication;
  std::function<void(unsigned)> send;
  auto qos = demo::qos(options);
  if (options.payload_bytes) {
    auto publisher = node->create_publisher<demo::TimedMessage>(demo::timed_topic, qos);
    publication = publisher;
    demo::TimedMessage sample;
    sample.data.resize(options.payload_bytes);
    send = [publisher, sample = std::move(sample)](unsigned sequence) mutable {
      for (size_t i = 16; i < sample.data.size(); ++i) sample.data[i] = demo::payload_byte(sequence, i);
      demo::write_le64(sample.data, 0, sequence);
      demo::write_le64(sample.data, 8, demo::monotonic_ns());
      publisher->publish(sample);
    };
  } else if (options.sensor == "image") {
    auto publisher = node->create_publisher<demo::Image>("/starry/image", qos);
    publication = publisher;
    send = [publisher](unsigned sequence) { publisher->publish(demo::image_sample(sequence)); };
  } else if (options.sensor == "imu") {
    auto publisher = node->create_publisher<demo::Imu>("/starry/imu", qos);
    publication = publisher;
    send = [publisher](unsigned sequence) { publisher->publish(demo::imu_sample(sequence)); };
  } else if (options.sensor == "status") {
    auto publisher = node->create_publisher<demo::DeviceStatus>("/starry/status", qos);
    publication = publisher;
    send = [publisher](unsigned sequence) { publisher->publish(demo::status_sample(sequence)); };
  } else {
    auto publisher = node->create_publisher<demo::Message>(demo::topic, qos);
    publication = publisher;
    send = [publisher](unsigned sequence) {
      demo::Message message;
      message.data = sequence;
      publisher->publish(message);
    };
  }
  std::vector<rclcpp::Client<demo::Receipt>::SharedPtr> clients;
  for (unsigned id = 1; id <= options.subscribers; ++id)
    clients.push_back(node->create_client<demo::Receipt>(demo::numbered(demo::service, id)));
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  auto deadline = demo::Clock::now() + std::chrono::seconds(options.timeout_seconds);
  std::cout << "TALKER_READY count=" << options.count << std::endl;
  while (publication->get_subscription_count() < options.subscribers ||
         !std::all_of(clients.begin(), clients.end(), [](const auto &c) { return c->service_is_ready(); })) {
    if (!rclcpp::ok() || demo::Clock::now() >= deadline) {
      std::cerr << "TALKER_FAIL peer discovery timed out matched=" << publication->get_subscription_count()
                << " expected=" << options.subscribers << std::endl;
      return 1;
    }
    std::this_thread::sleep_for(20ms);
  }
  std::cout << "DDS_PEERS_MATCHED" << std::endl;
  for (unsigned i = 0; i < clients.size(); ++i) {
    if (!await_receipt(*clients[i], executor, deadline, 0, i + 1)) {
      std::cerr << "TALKER_FAIL receipt service did not become ready id=" << i + 1 << std::endl;
      return 1;
    }
  }
  for (unsigned sequence = 1; sequence <= options.count; ++sequence) {
    if (!rclcpp::ok() || demo::Clock::now() >= deadline) {
      std::cerr << "TALKER_FAIL publish timeout at sequence=" << sequence << std::endl;
      return 1;
    }
    send(sequence);
    if (!options.payload_bytes) std::cout << "SENT " << sequence << std::endl;
    if (sequence != options.count && options.period_ms)
      std::this_thread::sleep_until(std::min(deadline, demo::Clock::now() + std::chrono::milliseconds(options.period_ms)));
  }
  for (unsigned i = 0; i < clients.size(); ++i) {
    if (!await_receipt(*clients[i], executor, deadline, options.count, i + 1)) {
      std::cerr << "TALKER_FAIL no complete receipt id=" << i + 1 << std::endl;
      return 1;
    }
  }
  std::cout << "TALKER_PASS count=" << options.count << std::endl;
  return 0;
}

int main(int argc, char **argv) {
  return demo::main_for(argc, argv, publish);
}
