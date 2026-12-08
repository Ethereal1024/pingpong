#include "iris/chessboard_capture.hpp"
#include "iris/hik_camera.hpp"
#include "iris/camera_calibrate.hpp"

int main() {
  iris::HikCamera camera(20, 10.0f);
  iris::CameraCalibrator calibrator(camera, cv::Size(11, 8), 15);
  calibrator.calibrate();
  return 0;
}