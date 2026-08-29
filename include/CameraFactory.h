// ===================================================================
//  CameraFactory.h — Factory Pattern for camera drivers.
//
//  The network task owns exactly one driver at a time as a
//  std::unique_ptr<ActionCamera>; switching cameras (BtnB) destroys
//  the old driver (virtual dtor releases its sockets) and constructs
//  the next one. No driver instance ever exists on Core 1.
// ===================================================================
#pragma once

#include <memory>

#include "ActionCamera.h"

namespace factory {

// Heap-constructs the driver for `model`. Returns nullptr only for
// the CameraModel::Count sentinel (programming error).
std::unique_ptr<ActionCamera> create(CameraModel model);

// BtnB cycle order: GoPro -> Insta360 -> DJI -> SJCAM -> GoPro ...
CameraModel next(CameraModel current);

}  // namespace factory
