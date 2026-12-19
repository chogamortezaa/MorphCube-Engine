# MorphCube Engine 0.1 — پایه C++ و Direct3D 11

این بسته یک اسکلت واقعی C++ برای شروع موتور ویندوزی MorphCube است؛ نمونه پایتون نیست.

## وضعیت فعلی
- پنجره اصلی Qt 6
- پنل Scene، Inspector و Output
- پنجره Viewport مبتنی بر Direct3D 11
- ساخت Swap Chain و پاک‌کردن صفحه با رندر Direct3D 11
- آماده‌سازی ساختار برای افزودن Renderer، Importer و Morph Animation

## هنوز پیاده‌سازی نشده
- بارگذاری GLB و FBX
- نمایش مش و متریال
- Shape Key / Morph Animation
- Timeline و اجرای بازی
- نصب‌کننده نهایی

## نیازمندی‌ها
- Windows 10 یا 11 نسخه 64 بیتی
- Visual Studio 2022 با Desktop development with C++
- Windows 10/11 SDK
- Qt 6.5 یا جدیدتر (MSVC 2022 64-bit)
- CMake 3.24 یا جدیدتر

## ساخت با CMake
از Developer PowerShell for VS 2022 در پوشه پروژه اجرا کنید:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Release
```

فایل خروجی معمولاً در این مسیر ساخته می‌شود:

```text
build/Release/MorphCube.exe
```

برای اجرای مستقل، وابستگی‌های Qt باید با `windeployqt` کنار برنامه کپی شوند. این مرحله و ساخت Installer در مرحله بسته‌بندی اضافه خواهد شد.

## نکته فنی
این نسخه اولین پایه رندر Direct3D 11 است و هنوز موتور بازی کامل یا نسخه قابل انتشار محسوب نمی‌شود.


## ساخت ابری و دریافت نصب‌کننده
1. یک مخزن عمومی (Public repository) در GitHub بسازید.
2. محتویات این پوشه را در مخزن بارگذاری کنید؛ فایل `.github/workflows/windows-build.yml` باید حفظ شود.
3. از زبانه Actions، گردش‌کار `Build MorphCube for Windows` را اجرا کنید.
4. پس از پایان موفق، در بخش Artifacts فایل `MorphCubeSetup-Windows-x64` را دانلود کنید.
5. داخل ZIP خروجی، `MorphCubeSetup.exe` قرار دارد.

توجه: اولین اجرای گردش‌کار ممکن است به علت دریافت Qt و Inno Setup چند دقیقه طول بکشد. خروجی فقط در صورت موفقیت کامپایل و بسته‌بندی ایجاد می‌شود.
