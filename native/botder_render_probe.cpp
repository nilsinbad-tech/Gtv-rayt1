#include <jni.h>
#include <android/log.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

// Deliberately inert diagnostic bootstrap.
// This library does not inspect engine memory, intercept Vulkan, patch ELF
// relocations, read shader pointers, or modify rendering resources.
#define BOTDER_TAG "BOTDER_RENDER"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, BOTDER_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, BOTDER_TAG, __VA_ARGS__)

extern "C" JNIEXPORT jint JNICALL
Java_com_thegwchr_fuzzy_BOTDERNative_nativeInit(
    JNIEnv* env, jclass, jstring output_directory) {
    if (env == nullptr || output_directory == nullptr) return 0;

    const char* path = env->GetStringUTFChars(output_directory, nullptr);
    if (path == nullptr) return 0;

    if (mkdir(path, 0775) != 0 && errno != EEXIST) {
        LOGE("Cannot create diagnostic directory: %s", strerror(errno));
        env->ReleaseStringUTFChars(output_directory, path);
        return 0;
    }

    char status_path[4096];
    const int n = snprintf(status_path, sizeof(status_path),
                           "%s/botder_probe_status.txt", path);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(status_path)) {
        env->ReleaseStringUTFChars(output_directory, path);
        return 0;
    }

    FILE* status = fopen(status_path, "wb");
    if (status == nullptr) {
        LOGE("Cannot write diagnostic status file: %s", strerror(errno));
        env->ReleaseStringUTFChars(output_directory, path);
        return 0;
    }

    static const char report[] =
        "BOTDER_SAFE_DIAGNOSTIC=1\n"
        "VULKAN_INTERCEPTION=DISABLED\n"
        "ELF_RELOCATION_PATCHING=DISABLED\n"
        "SHADER_MEMORY_READS=DISABLED\n"
        "RENDERING_MODIFICATION=NONE\n";
    const size_t written = fwrite(report, 1, sizeof(report) - 1, status);
    const int close_result = fclose(status);
    LOGI("Safe diagnostic initialized; status bytes=%zu", written);

    env->ReleaseStringUTFChars(output_directory, path);
    return (written == sizeof(report) - 1 && close_result == 0) ? 1 : 0;
}
