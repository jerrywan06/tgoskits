// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from starry_ros2_demo:msg/DeviceStatus.idl
// generated code does not contain a copyright notice

#ifndef STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__TRAITS_HPP_
#define STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "starry_ros2_demo/msg/detail/device_status__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace starry_ros2_demo
{

namespace msg
{

inline void to_flow_style_yaml(
  const DeviceStatus & msg,
  std::ostream & out)
{
  out << "{";
  // member: sequence
  {
    out << "sequence: ";
    rosidl_generator_traits::value_to_yaml(msg.sequence, out);
    out << ", ";
  }

  // member: frame_id
  {
    out << "frame_id: ";
    rosidl_generator_traits::value_to_yaml(msg.frame_id, out);
    out << ", ";
  }

  // member: battery_volts
  {
    out << "battery_volts: ";
    rosidl_generator_traits::value_to_yaml(msg.battery_volts, out);
    out << ", ";
  }

  // member: ready
  {
    out << "ready: ";
    rosidl_generator_traits::value_to_yaml(msg.ready, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const DeviceStatus & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: sequence
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "sequence: ";
    rosidl_generator_traits::value_to_yaml(msg.sequence, out);
    out << "\n";
  }

  // member: frame_id
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "frame_id: ";
    rosidl_generator_traits::value_to_yaml(msg.frame_id, out);
    out << "\n";
  }

  // member: battery_volts
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "battery_volts: ";
    rosidl_generator_traits::value_to_yaml(msg.battery_volts, out);
    out << "\n";
  }

  // member: ready
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ready: ";
    rosidl_generator_traits::value_to_yaml(msg.ready, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const DeviceStatus & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace msg

}  // namespace starry_ros2_demo

namespace rosidl_generator_traits
{

[[deprecated("use starry_ros2_demo::msg::to_block_style_yaml() instead")]]
inline void to_yaml(
  const starry_ros2_demo::msg::DeviceStatus & msg,
  std::ostream & out, size_t indentation = 0)
{
  starry_ros2_demo::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use starry_ros2_demo::msg::to_yaml() instead")]]
inline std::string to_yaml(const starry_ros2_demo::msg::DeviceStatus & msg)
{
  return starry_ros2_demo::msg::to_yaml(msg);
}

template<>
inline const char * data_type<starry_ros2_demo::msg::DeviceStatus>()
{
  return "starry_ros2_demo::msg::DeviceStatus";
}

template<>
inline const char * name<starry_ros2_demo::msg::DeviceStatus>()
{
  return "starry_ros2_demo/msg/DeviceStatus";
}

template<>
struct has_fixed_size<starry_ros2_demo::msg::DeviceStatus>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<starry_ros2_demo::msg::DeviceStatus>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<starry_ros2_demo::msg::DeviceStatus>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__TRAITS_HPP_
