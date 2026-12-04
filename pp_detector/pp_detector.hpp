#include "iris/yolo_detector.hpp"

struct PpDetection
{
  int x;
  int y;
  int r;
};

class PpDetector : public iris::YoloDetector<PpDetection>
{
public:
  using iris::YoloDetector<PpDetection>::YoloDetector;

private:
  std::vector<PpDetection> parse(const std::vector<cv::Mat> & outputs, float scale) override;
};