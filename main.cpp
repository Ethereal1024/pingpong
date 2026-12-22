#include <opencv2/opencv.hpp>

#include "img2cam.hpp"
#include "iris/iris.hpp"
#include "pp_detector.hpp"
#include "vertebra.hpp"
using namespace iris;

bool fit_circle(const std::vector<cv::Point> & points, cv::Point2f & center, float & radius)
{
  const int n = points.size();
  if (n < 3) return false;

  cv::Mat A(n, 3, CV_64F);
  cv::Mat B(n, 1, CV_64F);

  for (int i = 0; i < n; ++i) {
    const double x = points[i].x;
    const double y = points[i].y;

    A.at<double>(i, 0) = 2 * x;
    A.at<double>(i, 1) = 2 * y;
    A.at<double>(i, 2) = 1;

    B.at<double>(i, 0) = x * x + y * y;
  }

  cv::Mat result;
  if (!cv::solve(A, B, result, cv::DECOMP_SVD)) return false;

  const double a = result.at<double>(0);
  const double b = result.at<double>(1);
  const double c = result.at<double>(2);

  center = cv::Point2f(a, b);
  radius = std::sqrt(c + a * a + b * b);

  return true;
}

bool hough_circle_detect(
  const cv::Mat & image, float exp_radius, cv::Point2f & center, float & radius)
{
  std::vector<cv::Vec3f> circles;

  cv::HoughCircles(
    image, circles, cv::HOUGH_GRADIENT,
    1.0,                         // 累加器分辨率比例
    exp_radius,                  // 圆心之间的最小距离
    30,                          // Canny 高阈值
    15,                          // 圆心累加器阈值
    cvFloor(exp_radius * 0.8f),  // 最小半径
    cvCeil(exp_radius * 1.2f)    // 最大半径
  );

  if (!circles.empty()) {
    const auto & c = circles[0];
    center = {c[0], c[1]};
    radius = c[2];
    return true;
  }
  return false;
}

bool contour_circle_detect(
  const cv::Mat & image, float exp_radius, cv::Point2f & center, float & radius)
{
  cv::Mat edges;
  cv::GaussianBlur(image, image, cv::Size(3, 3), 0);
  cv::Canny(image, edges, 15, 45);
  std::vector<std::vector<cv::Point>> contours;

  cv::findContours(edges, contours, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);

  // 将球心转换到 ROI 坐标系
  const float cx = image.cols * 0.5;
  const float cy = image.rows * 0.5;

  const float r_min = exp_radius * 0.8f;
  const float r_max = exp_radius * 1.2f;

  std::vector<cv::Point> points;

  for (const auto & contour : contours) {
    for (const auto & p : contour) {
      const float dx = p.x - cx;
      const float dy = p.y - cy;
      const float dist2 = dx * dx + dy * dy;

      if (dist2 >= r_min * r_min && dist2 <= r_max * r_max) {
        points.push_back(p);
      }
    }
  }

  return fit_circle(points, center, radius);
}

bool yolo_circle_detect(
  const cv::Mat & image, float exp_radius, cv::Point2f & center, float & radius,
  PpDetector & detector)
{
  std::vector<PpDetection> results = detector.detect(image);
  if (!results.empty()) {
    PpDetection & d = results[0];
    center = {d.x, d.y};
    radius = d.r;
    return true;
  }
  return false;
}

void detect_test()
{
  HikCamera camera(20, 10.0f);
  TensorrtBackend backend("./assets/best.onnx");
  PpDetector detector(backend);

  CameraParams camParams;
  iris::load<CameraParams>("./configs/camera2.yaml", camParams, "camera_params");

  while (true) {
    ImageStamped imgst = camera.read();
    cv::Mat & img = imgst.image;

    std::vector<PpDetection> results = detector.detect(img);
    if (!results.empty()) {
      PpDetection & d = results[0];

      float r = d.r * 1.5f;
      cv::Rect rect(cvFloor(d.x - r), cvFloor(d.y - r), cvCeil(2 * r), cvCeil(2 * r));

      rect &= cv::Rect(0, 0, img.cols, img.rows);

      if (!rect.empty()) {
        cv::Mat roi = img(rect);
        cv::Mat gray;
        cv::cvtColor(roi, gray, cv::COLOR_BGR2GRAY);

        cv::Point2f center;
        float radius;

        if (yolo_circle_detect(roi, d.r, center, radius, detector)) {
          // 转换回原始图像坐标
          center.x += rect.x;
          center.y += rect.y;

          if (radius > 0.9 * d.r && radius < 1.1 * d.r) {
            float rate = 1;
            d.x = rate * d.x + (1 - rate) * center.x;
            d.y = rate * d.y + (1 - rate) * center.y;
            d.r = rate * d.r + (1 - rate) * radius;
          }
        }
      }

      cv::rectangle(img, rect, cv::Scalar(255, 0, 0), 1);
      cv::circle(img, cv::Point(d.x, d.y), d.r, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
      cv::Vec3d positionCam =
        img2cam(d.x, d.y, d.r, 0.02, camParams.camera_matrix, camParams.dist_coeffs);

      for (int i = 0; i < 3; ++i) {
        cv::putText(
          img, cv::format("%c: %8.3f m", 'X' + i, positionCam[i]), cv::Point(20, 35 + i * 30),
          cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
      }
    }

    cv::imshow("Hikvision Camera", img);
    if (cv::waitKey(1) == 27) break;
  }
}

void calibrate()
{
  iris::HikCamera camera(20, 10.0f);
  iris::CameraCalibrator calibrator(camera, cv::Size(11, 8), 15);
  auto camParams = calibrator.calibrate();
  iris::save("./configs/camera2.yaml", camParams, "camera_params");
}

void tag_test()
{
  HikCamera camera(20, 10.0f);
  while (true) {
    auto dictionary = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_APRILTAG_36h11);
    cv::aruco::DetectorParameters params;

    params.cornerRefinementMethod = cv::aruco::CORNER_REFINE_SUBPIX;
    params.cornerRefinementWinSize = 5;
    params.cornerRefinementMaxIterations = 30;
    params.cornerRefinementMinAccuracy = 0.01;

    cv::aruco::ArucoDetector detector(dictionary, params);

    while (true) {
      ImageStamped imgst = camera.read();
      cv::Mat & img = imgst.image;

      std::vector<int> ids;
      std::vector<std::vector<cv::Point2f>> corners;

      detector.detectMarkers(img, corners, ids);
      cv::aruco::drawDetectedMarkers(img, corners, ids);
      cv::imshow("Hikvision Camera", img);
      if (cv::waitKey(1) == 27) break;
    }
  }
}

void get_tag(int id)
{
  auto dictionary = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_APRILTAG_36h11);
  cv::Mat marker;
  cv::aruco::generateImageMarker(
    dictionary,
    id,   // 标签ID
    600,  // 图像边长 (px)
    marker,
    1  // 黑色边框位宽
  );

  cv::copyMakeBorder(marker, marker, 100, 100, 100, 100, cv::BORDER_CONSTANT, cv::Scalar(255));
  std::string name = "tag_";
  name += std::to_string(id);
  name += ".png";
  cv::imwrite(name, marker);
}

void vector_test()
{
  vtb::Vector3f a(2.27908, 3.5, 6.7906);
  vtb::Vector3f b = {4, 5, 6.908};
  std::cout << a.x * b << "\n";
  std::cout << a.x << "\n";
  std::cout << b << "\n";
}

int main()
{
  detect_test();
  return 0;
}