#include "pp_detector.hpp"

std::vector<PpDetection> PpDetector::parse(const std::vector<cv::Mat> & outputs, float scale)
{
  if (outputs.empty()) return {};

  const cv::Mat & out = outputs[0];
  const int rows = out.size[1];
  const int cols = out.size[2];

  cv::Mat pred = out.reshape(1, rows);

  std::vector<cv::Rect> boxes;
  std::vector<float> confidencies;
  std::vector<int> xs, ys, rs;

  for (int c = 0; c < cols; ++c) {
    const float conf = pred.at<float>(4, c);
    const float cx = pred.at<float>(0, c), cy = pred.at<float>(1, c), cw = pred.at<float>(2, c),
                ch = pred.at<float>(3, c);
    if (conf < conf_threshold_) continue;

    const float x = cx * scale;
    const float y = cy * scale;
    const float w = cw * scale;
    const float h = ch * scale;

    const int l = static_cast<int>(x - w * 0.5f);
    const int t = static_cast<int>(y - h * 0.5f);

    xs.push_back(static_cast<int>(x));
    ys.push_back(static_cast<int>(y));
    rs.push_back(static_cast<int>((w + h) * 0.25));

    boxes.emplace_back(l, t, static_cast<int>(w), static_cast<int>(h));
    confidencies.push_back(conf);
  }

  std::vector<int> indices;
  if (!boxes.empty()) {
    cv::dnn::NMSBoxes(boxes, confidencies, conf_threshold_, nms_threshold_, indices);
  }

  std::vector<PpDetection> results;
  for (int idx : indices) {
    results.push_back({xs[idx], ys[idx], rs[idx]});
  }
  return results;
}