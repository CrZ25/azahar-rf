// Copyright 2020-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <mutex>
#include <android/bitmap.h>
#include <libyuv.h>
#include "common/logging/log.h"
#include "jni/camera/still_image_camera.h"

static jclass s_still_image_camera_helper_class;
static jmethodID s_open_file_picker;
static jmethodID s_load_image_from_file;

namespace Camera::StillImage {

void InitJNI(JNIEnv* env) {
    s_still_image_camera_helper_class = reinterpret_cast<jclass>(
        env->NewGlobalRef(env->FindClass("org/citra/citra_emu/camera/StillImageCameraHelper")));
    s_open_file_picker = env->GetStaticMethodID(s_still_image_camera_helper_class, "openFilePicker",
                                                "()Ljava/lang/String;");
    s_load_image_from_file =
        env->GetStaticMethodID(s_still_image_camera_helper_class, "loadImageFromFile",
                               "(Ljava/lang/String;II)Landroid/graphics/Bitmap;");
}

void CleanupJNI(JNIEnv* env) {
    env->DeleteGlobalRef(s_still_image_camera_helper_class);
}

namespace {
/// Guards the factory's choice (a capture may start on the thread of a capture task)
std::mutex choice_mutex;
} // Anonymous namespace

Interface::Interface(const Service::CAM::Flip& flip) {
    mirror = base_mirror =
        flip == Service::CAM::Flip::Horizontal || flip == Service::CAM::Flip::Reverse;
    invert = base_invert =
        flip == Service::CAM::Flip::Vertical || flip == Service::CAM::Flip::Reverse;
    std::scoped_lock lock{choice_mutex};
    Factory::cameras++;
    // (the picture another camera of this kind was given, if any)
    path = Factory::last_path;
}

Interface::~Interface() {
    std::scoped_lock lock{choice_mutex};
    if (--Factory::cameras == 0) {
        // The game is through with the camera: the next time it starts one, the user is asked
        // anew. (While one camera stands in for another, as when the driver is started again
        // or the settings change, the choice stays.)
        Factory::last_path.reset();
        Factory::declined = false;
    }
}

void Interface::StartCapture() {
    opened = false;
    image.clear();
    if (path == nullptr) {
        path = Factory::PathForCapture();
    }
    if (path == nullptr) {
        // No picture chosen: black frames (ReceiveFrame)
        return;
    }
    JNIEnv* env = IDCache::GetEnvForThread();
    jobject bitmap =
        env->CallStaticObjectMethod(s_still_image_camera_helper_class, s_load_image_from_file,
                                    path.get(), resolution.width, resolution.height);
    if (bitmap == nullptr) {
        LOG_ERROR(Frontend, "Could not load image from file");
        opened = false;
        return;
    }

    int ret;

#define BITMAP_CALL(func)                                                                          \
    ret = AndroidBitmap_##func;                                                                    \
    if (ret != ANDROID_BITMAP_RESULT_SUCCESS) {                                                    \
        LOG_ERROR(Frontend, #func " failed with code {}", ret);                                    \
        opened = false;                                                                            \
        return;                                                                                    \
    }

    AndroidBitmapInfo info;
    BITMAP_CALL(getInfo(env, bitmap, &info));
    ASSERT_MSG(info.format == AndroidBitmapFormat::ANDROID_BITMAP_FORMAT_RGBA_8888,
               "Bitmap format was incorrect");
    ASSERT_MSG(info.width == resolution.width && info.height == resolution.height,
               "Bitmap resolution was incorrect");

    void* raw_data;
    BITMAP_CALL(lockPixels(env, bitmap, &raw_data));
    std::vector<u8> data(info.height * info.stride);
    libyuv::ABGRToARGB(reinterpret_cast<u8*>(raw_data), info.stride, data.data(), info.stride,
                       info.width, info.height);
    BITMAP_CALL(unlockPixels(env, bitmap));

    if (mirror) {
        std::vector<u8> mirrored(data.size());
        libyuv::ARGBMirror(data.data(), info.stride, mirrored.data(), info.stride, info.width,
                           info.height);
        data.swap(mirrored);
    }

    image.resize(info.height * info.width);
    if (format == Service::CAM::OutputFormat::RGB565) {
        libyuv::ARGBToRGB565(data.data(), info.stride, reinterpret_cast<u8*>(image.data()),
                             info.width * 2, info.width, invert ? -info.height : info.height);
    } else {
        libyuv::ARGBToYUY2(data.data(), info.stride, reinterpret_cast<u8*>(image.data()),
                           info.width * 2, info.width, invert ? -info.height : info.height);
    }
    opened = true;

#undef BITMAP_CALL
}

void Interface::SetResolution(const Service::CAM::Resolution& resolution_) {
    resolution = resolution_;
}

void Interface::SetFlip(Service::CAM::Flip flip) {
    mirror = base_mirror ^
             (flip == Service::CAM::Flip::Horizontal || flip == Service::CAM::Flip::Reverse);
    invert =
        base_invert ^ (flip == Service::CAM::Flip::Vertical || flip == Service::CAM::Flip::Reverse);
}

void Interface::SetFormat(Service::CAM::OutputFormat format_) {
    format = format_;
}

std::vector<u16> Interface::ReceiveFrame() {
    if (image.empty()) {
        // No picture (none chosen, or it could not be read): a black frame of the size asked
        // for, as a blank camera gives (0x8000 twice is two black pixels in YUV422). The game
        // copies as many bytes as it asked for.
        return std::vector<u16>(std::size_t{resolution.width} * resolution.height,
                                format == Service::CAM::OutputFormat::RGB565 ? 0 : 0x8000);
    }
    return image;
}

bool Interface::IsPreviewAvailable() {
    return opened;
}

SharedGlobalRef<jstring> Factory::last_path{};
bool Factory::declined = false;
int Factory::cameras = 0;

SharedGlobalRef<jstring> Factory::PathForCapture() {
    {
        std::scoped_lock lock{choice_mutex};
        if (last_path != nullptr || declined) {
            return last_path;
        }
    }
    // The system's chooser opens over the game, and this thread waits for what the user does
    // there: a picture's path, or null where the chooser is left without one
    JNIEnv* env = IDCache::GetEnvForThread();
    jstring path = reinterpret_cast<jstring>(
        env->CallStaticObjectMethod(s_still_image_camera_helper_class, s_open_file_picker));
    std::scoped_lock lock{choice_mutex};
    if (path == nullptr) {
        LOG_INFO(Service_CAM, "No picture chosen for the camera: it gives black frames until the "
                              "game starts the camera anew");
        declined = true;
        return {};
    }
    last_path = NewSharedGlobalRef(path);
    return last_path;
}

std::unique_ptr<CameraInterface> Factory::Create(const std::string& config,
                                                 const Service::CAM::Flip& flip) {
    // (Nothing is asked of the user here: see Interface)
    return std::make_unique<Interface>(flip);
}

} // namespace Camera::StillImage
