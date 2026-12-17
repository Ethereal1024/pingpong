#include <opencv2/opencv.hpp>

#include "iris/iris.hpp"
#include "pp_detector.hpp"
#include "vertebra.hpp"
using namespace iris;

void detect_test()
{
  HikCamera camera(20, 10.0f);
  TensorrtBackend backend("./assets/best.onnx");
  PpDetector detector(backend);

  while (true) {
    ImageStamped imgst = camera.read();
    cv::Mat & img = imgst.image;

    std::vector<PpDetection> results = detector.detect(img);
    if (!results.empty()) {
      PpDetection d = results[0];
      cv::circle(img, cv::Point(d.x, d.y), d.r, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
    }

    cv::imshow("Hikvision Camera", img);
    if (cv::waitKey(1) == 27) break;
  }
}

void vector_test() {
  vtb::Vector3f a(2.2, 3.5, 6.7);
  vtb::Vector3f b = {4, 5, 6};
  std::cout << (a.x * b).to_string(3) << "\n";
  std::cout << a.x << "\n";
  std::cout << b.to_string() << "\n";
}

int main() {
  vector_test();
  return 0; 
}