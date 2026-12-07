# Progresso — 0.1.0-alpha
- [x] Inspected Vita build, SDL loop, PPU windows, color math, sprite limits and asset loader.
- [x] Isolated branch from Vita commit 79e27c3618456c0ec832f7c6ea1aaf7ea34ea94d.
- [x] Fixed missing semicolon in non-Vita copy path.
- [x] Added Android Gradle/CMake, SDL2 pin, GLES presenter and two test scripts.
- [x] Implemented optional 398×224 PPU preview; background expansion is not camera/level extension.
- [ ] Compile APK in Kali with JDK 17 and Android SDK; resolve any compiler/linker errors.
- [ ] Real hardware tests: baseline then wide, GLES2 then GLES3.
- [ ] Audit sprite positions, tile streaming, camera, BG3 and masks; real widescreen gameplay.
- [ ] Decouple logic timing from swap; GPU query, context-loss recovery, HD compositor.
No APK built, installed or tested in the chat environment. Entire source inventory examined, detailed audit partial.
