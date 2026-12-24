#include <opencv2/opencv.hpp>

#include "img2cam.hpp"
#include "iris/iris.hpp"
#include "pp_detector.hpp"
#include "table_locate.hpp"
#include "vertebra.hpp"

using namespace iris;

LocateConfig get_locate_config()
{
  LocateConfig config;
  config.table_width = 1.525f;
  config.table_height = 1.370f;
  config.tag_size = 0.060f;
  config.tag_padding = 0.010f;
  config.tag_dict = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_APRILTAG_36h11);
  return config;
}

void detect_test()
{
  HikCamera camera(20, 10.0f);
  TensorrtBackend backend("./assets/best.engine");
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
        std::vector<PpDetection> results = detector.detect(roi);
        if (!results.empty()) {
          d = results[0];
          d.x += rect.x;
          d.y += rect.y;
        }
      }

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

void locate_table_test()
{
  iris::HikCamera camera(20, 10.0f);
  LocateConfig config = get_locate_config();

  CameraParams camParams;
  iris::load<CameraParams>("./configs/camera2.yaml", camParams, "camera_params");

  cv::aruco::DetectorParameters params;
  params.cornerRefinementMethod = cv::aruco::CORNER_REFINE_SUBPIX;
  params.cornerRefinementWinSize = 5;
  params.cornerRefinementMaxIterations = 30;
  params.cornerRefinementMinAccuracy = 0.01;
  cv::aruco::ArucoDetector detector(config.tag_dict, params);

  while (true) {
    ImageStamped imgst = camera.read();
    cv::Mat & img = imgst.image;

    std::vector<int> ids;
    std::vector<std::vector<cv::Point2f>> corners;

    detector.detectMarkers(img, corners, ids);
    cv::aruco::drawDetectedMarkers(img, corners, ids);

    cv::Vec3d rvec, tvec;
    if (locate_table(ids, corners, camParams, config, rvec, tvec)) {
      cv::drawFrameAxes(img, camParams.camera_matrix, camParams.dist_coeffs, rvec, tvec, 0.3f);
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

int main()
{
  detect_test();
  return 0;
}