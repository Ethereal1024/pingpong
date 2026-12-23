#include "table_locate.hpp"

std::vector<cv::Point3f> make_tag(float x, float y, float size)
{
  return {{x, y + size, 0}, {x + size, y + size, 0}, {x + size, y, 0}, {x, y, 0}};
}

cv::Ptr<cv::aruco::Board> make_board(const LocateConfig & config)
{
  float tag_padding = config.tag_padding;
  float tag_size = config.tag_size;
  float top_x = config.table_width - config.tag_size - config.tag_padding;
  float top_y = config.table_height - config.tag_size - config.tag_padding;
  std::vector<std::vector<cv::Point3f>> tag_points = {
    // clang-format off
    make_tag(tag_padding, tag_padding,  tag_size),
    make_tag(top_x,       tag_padding,  tag_size),
    make_tag(tag_padding, top_y,        tag_size),
    make_tag(top_x,       top_y,        tag_size)
    // clang-format on
  };

#if CV_VERSION_MAJOR > 4 || (CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR >= 7)
  return cv::makePtr<cv::aruco::Board>(tag_points, config.tag_dict, config.tag_ids);
#else
  return cv::aruco::Board::create(tag_points, config.tag_dict, config.tag_ids);
#endif
}

bool locate_table(
  const std::vector<int> & ids, const std::vector<std::vector<cv::Point2f>> & corners,
  const iris::CameraParams & cam_params, const LocateConfig & config, cv::Vec3d & rvec,
  cv::Vec3d & tvec)
{
  std::vector<cv::Point3f> object_points;
  std::vector<cv::Point2f> image_points;

  auto board = make_board(config);
  cv::aruco::getBoardObjectAndImagePoints(board, corners, ids, object_points, image_points);

  return cv::solvePnP(
    object_points, image_points, cam_params.camera_matrix, cam_params.dist_coeffs, rvec, tvec,
    false, cv::SOLVEPNP_ITERATIVE);
}