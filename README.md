# SMW Android Widescreen Edition (0.1.0-alpha)
Native C reimplementation based on [Rinnegatamante/smw](https://github.com/Rinnegatamante/smw/tree/79e27c3618456c0ec832f7c6ea1aaf7ea34ea94d); original upstream [snesrev/smw](https://github.com/snesrev/smw). Not a SNES emulator when run with smw_assets.dat alone (native game logic, reference PPU/DSP). No ROM or game assets included. Preserve LICENSE.txt, including Opus notices.

## Build on Kali
Install JDK 17, git, curl, unzip and Android SDK command-line tools; set ANDROID_HOME. Accept SDK licenses yourself using sdkmanager --licenses. Run `bash android/build.sh`. Expected APK: android/app/build/outputs/apk/debug/app-debug.apk. Only ARM32. This initial code is uncompiled; report build-android.log.

## Test on Windows
Copy APK and android/Testar-SMW.ps1 to Windows. Use own compatible smw_assets.dat.
```powershell
powershell -ExecutionPolicy Bypass -File .\Testar-SMW.ps1 -Apk .\app-debug.apk -Assets .\smw_assets.dat -Mode Legacy -GLES 2
powershell -ExecutionPolicy Bypass -File .\Testar-SMW.ps1 -CollectOnly
```
Repeat with -Mode Wide, then -GLES 3. Collect before changing mode (CSV is overwritten each startup). App-specific storage: /sdcard/Android/data/br.r36sports.smw/files. Asset signature still checked. Baseline may have side bars. Wide = 398×224 preview, nearly 16:9 with tiny aspect-preserving borders; no full gameplay adaptation yet. Output GPU uses nearest sampling, not native 720p PPU rasterization. No native GPU timing yet. Debug APK only, no release signing. No claims of measured performance.
