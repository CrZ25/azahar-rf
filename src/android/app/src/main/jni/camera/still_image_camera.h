// Copyright 2020-2024 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <jni.h>
#include "common/common_types.h"
#include "core/frontend/camera/factory.h"
#include "core/frontend/camera/interface.h"
#include "core/hle/service/cam/cam.h"
#include "jni/id_cache.h"

namespace Camera::StillImage {

/**
 * A camera that gives one picture of the user's, chosen in the system's picture chooser. It is
 * what a camera setting of "image" makes, and what the device's own cameras fall back to where
 * the device has none (NDK::Factory::Create).
 *
 * The picture is asked for when a capture starts and none has been chosen yet, not when the
 * camera is made: a game makes all three cameras as it starts the camera driver, which it may
 * do while it loads, with no capture to follow (Ridge Racer 3D, a second after its start), and
 * on a device without a camera that opened the chooser over the game as it began. The choice
 * holds for all cameras of this kind until the last of them is gone (the game ends the driver);
 * leaving the chooser without a picture is a choice too, and the camera then gives black
 * frames. (Left that way the chooser used to answer nothing at all, and the emulation thread,
 * which waits for the answer, stood still for good: the game seemed to stop as it loaded.)
 */
class Interface final : public CameraInterface {
public:
    explicit Interface(const Service::CAM::Flip& flip);
    ~Interface();
    void StartCapture() override;
    void StopCapture() override {};
    void SetResolution(const Service::CAM::Resolution& resolution) override;
    void SetFlip(Service::CAM::Flip flip) override;
    void SetEffect(Service::CAM::Effect effect) override {};
    void SetFormat(Service::CAM::OutputFormat format) override;
    void SetFrameRate(Service::CAM::FrameRate frame_rate) override {};
    std::vector<u16> ReceiveFrame() override;
    bool IsPreviewAvailable() override;

private:
    /// The picture's path, once one is chosen
    SharedGlobalRef<jstring> path;
    Service::CAM::Resolution resolution{};

    // Flipping parameters. mirror = horizontal, invert = vertical.
    bool base_mirror{};
    bool base_invert{};
    bool mirror{};
    bool invert{};

    Service::CAM::OutputFormat format{Service::CAM::OutputFormat::YUV422};
    std::vector<u16> image; // Data fetched from the frontend
    bool opened{};          // Whether the camera was successfully opened
};

class Factory final : public CameraFactory {
public:
    std::unique_ptr<CameraInterface> Create(const std::string& config,
                                            const Service::CAM::Flip& flip) override;

private:
    /// The picture for a capture that is about to start: the one chosen before, or the user's
    /// choice now (the chooser opens, and this waits for it). Null where the user chose none,
    /// which is not asked again while a camera of this kind is there.
    static SharedGlobalRef<jstring> PathForCapture();

    /// The path chosen, for the cameras made after it
    static SharedGlobalRef<jstring> last_path;
    /// The user left the chooser without a picture
    static bool declined;
    /// How many cameras of this kind there are: with the last one gone the choice is forgotten
    static int cameras;

    friend class Interface;
};

void InitJNI(JNIEnv* env);
void CleanupJNI(JNIEnv* env);

} // namespace Camera::StillImage
