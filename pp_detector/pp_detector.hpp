#include "ql/yolo_detector.hpp"

struct PpDetection
{
  int x;
  int y;
  int r;
};

class PpDetector : public ql::YoloDetector<PpDetection>
{
public:
  using ql::YoloDetector<PpDetection>::YoloDetector;

private:
  std::vector<PpDetection> parse(const std::vector<cv::Mat> & outputs, float scale) override;
};