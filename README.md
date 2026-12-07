# HOMM5 — конвейер моделей и анимаций

Конвертер ресурсов **Heroes of Might and Magic V** в файлы Blender: распаковка игры,
конвертация анимаций, сборка мешей и скелетов в SMD, итоговая упаковка в самодостаточные
`.blend` с текстурами и анимацией.

---

## 📁 Структура проекта

```
D:\workspace\3DMODELSHOMAM5\
├── programms\                  # вспомогательные программы
│   ├── homm5-editor-main\      # редактор карт (этап 2)
│   └── noesisv4474\            # Noesis — конвертер анимаций (этап 3)
├── src\                        # исходники конвейера (этап 3)
├── data-unpacked\              # распакованные ресурсы игры (создаёт редактор)
├── data-end\                   # результат: анимации, скелеты, геометрия, текстуры, звуки, текста
├── data-final\                 # готовые .blend (анимации, текстуры, геометрия)
```

---

## 🛠 Этап 1. Установка

| Что | Зачем | Откуда |
|---|---|---|
| **Blender 4.1+ LTS** | сборка `.blend` (этап 3) | [blender.org/download](https://www.blender.org/download/) |
| **Blender Source Tools** | импорт SMD в Blender (этап 3) | [developer.valvesoftware.com](https://developer.valvesoftware.com/wiki/Blender_Source_Tools) |
| **Node.js LTS** | запуск редактора карт (этап 2) | [nodejs.org](https://nodejs.org/) |
| **Qt 6.5+ (MinGW)** | сборка конвейера (этап 3) | Qt Online Installer |

### 1.1. Blender

Стандартная установка «Далее–Далее» — путь значения не имеет. Конвейер сам найдёт
Blender: сначала по константе `C_BLENDER_PATH` в `main.cpp`, затем по переменной
окружения `BLENDER_PATH`, затем в `C:\Program Files\Blender Foundation`.

> 💡 Blender в нестандартном месте? Впиши путь в константу `C_BLENDER_PATH`
> (в начале `main.cpp`) или задай `set BLENDER_PATH=D:\...\blender.exe`.

### 1.2. Blender Source Tools

Аддон для работы с форматами Valve (.smd) — **обязателен**: на нём стоит весь
этап импорта мешей, скелетов и анимаций.

1. Скачай архив со страницы аддона (ссылка в таблице выше).
2. Blender → `Edit → Preferences → Add-ons → Install…` → выбери архив → включи галочку.
3. Проверка: в поиске по аддонам набери `valve` — должен найтись **Blender Source Tools**.

> ⚠️ Аддон живёт в профиле пользователя, а не внутри Blender. После обновления
> Blender (4.5 → 4.6 → 5.0) его нужно один раз включить в новой версии.

### 1.3. Node.js

Нужен редактору карт (этап 2): `start-editor-dev.bat` поднимает dev-сервер на Node.
Ставь LTS-версию с nodejs.org, установка «Далее–Далее». Проверка: `node --version`.

### 1.4. Qt 6 (MinGW 64-bit)

Через Qt Online Installer выбери **Qt 6.5+ для MinGW 64-bit** — вместе с Qt Creator,
CMake и MinGW. Всё остальное (Noesis, headless-Blender) конвейер берёт из `programms\` —
дополнительно ничего ставить не нужно.

---

## 🗺 Этап 2. Редактор карт

Редактор распаковывает ресурсы игры в `data-unpacked` — это сырьё для конвейера.

**Запуск:**

```bat
D:\workspace\3DMODELSHOMAM5\programms\homm5-editor-main\start-editor-dev.bat
```

Батник сам проверит окружение и поднимет dev-сервер. Если ругнётся на отсутствие
`node` — вернись к этапу 1.3.

**Настройка (первый запуск):**

1. **Путь к игре** — папка с `HOMM5.exe` (обычно каталог из Steam:
   `C:\Program Files (x86)\Steam\steamapps\common\Epochs of Might and Magic 5`).
2. **Путь к распакованным данным** — `D:\workspace\3DMODELSHOMAM5\data-unpacked`.
   Указывай **абсолютный** путь, не относительный.

После настройки редактор автораспакует нужные ресурсы. Как только `data-unpacked`
наполнится — переходи к этапу 3.

---

## ⚙️ Этап 3. Конвейер

### Сборка

```bat
cd D:\workspace\3DMODELSHOMAM5\src
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
windeployqt build\untitled.exe
```

Или открой `CMakeLists.txt` в Qt Creator и собери по кнопке — Deployment
автоматически подхватит `windeployqt`.

### Запуск

```bat
D:\workspace\3DMODELSHOMAM5\src\build\Desktop_Qt_6_9_1_MinGW_64_bit-Release\untitled.exe D:\workspace\3DMODELSHOMAM5
```

Программа сама определит корень: если запущена из `src\`, `programms\` или любой
вложенной папки — поднимется по дереву до каталога с `data-unpacked`. Можно
запускать откуда угодно.

### Шаги конвейера

| # | Шаг | Что происходит |
|---|---|---|
| 1 | Распаковка | сканирование `data-unpacked`, сбор xdb-описателей существ |
| 2 | Анимации | Noesis конвертирует `.gr2` → `.smd` |
| 3 | Сшивка | склейка анимационных `.smd` в один `ANIMATION.smd` на модель |
| 4 | Модели | сборка `MODEL.smd` из GEOMETRY + SKELETON + текстур по xdb |
| 5 | Очистка | остаются только `MODEL*.smd`, `ANIMATION*.smd`, `TEXTURE*` |
| 6 | Blender | headless-Blender импортирует SMD через Source Tools, пакует все `.dds` в материал, сохраняет `.blend` |

После шага 6 папки групп `Model00N\` удаляются — на их месте остаётся один файл
`Model00N.blend`: меш, скелет, анимация и запакованные текстуры. Открывается
двойным кликом, внутри ничего докладывать не нужно.

### Результат

```
data-final\Footman\
├── Model001.blend         # самодостаточная модель
├── Model002.blend         # самодостаточная модель
└── ...
```

> 🔧 **Текстуры в материалах.** Каждый материал подключает свой Base Color по имени:
> `TEXTURE_001` ← `TEXTURE_001.dds`, `TEXTURE_002` ← `TEXTURE_002.dds` и т. д.
> Для безномерных файлов действует замена `TEXTURE` → `TEXTURE_001`.
