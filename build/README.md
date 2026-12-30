# Build Scripts

Эти скрипты используются для локальной сборки проекта Thunder Engine с помощью CMake.

## Скрипты сборки

### build-win.sh
Сборка для Windows (MSVC 2022, x64).

**Требования:**
- CMake 3.10+
- Ninja
- Visual Studio 2022

**Использование:**
```bash
./build/build-win.sh
```

**Результат:** `release/install-root/`

---

### build-osx.sh
Сборка для macOS (arm64).

**Требования:**
- CMake 3.10+
- Xcode Command Line Tools
- Homebrew
- OpenSSL (устанавливается автоматически)

**Использование:**
```bash
./build/build-osx.sh
```

**Результат:** `release/install-root/`

---

### build-android.sh
Сборка для Android (arm64-v8a, armeabi-v7a, x86_64, x86).

**Требования:**
- CMake 3.10+
- Ninja
- Android NDK

**Переменные окружения:**
- `ANDROID_NDK_HOME` - путь к Android NDK (опционально, по умолчанию `$HOME/Android/Sdk/ndk-bundle`)

**Использование:**
```bash
./build/build-android.sh
```

**Результат:** `release/install-root/`

---

## Вспомогательные скрипты

### generate-resources.sh
Генерирует ресурсы проекта из .trc файлов menggunakan Builder.

**Требования:**
- Собранный проект (Builder.exe должен существовать в `release/install-root/`)

**Использование:**
```bash
./build/generate-resources.sh
```

---

### update-api.sh
Обновляет API документацию с помощью qdoc.

**Использование:**
```bash
./build/update-api.sh
```

---

### update-translations.sh
Обновляет файлы переводов (.ts) на основе строк из исходного кода.

**Использование:**
```bash
./build/update-translations.sh
```

---

## CI/CD

Скрипты сборки локально соответствуют workflow в `.github/workflows/main.yml`.

Для CI/CD используются те же команды CMake, что и в локальных скриптах.
