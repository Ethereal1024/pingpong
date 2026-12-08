#include "iris/chessboard_capture.hpp"
#include "iris/hik_camera.hpp"

int main() {
  iris::HikCamera camera(20, 10.0f);
  iris::chessboard_capture(camera, cv::Size(11, 8));
  return 0;
}