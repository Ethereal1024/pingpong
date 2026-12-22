#include "iris/yolo_detector.hpp"

struct PpDetection
{
  float x;
  float y;
  float r;
};

class PpDetector : public iris::YoloDetector<PpDetection>
{
public:
  using iris::YoloDetector<PpDetection>::YoloDetector;

private:
  std::vector<PpDetection> parse(const std::vector<cv::Mat> & outputs, float scale) override;
};