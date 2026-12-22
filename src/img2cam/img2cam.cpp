#include "img2cam.hpp"

#include <opencv2/opencv.hpp>
#include <vector>

cv::Vec3d img2cam(
  double x, double y, double radius_px, double radius_world, const cv::Mat & camera_matrix,
  const cv::Mat & dist_coeffs)
{
  std::vector<cv::Point2d> pixels = {
    {x, y}, {x - radius_px, y}, {x + radius_px, y}, {x, y - radius_px}, {x, y + radius_px}};

  std::vector<cv::Point2d> normalized;

  cv::Mat zeros(std::array<float, 5>({0, 0, 0, 0, 0}));
  cv::undistortPoints(pixels, normalized, camera_matrix, dist_coeffs);

  double rx = cv::norm(normalized[2] - normalized[1]) * 0.5;
  double ry = cv::norm(normalized[4] - normalized[3]) * 0.5;

  double rn = (rx + ry) * 0.5;
  double z = radius_world / rn;

  return cv::Vec3d(normalized[0].x * z, normalized[0].y * z, z);
}