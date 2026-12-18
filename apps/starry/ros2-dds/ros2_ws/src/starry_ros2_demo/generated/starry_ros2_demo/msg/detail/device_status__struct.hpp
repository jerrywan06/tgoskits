// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from starry_ros2_demo:msg/DeviceStatus.idl
// generated code does not contain a copyright notice

#ifndef STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__STRUCT_HPP_
#define STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__starry_ros2_demo__msg__DeviceStatus __attribute__((deprecated))
#else
# define DEPRECATED__starry_ros2_demo__msg__DeviceStatus __declspec(deprecated)
#endif

namespace starry_ros2_demo
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct DeviceStatus_
{
  using Type = DeviceStatus_<ContainerAllocator>;

  explicit DeviceStatus_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->sequence = 0ul;
      this->frame_id = "";
      this->battery_volts = 0.0f;
      this->ready = false;
    }
  }

  explicit DeviceStatus_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : frame_id(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->sequence = 0ul;
      this->frame_id = "";
      this->battery_volts = 0.0f;
      this->ready = false;
    }
  }

  // field types and members
  using _sequence_type =
    uint32_t;
  _sequence_type sequence;
  using _frame_id_type =
    std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>>;
  _frame_id_type frame_id;
  using _battery_volts_type =
    float;
  _battery_volts_type battery_volts;
  using _ready_type =
    bool;
  _ready_type ready;

  // setters for named parameter idiom
  Type & set__sequence(
    const uint32_t & _arg)
  {
    this->sequence = _arg;
    return *this;
  }
  Type & set__frame_id(
    const std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>> & _arg)
  {
    this->frame_id = _arg;
    return *this;
  }
  Type & set__battery_volts(
    const float & _arg)
  {
    this->battery_volts = _arg;
    return *this;
  }
  Type & set__ready(
    const bool & _arg)
  {
    this->ready = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> *;
  using ConstRawPtr =
    const starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__starry_ros2_demo__msg__DeviceStatus
    std::shared_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__starry_ros2_demo__msg__DeviceStatus
    std::shared_ptr<starry_ros2_demo::msg::DeviceStatus_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const DeviceStatus_ & other) const
  {
    if (this->sequence != other.sequence) {
      return false;
    }
    if (this->frame_id != other.frame_id) {
      return false;
    }
    if (this->battery_volts != other.battery_volts) {
      return false;
    }
    if (this->ready != other.ready) {
      return false;
    }
    return true;
  }
  bool operator!=(const DeviceStatus_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct DeviceStatus_

// alias to use template instance with default allocator
using DeviceStatus =
  starry_ros2_demo::msg::DeviceStatus_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace starry_ros2_demo

#endif  // STARRY_ROS2_DEMO__MSG__DETAIL__DEVICE_STATUS__STRUCT_HPP_
