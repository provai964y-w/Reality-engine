#include <android/log.h>
#include <android/native_activity.h>
#include <android/native_window.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace {

constexpr char kLogTag[] = "HelloWorld";
constexpr char kMessage[] = "hello world";
constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;

const std::uint8_t* glyph_for(char character) {
    static constexpr std::uint8_t h[] = {16, 16, 22, 25, 17, 17, 17};
    static constexpr std::uint8_t e[] = {0, 14, 17, 31, 16, 17, 14};
    static constexpr std::uint8_t l[] = {12, 4, 4, 4, 4, 4, 14};
    static constexpr std::uint8_t o[] = {14, 17, 17, 17, 17, 17, 14};
    static constexpr std::uint8_t w[] = {17, 17, 17, 21, 21, 21, 10};
    static constexpr std::uint8_t r[] = {0, 22, 25, 16, 16, 16, 16};
    static constexpr std::uint8_t d[] = {1, 1, 13, 19, 17, 17, 15};

    switch (character) {
        case 'h': return h;
        case 'e': return e;
        case 'l': return l;
        case 'o': return o;
        case 'w': return w;
        case 'r': return r;
        case 'd': return d;
        default: return nullptr;
    }
}

void draw_message(ANativeWindow* window) {
    if (ANativeWindow_setBuffersGeometry(
            window, 0, 0, WINDOW_FORMAT_RGBA_8888) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, kLogTag,
                            "Could not set the window pixel format");
        return;
    }

    ANativeWindow_Buffer buffer{};
    if (ANativeWindow_lock(window, &buffer, nullptr) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, kLogTag,
                            "Could not lock the native window");
        return;
    }

    auto* pixels = static_cast<std::uint32_t*>(buffer.bits);
    for (int y = 0; y < buffer.height; ++y) {
        std::fill_n(pixels + y * buffer.stride, buffer.width, 0xff101820);
    }

    const int scale =
        std::max(1, std::min(buffer.width / 70, buffer.height / 9));
    const int message_width =
        (static_cast<int>(std::strlen(kMessage)) * 6 - 1) * scale;
    const int origin_x = (buffer.width - message_width) / 2;
    const int origin_y = (buffer.height - kGlyphHeight * scale) / 2;

    for (int index = 0; kMessage[index] != '\0'; ++index) {
        const std::uint8_t* glyph = glyph_for(kMessage[index]);
        if (glyph == nullptr) {
            continue;
        }

        const int glyph_x = origin_x + index * 6 * scale;
        for (int row = 0; row < kGlyphHeight; ++row) {
            for (int column = 0; column < kGlyphWidth; ++column) {
                if ((glyph[row] & (1u << (kGlyphWidth - column - 1))) == 0) {
                    continue;
                }

                for (int dy = 0; dy < scale; ++dy) {
                    const int y = origin_y + row * scale + dy;
                    if (y < 0 || y >= buffer.height) {
                        continue;
                    }
                    for (int dx = 0; dx < scale; ++dx) {
                        const int x = glyph_x + column * scale + dx;
                        if (x >= 0 && x < buffer.width) {
                            pixels[y * buffer.stride + x] = 0xffffffff;
                        }
                    }
                }
            }
        }
    }

    if (ANativeWindow_unlockAndPost(window) != 0) {
        __android_log_print(ANDROID_LOG_ERROR, kLogTag,
                            "Could not present the native window");
    }
}

void on_window_created(ANativeActivity*, ANativeWindow* window) {
    draw_message(window);
}

void on_window_resized(ANativeActivity*, ANativeWindow* window) {
    draw_message(window);
}

void on_window_redraw_needed(ANativeActivity*, ANativeWindow* window) {
    draw_message(window);
}

}  // namespace

extern "C" void ANativeActivity_onCreate(ANativeActivity* activity,
                                         void*, std::size_t) {
    activity->callbacks->onNativeWindowCreated = on_window_created;
    activity->callbacks->onNativeWindowResized = on_window_resized;
    activity->callbacks->onNativeWindowRedrawNeeded = on_window_redraw_needed;
}
