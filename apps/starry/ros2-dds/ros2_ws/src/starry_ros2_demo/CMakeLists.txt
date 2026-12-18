cmake_minimum_required(VERSION 3.16)
project(starry_ros2_demo)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)

find_package(rosidl_default_generators REQUIRED)
rosidl_generate_interfaces(${PROJECT_NAME} "msg/DeviceStatus.msg")
rosidl_get_typesupport_target(status_typesupport ${PROJECT_NAME} rosidl_typesupport_cpp)

foreach(node talker listener)
  add_executable(${node} src/${node}.cpp)
  target_link_libraries(${node} "${status_typesupport}")
  target_compile_features(${node} PRIVATE cxx_std_17)
  ament_target_dependencies(${node} rclcpp std_msgs std_srvs sensor_msgs)
  install(TARGETS ${node} DESTINATION lib/${PROJECT_NAME})
endforeach()

ament_export_dependencies(rosidl_default_runtime)
ament_package()
