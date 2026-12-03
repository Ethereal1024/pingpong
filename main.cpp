#include <opencv2/opencv.hpp>

#include "ql/qianli_vision.hpp"
#include "pp_detector/pp_detector.hpp"
using namespace ql;

int main() {
  HikCamera camera(20, 10.0f);
  TensorrtBackend backend("./assets/best.onnx");
  PpDetector detector(backend);

  while (true) {
    cv::Mat img;
    std::chrono::steady_clock::time_point timestamp;
    camera.read(img, timestamp);

    std::vector<PpDetection> results = detector.detect(img);
    if (!results.empty()) {
      PpDetection d = results[0];
      cv::circle(img, cv::Point(d.x, d.y), d.r, cv::Scalar(0, 255, 0), 2,
                 cv::LINE_AA);
    }

    cv::imshow("Hikvision Camera", img);
    if (cv::waitKey(1) == 27) break;
  }

  return 0;
}