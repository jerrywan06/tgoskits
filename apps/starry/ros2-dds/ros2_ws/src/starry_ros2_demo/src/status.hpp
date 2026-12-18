#pragma once

#ifdef STARRY_STATIC_INTROSPECTION
#include "starry_ros2_demo/msg/detail/device_status__struct.hpp"
#include "starry_ros2_demo/msg/detail/device_status__traits.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_cpp/message_type_support.hpp"

// The stand-alone image runs Cyclone DDS, which consumes the generated
// introspection descriptor directly. Native ROS installs use the usual dispatcher.
namespace rosidl_typesupport_cpp {
template<>
inline const rosidl_message_type_support_t *
get_message_type_support_handle<starry_ros2_demo::msg::DeviceStatus>() {
  return rosidl_typesupport_introspection_cpp::get_message_type_support_handle<
      starry_ros2_demo::msg::DeviceStatus>();
}
}
#else
#include "starry_ros2_demo/msg/device_status.hpp"
#endif

namespace demo {
using DeviceStatus = starry_ros2_demo::msg::DeviceStatus;

inline DeviceStatus status_sample(unsigned sequence) {
  DeviceStatus sample;
  sample.sequence = sequence;
  sample.frame_id = "simulated_chassis";
  sample.battery_volts = 24.0f - static_cast<float>(sequence % 16) / 16.0f;
  sample.ready = sequence % 3 != 0;
  return sample;
}
}
