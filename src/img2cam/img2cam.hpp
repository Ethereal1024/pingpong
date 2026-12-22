#include <opencv2/opencv.hpp>
#include <vector>

cv::Vec3d img2cam(
  double x, double y, double radius_px, double radius_world, const cv::Mat & camera_matrix,
  const cv::Mat & dist_coeffs);