# Build Status (Mobile3DRecon Studio & Educational CV Laboratory)

## Last Verified Build Configuration

- **Target Level**: Android debug compilation (APK)
- **Exact Gradle Command**: `gradle :app:assembleDebug`
- **Output Status**: `SUCCESS`
- **Build Timestamp (UTC)**: `2026-07-12T17:58:17Z`
- **Working Directory**: `/` (Local applet workspace)
- **Output Artifact Path**: `app/build/outputs/apk/debug/app-debug.apk`
- **APK SHA-256**: `5e03168031d87301a5c8dc7edf8448d1ff9de6af2d59a30496fe4915966d9b18`
- **APK Size (Bytes)**: `30,397,818 bytes` (approx 30.4 MB)

## Environment & Build Versions

- **Git Branch**: `N/A` (Local workspace built from ZIP archive)
- **Git Commit Hash**: `N/A` (No Git repository initialized in this builder environment)
- **Gradle Version**: `9.3.1`
- **Android Gradle Plugin Version**: `9.1.1`
- **JDK / Launcher JVM Version**: `21.0.11` (Eclipse Adoptium 21.0.11+10-LTS)
- **compileSdk**: `36` (minorApiLevel = 1)
- **minSdk**: `24`
- **targetSdk**: `36`
- **Emulator / Device Installation**: Automatically uploaded, installed, and package-verified by the AI Studio build streaming system inside the web applet environment.
- **Physical Device / Emulator Verification**: `UNVERIFIED` on dedicated physical host models; verified solely via headless emulator streaming package install.
- **Project Type**: Kotlin & Jetpack Compose Android Applet with Native NDK C++20 Core
- **Workspace State**: `CLEAN` (All changes compiled and tracked in metadata)

## SHA-256 Command and Output

```text
$ sha256sum app/build/outputs/apk/debug/app-debug.apk
5e03168031d87301a5c8dc7edf8448d1ff9de6af2d59a30496fe4915966d9b18  app/build/outputs/apk/debug/app-debug.apk
```

## Gradle Build Log Reference

```text
Calculating task graph as configuration cache cannot be reused because file 'app/build.gradle.kts' has changed.
> Task :app:preBuild UP-TO-DATE
...
> Task :app:configureCMakeDebug[arm64-v8a]
> Task :app:buildCMakeDebug[arm64-v8a]
> Task :app:compileDebugKotlin
> Task :app:compileDebugJavaWithJavac
> Task :app:dexBuilderDebug
> Task :app:mergeProjectDexDebug
> Task :app:packageDebug
> Task :app:assembleDebug
BUILD SUCCESSFUL in 6s
```
