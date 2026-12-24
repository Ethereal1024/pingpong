#pragma once

#include <opencv2/aruco.hpp>
#include <opencv2/opencv.hpp>
#include <vector>

#include "iris/camera_calibrate.hpp"
#include "iris/storage.hpp"

struct LocateConfig
{
  float table_width;
  float table_height;
  float tag_size;
  float tag_padding;
  cv::aruco::Dictionary tag_dict;
  std::vector<int> tag_ids;
};

IRIS_SERIALIZE_DEF(
  LocateConfig, IRIS_SERIALIZE_ELEMENT(table_width); IRIS_SERIALIZE_ELEMENT(table_height);
  IRIS_SERIALIZE_ELEMENT(tag_size); IRIS_SERIALIZE_ELEMENT(tag_padding);
  IRIS_SERIALIZE_ELEMENT(tag_dict); IRIS_SERIALIZE_ELEMENT(tag_ids);)

std::vector<cv::Point3f> make_tag(float x, float y, float size);
cv::Ptr<cv::aruco::Board> make_board(const LocateConfig & config);
bool locate_table(
  const std::vector<int> & ids, const std::vector<std::vector<cv::Point2f>> & corners,
  const iris::CameraParams & cam_params, const LocateConfig & config, cv::Vec3d & rvec,
  cv::Vec3d & tvec);
