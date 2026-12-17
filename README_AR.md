# XOVR Audio — VST3 (C++ / JUCE • Windows ARM64)

بلجن **VST3** خفيف جدًا ومخصص لأجهزة **Microsoft SQ1 / RAM محدودة**، بدون ظلال أو أنيميشن أو مكتبات ثقيلة.

## الفلاتر الموجودة في شاشة واحدة (12 مقبض)
- **الصف الأول (Tone & Filters):** `HPF`، `LOW SHELF`، `MID BELL`، `MID Q`، `HIGH SHELF`، `LPF`
- **الصف الثاني (Crossover & Dynamics):** `XOVR FREQ`، `LO/HI BAL` (Linkwitz-Riley 24 dB/oct)، `COMP`، `DRIVE`، `WIDTH` (Mid/Side)، `OUTPUT`
- **تحكم علوي:** قوائم Presets (`FLAT` / `WARM` / `VOCAL` / `BASS` / `AIR` / `MASTER`) + `BYPASS` + `LIMIT` + `RESET`.

## أسهل طريقة للحصول على ملف `.vst3` (بدون تثبيت برامج ثقيلة على جهازك!)
1. أنشئ حسابًا/مستودعًا جديدًا (Repository) على **GitHub**.
2. ارفع كل الملفات الموجودة هنا (بما فيها فولدر `.github`).
3. ادخل على تبويب **Actions** في GitHub، وشغّل **Build XOVR Audio VST3 (Windows ARM64)**.
4. بعد دقائق، نزّل ملف `XOVR-Audio-VST3-Windows-ARM64` وفك ضغطه، وحط مجلد **`XOVR Audio.vst3`** جوه:
   `C:\Program Files\Common Files\VST3\`
5. افتح برنامج الصوت (DAW) واعمل **Rescan Plugins** هيظهرلك باسم **XOVR Audio**.

## البناء المحلي (اختياري لو عندك Visual Studio + CMake)
```cmd
cmake -B build -G "Visual Studio 17 2022" -A ARM64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target XOVRAudio_VST3 --parallel
```
