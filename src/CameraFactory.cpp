#include "CameraFactory.h"

#include "cameras/GoProCam.h"
#include "cameras/GoProWiFiCam.h"
#include "cameras/Insta360Cam.h"
#include "cameras/DJICam.h"
#include "cameras/SJCAMCam.h"

namespace factory {

std::unique_ptr<ActionCamera> create(CameraModel model) {
    switch (model) {
        case CameraModel::GoPro:
            return std::unique_ptr<ActionCamera>(new GoProCam());
        case CameraModel::GoProWiFi:
            return std::unique_ptr<ActionCamera>(new GoProWiFiCam());
        case CameraModel::Insta360:
            return std::unique_ptr<ActionCamera>(new Insta360Cam());
        case CameraModel::DJI:
            return std::unique_ptr<ActionCamera>(new DJICam());
        case CameraModel::SJCAM:
            return std::unique_ptr<ActionCamera>(new SJCAMCam());
        case CameraModel::Count:
            break;
    }
    return nullptr;
}

CameraModel next(CameraModel current) {
    const uint8_t n = (static_cast<uint8_t>(current) + 1u) %
                      static_cast<uint8_t>(CameraModel::Count);
    return static_cast<CameraModel>(n);
}

}  // namespace factory
