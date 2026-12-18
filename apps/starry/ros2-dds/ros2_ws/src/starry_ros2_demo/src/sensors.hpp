#pragma once

#include "demo.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "sensor_msgs/msg/imu.hpp"

namespace demo {
using Image = sensor_msgs::msg::Image;
using Imu = sensor_msgs::msg::Imu;

inline Image image_sample(unsigned seq) {
  Image image;
  image.header.frame_id = "camera_optical_frame";
  // A deterministic synthetic capture time, one frame per simulated second.
  image.header.stamp.sec = static_cast<int32_t>(seq);
  image.width = 64;
  image.height = 48;
  image.encoding = "mono8";
  image.step = image.width;
  image.data.resize(image.step * image.height);
  for (unsigned row = 0; row < image.height; ++row) {
    for (unsigned col = 0; col < image.width; ++col)
      image.data[row * image.step + col] = static_cast<uint8_t>(seq + row + 2 * col);
  }
  return image;
}

inline Imu imu_sample(unsigned seq) {
  Imu imu;
  imu.header.frame_id = "imu_link";
  imu.header.stamp.sec = static_cast<int32_t>(seq);
  imu.orientation.w = 1.0;
  imu.angular_velocity.z = (static_cast<int>(seq % 17) - 8) / 16.0;
  imu.linear_acceleration.x = (seq % 8) / 32.0;
  imu.linear_acceleration.z = 9.81;
  for (int diagonal : {0, 4, 8}) {
    imu.orientation_covariance[diagonal] = 0.01;
    imu.angular_velocity_covariance[diagonal] = 0.0025;
    imu.linear_acceleration_covariance[diagonal] = 0.04;
  }
  return imu;
}
}  // namespace demo
