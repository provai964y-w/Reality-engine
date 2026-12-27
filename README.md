# Reality-engine

3D viewport and Dear ImGui control panel library (`libreality_viewport.so`).

## C++ Hello World Android app

The `android/` directory contains a native Android app whose screen is drawn in
C++ using `NativeActivity` and the Android NDK. It contains no Java or Kotlin
app code.

Open `android/` in Android Studio with Android SDK 35, NDK 26.1.10909125, and
CMake 3.22.1 installed, or build a debug APK with Gradle 8.7 or newer:

```sh
gradle -p android assembleDebug
```

The APK is written to
`android/app/build/outputs/apk/debug/app-debug.apk`.
