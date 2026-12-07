#include <QCoreApplication>
#include <QtGlobal>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <QTextStream>
#include <QStringConverter>
#include <QStringList>
#include <QSet>
#include <QHash>
#include <QDataStream>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QVector>
#include <QByteArrayList>
#include <QDomDocument>
#include <QDomElement>
#include <QRegularExpression>
#include <QProcess>
#include <memory>
#include <algorithm>
#include <cstring>

// ============================================================
// Константы: корень и структура ресурсов
// ============================================================

static const QString C_DIR_ROOT_NAME   = QStringLiteral("3DMODELSHOMAM5");
static const QString C_DIR_UNPACKED    = QStringLiteral("data-unpacked");
static const QString C_DIR_END_DATA    = QStringLiteral("data-end");

static const QString C_PATH_CREATURES_XDB = QStringLiteral("/GameMechanics/RefTables/Creatures.xdb");

// ============================================================
// Константы: разбор xdb
// ============================================================

static const QString C_EXT_XDB         = QStringLiteral(".xdb");
static const QString C_EXT_WAV         = QStringLiteral(".wav");
static const QString C_EXT_GR2         = QStringLiteral(".gr2");
static const QString C_EXT_SMD         = QStringLiteral(".smd");
static const QString C_EXT_DDS         = QStringLiteral(".dds");
static const QString C_EXT_TXT         = QStringLiteral(".txt");
static const QString C_HREF_ATTR       = QStringLiteral("href");
static const QString C_HREF_CYCLE_ATTR = QStringLiteral("hrefCycle");
static const QString C_HREF_ATTR_PREFIX       = QStringLiteral("href=\"");
static const QString C_XPOINTER_MARK          = QStringLiteral("#xpointer(");
static const QString C_TAG_UID                = QStringLiteral("uid");
static const QString C_TAG_SRCNAME            = QStringLiteral("SrcName");
static const QString C_TAG_DESTNAME           = QStringLiteral("DestName");
static const QString C_RELATIVE_ESCAPE_PREFIX = QStringLiteral("..");
static const QString C_FULL_FILE_SUFFIX       = QStringLiteral("_full");
static const QString C_RECORD_ID_ATTR         = QStringLiteral("ObjectRecordID");

// Правила для файлов из bin при переносе в папку существа:
// имя файла не меняется, при отсутствии расширения дописывается
// указанное (bin-файлы лежат без расширений, оно восстанавливается
// по каталогу). Пути и имена остаются прежними.
struct BinExtensionRule {
    QString prefix;
    QString extension;
};

static const QVector<BinExtensionRule> C_BIN_EXTENSION_RULES = {
    { QStringLiteral("bin/Sounds/"),     C_EXT_WAV },
    { QStringLiteral("bin/Skeletons/"),  C_EXT_GR2 },
    { QStringLiteral("bin/animations/"), C_EXT_GR2 }
};

// ============================================================
// Константы: этап «дерево»
// ============================================================

static const QString C_DIR_TREE            = QStringLiteral("tree");
static const QString C_TREE_FILE_SUFFIX    = QStringLiteral("_tree");
static const QString C_TREE_NAME_SEPARATOR = QStringLiteral("+");
static const int C_TREE_INDENT_WIDTH       = 2;
static const int C_TREE_NUMBER_WIDTH       = 3; // ширина номера записи: 001+

static const int C_MAX_INLINE_DEPTH = 64;
static const int C_XML_SAVE_INDENT  = 4;

// Теги, образующие узлы-папки в печатном дереве. Список собран по
// фактической структуре существ: он полностью покрывает дерево
// существа, где не у всех узлов есть ObjectRecordID. При появлении
// новых объектных тегов — дописывать сюда.
static const QStringList C_FOLDER_TAGS = {
    QStringLiteral("Creature"),
    QStringLiteral("AdvMapMonsterShared"),
    QStringLiteral("Model"),
    QStringLiteral("Material"),
    QStringLiteral("Texture"),
    QStringLiteral("Skeleton"),
    QStringLiteral("Geometry"),
    QStringLiteral("AIGeometry"),
    QStringLiteral("AnimSet"),
    QStringLiteral("BasicSkelAnim"),
    QStringLiteral("Sound"),
    QStringLiteral("Effect"),
    QStringLiteral("ParticleInstance"),
    QStringLiteral("Particle"),
    QStringLiteral("ModelInstance"),
    QStringLiteral("Character"),
    QStringLiteral("CreatureVisual"),
    QStringLiteral("CreatureDamage"),
    QStringLiteral("Win3DObj")
};

// Признак: тег входит в список папковых (регистр не важен).
static bool isFolderTag(const QString &tagName)
{
    for (const QString &tag : C_FOLDER_TAGS) {
        if (tagName.compare(tag, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}


// ============================================================
// Константы: этап «модели» (data-final)
// ============================================================

static const QString C_DIR_FINAL         = QStringLiteral("data-final");
static const QString C_MODEL_FILE_PREFIX = QStringLiteral("Model");
static const QString C_GROUP_SEPARATOR   = QStringLiteral("+++");

static const QString C_GROUP_PREFIX_TEXTURE   = QStringLiteral("TEXTURE");
static const QString C_GROUP_PREFIX_SKELETON  = QStringLiteral("SKELETON");
static const QString C_GROUP_PREFIX_GEOMETRY  = QStringLiteral("GEOMETRY");
static const QString C_GROUP_PREFIX_ANIMATION = QStringLiteral("ANIMATION");

// Карта материалов группы: по строке на материал модели, строка —
// префикс первой (diffuse) текстуры материала. Пишется на этапе
// «модели», читается на этапе MODEL.smd, удаляется на этапе очистки.
static const QString C_FILE_MATERIAL_MAP = QStringLiteral("_materials.txt");

// ============================================================
// Константы: этап «Blender»: группа Model00N -> Model00N.blend
// ============================================================

// Путь к Blender: сначала константа, затем переменная окружения
// BLENDER_PATH, затем стандартные каталоги установки.
static const QString C_BLENDER_PATH     = QStringLiteral("D:/programms/Blender Foundation/Blender 4.5/blender.exe");
static const QString C_ENV_BLENDER_PATH = QStringLiteral("BLENDER_PATH");
static const QString C_EXT_BLEND        = QStringLiteral(".blend");

// Служебный Python-скрипт этапа: пишется в папку модели, вместе с ней удаляется.
static const QString C_FILE_BLEND_SCRIPT = QStringLiteral("_blend_build.py");

// Префиксы имён в очищенной группе: MODEL*.smd, ANIMATION*.smd, TEXTURE*.
static const QString C_PREFIX_MODEL_SMD     = QStringLiteral("MODEL");
static const QString C_PREFIX_ANIMATION_SMD = QStringLiteral("ANIMATION");

// Скрипт для blender --background: импорт SMD через Blender Source Tools
// (io_scene_valvesource), загрузка и пакование всех .dds папки с альфой
// STRAIGHT, ноды текстур в материалы (имя материала = имя diffuse-текстуры;
// для TEXTURE_001 без одноимённого файла — безномерный TEXTURE). Настройки
// BSDF под игровой рендер: Metallic = 0, Roughness = 0, IOR = 1, отсечение
// задних граней у всех материалов. Альфа подключается автоматически и только
// когда альфа-канал текстуры, сэмплированный в UV-зоне материала, выглядит
// как бинарная маска прозрачности (доля крайних пикселей >= 0.9): маски
// крыльев/перьев прорезаются, карты блеска и альфа чужих зон атласа
// прозрачность не включают. Диагностика альфы и списка мешей в лог,
// диапазон кадров по экшену арматуры, сохранение .blend.
// Аргументы после "--": MODEL.smd, ANIMATION.smd ("" если нет), выходной
// .blend, папка модели.
static const char *C_PY_BLEND_SCRIPT = R"py(
import bpy, os, sys
import addon_utils

argv = sys.argv[sys.argv.index("--") + 1:]
model_smd, anim_smd, out_blend, workdir = argv[0], argv[1], argv[2], argv[3]

def log(msg):
    print("PY_LOG:" + str(msg), flush=True)

bpy.ops.wm.read_factory_settings(use_empty=True)

try:
    addon_utils.enable("io_scene_valvesource", default_set=True, persistent=False)
    log("Valve Source Tools включен")
except Exception as e:
    log("ADDON_FAIL " + repr(e))

if not hasattr(bpy.ops.import_scene, "smd"):
    log("FATAL: оператор import_scene.smd не найден — проверь установку Blender Source Tools")
    sys.exit(1)

bpy.ops.import_scene.smd(filepath=model_smd)
log("MODEL импортирован")

arm = next((o for o in bpy.data.objects if o.type == 'ARMATURE'), None)
if arm is None:
    log("FATAL: арматура не найдена после импорта модели")
    sys.exit(1)

if anim_smd and os.path.exists(anim_smd):
    bpy.ops.object.select_all(action='DESELECT')
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.import_scene.smd(filepath=anim_smd)
    log("ANIMATION импортирован")
else:
    log("Анимации нет — сохраняем меш и скелет")

# Загрузка DDS: альфа STRAIGHT, пакование. АЛЬФА ПОДКЛЮЧАЕТСЯ У ВСЕХ
# ТЕКСТУР БЕЗ ИСКЛЮЧЕНИЙ — без анализа UV-зон и порогов.
tex_by_name = {}
if os.path.isdir(workdir):
    for name in sorted(os.listdir(workdir)):
        if name.lower().endswith(".dds"):
            try:
                img = bpy.data.images.load(os.path.join(workdir, name), check_existing=True)
                img.alpha_mode = 'STRAIGHT'
                if not img.packed_file:
                    img.pack()
                tex_by_name[os.path.splitext(name)[0]] = img
            except Exception as e:
                log("PACK_FAIL " + name + " " + repr(e))

for img in bpy.data.images:
    if img.source == 'FILE' and not img.packed_file:
        try: img.pack()
        except Exception: pass

def pick_image(mat_name):
    if mat_name in tex_by_name:
        return tex_by_name[mat_name]
    if mat_name == "TEXTURE_001" and "TEXTURE" in tex_by_name:
        return tex_by_name["TEXTURE"]
    return None

for mat in bpy.data.materials:
    if not mat.use_nodes:
        mat.use_nodes = True
    nt = mat.node_tree
    bsdf = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if bsdf is None:
        bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
        nt.links.new(bsdf.outputs['BSDF'], nt.nodes['Material Output'].inputs['Surface'])
    # Настройки под игровой рендер: без металла, без шероховатости, IOR = 1,
    # отсечение задних граней (изнанку тряпок не рисуем).
    bsdf.inputs['Metallic'].default_value = 0.0
    bsdf.inputs['Roughness'].default_value = 0.0
    bsdf.inputs['IOR'].default_value = 1.0
    try:
        mat.use_backface_culling = True
    except Exception:
        pass
    for node in list(nt.nodes):
        if node.type == 'TEX_IMAGE':
            nt.nodes.remove(node)

    chosen = pick_image(mat.name)
    chosen_node = None
    # АЛЬФА У ВСЕХ ТЕКСТУР БЕЗ ИСКЛЮЧЕНИЙ.
    for i, (base, img) in enumerate(sorted(tex_by_name.items())):
        node = nt.nodes.new('ShaderNodeTexImage')
        node.image = img
        node.name = "TEX_" + base
        node.location = (-600, 250 - i * 220)
        nt.links.new(node.outputs['Alpha'], bsdf.inputs['Alpha'])
        if img is chosen:
            nt.links.new(node.outputs['Color'], bsdf.inputs['Base Color'])
            chosen_node = node
            log("Материал " + mat.name + " -> " + base + " (Color + Alpha)")
        else:
            log("Материал " + mat.name + " -> " + base + " (Alpha подключена)")
    # Если в материале несколько текстур, вход Alpha у Principled один:
    # перемаркируем связью выбранную текстуру, чтобы альфа бралась именно с неё.
    if chosen_node is not None and len(tex_by_name) > 1:
        for lk in list(nt.links):
            if lk.to_node == bsdf and lk.to_socket.name == 'Alpha':
                nt.links.remove(lk)
        nt.links.new(chosen_node.outputs['Alpha'], bsdf.inputs['Alpha'])

    try:
        mat.blend_method = 'HASHED'
    except Exception:
        pass

# Диагностика: список мешей с материалами — по нему опознаём эффектные куски.
log("Меши модели:")
for o in bpy.data.objects:
    if o.type == 'MESH':
        mats = ", ".join(m.name for m in o.data.materials) or "нет"
        log("MESH %s | вершин %d | материалы: %s"
            % (o.name, len(o.data.vertices), mats))

sc = bpy.context.scene
if arm.animation_data and arm.animation_data.action:
    fr = arm.animation_data.action.frame_range
    if fr and fr[1] > fr[0]:
        sc.frame_start, sc.frame_end = int(fr[0]), int(fr[1])
        log("Диапазон кадров: " + str(sc.frame_start) + "-" + str(sc.frame_end))

bpy.ops.wm.save_as_mainfile(filepath=out_blend, compress=True)
print("BLEND_SAVED:" + out_blend, flush=True)
)py";

static const QString C_TAG_MODEL           = QStringLiteral("Model");
static const QString C_TAG_MODEL_INSTANCE  = QStringLiteral("ModelInstance");
static const QString C_TAG_ANIMSET         = QStringLiteral("AnimSet");
static const QString C_TAG_BASIC_SKEL_ANIM = QStringLiteral("BasicSkelAnim");
static const QString C_TAG_MATERIAL        = QStringLiteral("Material");
static const QString C_TAG_SKELETON        = QStringLiteral("Skeleton");
static const QString C_TAG_GEOMETRY        = QStringLiteral("Geometry");
static const QString C_TAG_AI_GEOMETRY     = QStringLiteral("AIGeometry");

// ============================================================
// Константы: конвертация анимаций (Noesis)
// ============================================================

static const QString C_DIR_PROGRAMMS       = QStringLiteral("programms");
static const QString C_DIR_NOESIS          = QStringLiteral("noesisv4474");
static const QString C_FILE_NOESIS         = QStringLiteral("Noesis.exe");
static const QString C_ARG_NOESIS_CONVERT  = QStringLiteral("?cmode");
static const QString C_ENV_NOESIS_MODE     = QStringLiteral("GR2_ANIM_MODE");
static const QString C_VALUE_NOESIS_MODE   = QStringLiteral("2");
static const QString C_ENV_NOESIS_TRACK    = QStringLiteral("GR2_ANIM_TRACK");
static const QString C_VALUE_NOESIS_TRACK  = QStringLiteral("0");
static const QString C_FILE_ANIM_SEQ       = QStringLiteral("Anim_mainsequence.smd");
static const QString C_FILTER_STALE_SMD    = QStringLiteral("*mainsequence*.smd");

// Каталоги анимаций в путях (скелеты из bin/Skeletons — тоже .gr2,
// но анимациями не считаются). Встречаются оба написания.
static const QString C_DIR_ANIMATIONS     = QStringLiteral("/bin/animations/");
static const QString C_DIR_ANIMATIONS_ALT = QStringLiteral("/bin/animation/");

// ============================================================
// Глобальное состояние
// ============================================================

static QString g_rootDir;
static QString g_unpackedRootDir;
static QString g_outputRootDir;
static QString g_finalRootDir;   // data-final в корне 3DMODELSHOMAM5

// Путь существа, обрабатываемого прямо сейчас, — для понятных сообщений в логе.
static QString g_currentCreaturePath;

// Суммарное число не сконвертированных анимаций за весь прогон.
static int g_conversionFailures = 0;

// Суммарное число не собранных MODEL.smd за весь прогон.
static int g_geometrySmdFailures = 0;

// Суммарное число не собранных .blend за весь прогон.
static int g_blendFailures = 0;


// ============================================================
// Мелкие хелперы
// ============================================================

// Признак пути с буквой диска: "C:/..."
static bool isDriveLetterPath(const QString &path)
{
    return path.length() > 1 && path.at(1) == QLatin1Char(':');
}

// Замена текста элемента: в QDomElement нет setText,
// текст — это дочерний текстовый узел, перезаписываем его целиком.
static void setElementText(QDomElement element, const QString &text)
{
    while (!element.firstChild().isNull()) {
        element.removeChild(element.firstChild());
    }
    element.appendChild(element.ownerDocument().createTextNode(text));
}

// Признак: текст непустой и уже обёрнут в кавычки.
static bool isQuoted(const QString &text)
{
    return text.length() >= 2
           && text.startsWith(QLatin1Char('"'))
           && text.endsWith(QLatin1Char('"'));
}

// Снимает кавычки, если текст обёрнут в них.
static QString unquote(const QString &text)
{
    return isQuoted(text) ? text.mid(1, text.length() - 2) : text;
}

static bool tagNameEquals(const QDomElement &element, const QString &tagName)
{
    return element.tagName().compare(tagName, Qt::CaseInsensitive) == 0;
}

// ============================================================
// Инициализация путей: поиск корня 3DMODELSHOMAM5 вверх по дереву каталогов
// ============================================================

static bool findProjectRootDir(QString &foundRootDir)
{
    const QStringList startPoints = {
        QCoreApplication::applicationDirPath(),
        QDir::currentPath()
    };

    for (const QString &startPoint : startPoints) {
        QDir currentDir(startPoint);
        while (true) {
            if (currentDir.dirName() == C_DIR_ROOT_NAME) {
                foundRootDir = currentDir.absolutePath();
                return true;
            }
            if (!currentDir.cdUp()) {
                break;
            }
        }
    }

    return false;
}

static bool initGlobalPaths()
{
    QString foundRootDir;
    if (!findProjectRootDir(foundRootDir)) {
        qCritical() << "Ошибка: корневая папка" << C_DIR_ROOT_NAME << "не найдена.";
        return false;
    }

    qCritical() << "Корень" << C_DIR_ROOT_NAME << "найден:" << foundRootDir;

    g_rootDir         = foundRootDir;
    g_unpackedRootDir = g_rootDir + QLatin1Char('/') + C_DIR_UNPACKED;
    g_outputRootDir   = g_rootDir + QLatin1Char('/') + C_DIR_END_DATA;
    g_finalRootDir    = g_rootDir + QLatin1Char('/') + C_DIR_FINAL;

    return true;
}

// ============================================================
// Резолв путей относительно корня data-unpacked
// ============================================================

// Абсолютный путь из любой формы записи: "C:/...", "/GameMechanics/..." или относительной.
static QString resolveFromUnpackedRoot(const QString &rawPath)
{
    if (isDriveLetterPath(rawPath)) {
        return QDir::cleanPath(rawPath);
    }
    if (rawPath.startsWith(QLatin1Char('/'))) {
        return QDir::cleanPath(g_unpackedRootDir + rawPath);
    }
    return QDir::cleanPath(g_unpackedRootDir + QLatin1Char('/') + rawPath);
}

// Абсолютный путь ссылки: корневые ссылки отсчитываются от data-unpacked,
// остальные — от каталога текущего файла.
static QString resolveHrefToAbsolutePath(const QString &baseDirPath, const QString &rawHref)
{
    if (rawHref.startsWith(QLatin1Char('/'))) {
        return QDir::cleanPath(g_unpackedRootDir + QLatin1Char('/') + rawHref);
    }
    return QDir::cleanPath(QFileInfo(baseDirPath, rawHref).absoluteFilePath());
}

// ============================================================
// Разбор href: путь + опциональный xpointer
// ============================================================

struct HrefReference {
    QString path;
    QString xpointer;
};

// Отделяет "#xpointer(...)" от пути к файлу, если он есть.
static HrefReference splitHref(const QString &href)
{
    HrefReference result;
    result.path = href;

    const int xpointerPos = href.indexOf(C_XPOINTER_MARK);
    if (xpointerPos < 0) {
        return result;
    }

    result.path = href.left(xpointerPos);

    const int closePos = href.lastIndexOf(QLatin1Char(')'));
    if (closePos > xpointerPos) {
        result.xpointer = href.mid(xpointerPos + C_XPOINTER_MARK.length(),
                                   closePos - xpointerPos - C_XPOINTER_MARK.length());
    }

    return result;
}

// Переписывает href в полный путь с диском (C:/...) — только если файл существует.
// Внутренние ссылки (#...), пути вне data-unpacked и несуществующие файлы не трогаем.
static QString absolutizeHrefValue(const QString &baseDirPath, const QString &href)
{
    if (href.isEmpty() || href.startsWith(QLatin1Char('#'))) {
        return href;
    }

    const HrefReference reference = splitHref(href);

    const QString absolutePath = resolveHrefToAbsolutePath(baseDirPath, reference.path);

    // Файла нет — оставляем исходную запись как есть.
    if (!QFileInfo::exists(absolutePath)) {
        return href;
    }

    const QString relativeToRoot = QDir(g_unpackedRootDir).relativeFilePath(absolutePath);
    if (relativeToRoot.startsWith(C_RELATIVE_ESCAPE_PREFIX)) {
        return href; // вне корня data-unpacked — не трогаем
    }

    return absolutePath + href.mid(reference.path.length());
}

// Вытаскивает из строки href="..." до указанного расширения включительно.
static bool extractHrefUpToExtension(const QString &line, const QString &extension, QString &extractedHref)
{
    const int hrefPos = line.indexOf(C_HREF_ATTR_PREFIX);
    if (hrefPos < 0) {
        return false;
    }

    const int hrefStart = hrefPos + C_HREF_ATTR_PREFIX.length();
    const int extensionPos = line.indexOf(extension, hrefStart);
    if (extensionPos < 0) {
        return false;
    }

    extractedHref = line.mid(hrefStart, extensionPos + extension.length() - hrefStart);
    return true;
}

// ============================================================
// Индекс uid: имя файла -> полный путь в data-unpacked
// ============================================================

static QHash<QString, QString> g_uidIndex; // ключ — имя файла в верхнем регистре

static void buildUidIndex()
{
    // Замечание: раньше здесь предполагался подкаталог bin, но индекс
    // строится по всему data-unpacked — это резервный поиск по имени файла.
    if (!QDir(g_unpackedRootDir).exists()) {
        qCritical() << "Предупреждение: корень распакованных данных не найден:" << g_unpackedRootDir;
        return;
    }

    QDirIterator iterator(g_unpackedRootDir, QDir::Files, QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString absolutePath = QDir::cleanPath(iterator.next());
        const QString key = QFileInfo(absolutePath).fileName().toUpper();
        if (!g_uidIndex.contains(key)) {
            g_uidIndex.insert(key, absolutePath);
        }
    }

    qCritical() << "Индекс uid собран:" << g_uidIndex.size() << "файлов в" << g_unpackedRootDir;
}

// uid содержит путь (обычно bin/Sounds/GUID, bin/animations/GUID и т. п.)
// или уже полный путь с диском. Резолвим от корня data-unpacked,
// проверяем существование, при неудаче ищем по имени файла в индексе.
// Успешно заменённые значения оборачиваются в кавычки: "C:/..."
static bool replaceUidWithFullPath(QDomElement element)
{
    QString rawValue = element.text().trimmed();
    if (rawValue.isEmpty()) {
        return false;
    }

    // Уже заменённый и обёрнутый в кавычки uid — пропускаем, замена идемпотентна.
    if (isQuoted(rawValue)) {
        return true;
    }

    const QString resolvedPath = resolveFromUnpackedRoot(rawValue);
    if (QFileInfo::exists(resolvedPath)) {
        setElementText(element, QStringLiteral("\"%1\"").arg(resolvedPath));
        return true;
    }

    // Резерв: ищем по имени файла в индексе (страхуемся от регистра и кривого префикса).
    const QString baseName = QFileInfo(resolvedPath).fileName().toUpper();
    const auto found = g_uidIndex.constFind(baseName);
    if (found != g_uidIndex.constEnd()) {
        setElementText(element, QStringLiteral("\"%1\"").arg(found.value()));
        return true;
    }

    qCritical() << "Предупреждение: uid не найден в data-unpacked:" << rawValue
                << "| родительский узел:" << element.parentNode().nodeName()
                << "| существо:" << g_currentCreaturePath;
    return false;
}

// ============================================================
// Кэш xdb-документов.
// Кэш хранит ПЕРВОНАЧАЛЬНЫЕ документы, его не модифицируем:
// все изменения делаются на глубоких копиях.
// ============================================================

struct XdbDocument {
    QDomDocument document;
    bool ok = false;
};

using XdbDocumentPtr = std::shared_ptr<XdbDocument>;

static QHash<QString, XdbDocumentPtr> g_xdbCache;

static XdbDocumentPtr loadXdbDocument(const QString &fullPath)
{
    const auto cached = g_xdbCache.constFind(fullPath);
    if (cached != g_xdbCache.constEnd()) {
        return cached.value();
    }

    XdbDocumentPtr loaded = std::make_shared<XdbDocument>();

    QFile file(fullPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть xdb:" << fullPath;
        g_xdbCache.insert(fullPath, loaded);
        return loaded;
    }

    // API Qt 6 (>= 6.5): setContent(QIODevice*, ParseResult*).
    // Для более старых Qt 6 — прежний вариант с out-параметрами.
    bool parseOk = false;
    QString errorMsg;
    int errorLine = 0;
    int errorColumn = 0;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const QDomDocument::ParseResult parseResult = loaded->document.setContent(&file);
    parseOk = static_cast<bool>(parseResult);
    errorMsg = parseResult.errorMessage;
    errorLine = parseResult.errorLine;
    errorColumn = parseResult.errorColumn;
#else
    parseOk = loaded->document.setContent(&file, &errorMsg, &errorLine, &errorColumn);
#endif
    file.close();

    loaded->ok = parseOk;
    if (!loaded->ok) {
        qCritical() << "Ошибка: некорректный xml:" << fullPath
                    << "| строка:" << errorLine
                    << "| колонка:" << errorColumn
                    << "|" << errorMsg;
    }

    g_xdbCache.insert(fullPath, loaded);
    return loaded;
}

// ============================================================
// Стек пути: цепочка файлов от корня существа до текущего документа.
// ============================================================

static QVector<QString> g_pathStack;

static QString buildCycleDescription(const QString &targetPath)
{
    const int cycleIndex = g_pathStack.indexOf(targetPath);
    if (cycleIndex < 0) {
        return targetPath;
    }

    QStringList chain;
    for (int i = cycleIndex; i < g_pathStack.size(); ++i) {
        chain.append(g_pathStack.at(i));
    }
    chain.append(targetPath);

    return chain.join(QStringLiteral(" -> "));
}

// ============================================================
// Поиск узла по xpointer (простые пути вида /Root/Sub/Sub[@attr='x'])
// ============================================================

static QDomElement findXpointerTarget(const QDomDocument &document, const QString &xpointer)
{
    if (xpointer.trimmed().isEmpty()) {
        return document.documentElement();
    }

    const QStringList segments = xpointer.split(QStringLiteral("/"), Qt::SkipEmptyParts);
    QDomElement current = document.documentElement();

    for (int i = 0; i < segments.size(); ++i) {
        QString segmentName = segments.at(i);
        const int bracketPos = segmentName.indexOf(QLatin1Char('['));
        if (bracketPos >= 0) {
            segmentName = segmentName.left(bracketPos);
        }

        if (i == 0) {
            if (current.tagName() != segmentName) {
                return QDomElement();
            }
            continue;
        }

        const QDomElement child = current.firstChildElement(segmentName);
        if (child.isNull()) {
            return QDomElement();
        }
        current = child;
    }

    return current;
}

// ============================================================
// Сшивка: вшивает ссылки на xdb внутрь документа
// и переписывает href в полные пути с диском.
// Работает ТОЛЬКО в памяти — файлы здесь не создаются.
//
// allowUnroll == true: при циклической ссылке разворачиваем ещё одну
// итерацию кольца. Внутри развёрнутой копии (allowUnroll == false)
// циклы помечаются hrefCycle.
// ============================================================

// Вшивает содержимое целевого узла вместо элемента-ссылки.
static void replaceElementWithImport(QDomElement &linkElement, const QDomElement &targetElement)
{
    QDomDocument currentDocument = linkElement.ownerDocument();
    QDomNode importedNode = currentDocument.importNode(targetElement.cloneNode(true), true);

    QDomNode parentNode = linkElement.parentNode();
    parentNode.insertBefore(importedNode, linkElement);
    parentNode.removeChild(linkElement);
}

// Рекурсивный обход uid-элементов в поддереве: заменяет содержимое
// всех uid-тегов на полные пути. Функция идемпотентна: повторный
// проход по уже заменённому пути ничего не портит.
static void replaceUidElementsRecursively(QDomElement parentElement)
{
    if (tagNameEquals(parentElement, C_TAG_UID)) {
        replaceUidWithFullPath(parentElement);
        return;
    }

    for (QDomElement child = parentElement.firstChildElement();
         !child.isNull();
         child = child.nextSiblingElement())
    {
        replaceUidElementsRecursively(child);
    }
}

// Рекурсивный обход SrcName-элементов: непустое содержимое оборачивается
// в кавычки. Функция идемпотентна: уже обёрнутые значения не трогаем.
static void wrapSrcNameElementsRecursively(QDomElement parentElement)
{
    if (tagNameEquals(parentElement, C_TAG_SRCNAME)) {
        const QString rawValue = parentElement.text().trimmed();
        if (!rawValue.isEmpty() && !isQuoted(rawValue)) {
            setElementText(parentElement, QStringLiteral("\"%1\"").arg(rawValue));
        }
        return;
    }

    for (QDomElement child = parentElement.firstChildElement();
         !child.isNull();
         child = child.nextSiblingElement())
    {
        wrapSrcNameElementsRecursively(child);
    }
}

static void inlineXdbReferencesRecursively(QDomElement parentElement,
                                           const QString &currentFilePath,
                                           QSet<QString> visiting,
                                           int depth,
                                           bool allowUnroll)
{
    if (depth > C_MAX_INLINE_DEPTH) {
        qCritical() << "Предупреждение: слишком глубокая вложенность ссылок, остановка на глубине" << depth;
        return;
    }

    const QString baseDirPath = QFileInfo(currentFilePath).absolutePath();

    const bool pushedOnStack = g_pathStack.isEmpty() || g_pathStack.back() != currentFilePath;
    if (pushedOnStack) {
        g_pathStack.push_back(currentFilePath);
    }

    QList<QDomElement> children;
    for (QDomNode node = parentElement.firstChild(); !node.isNull(); node = node.nextSibling()) {
        if (node.isElement()) {
            children.push_back(node.toElement());
        }
    }

    for (QDomElement child : children) {
        // uid -> полный путь к файлу в data-unpacked
        if (tagNameEquals(child, C_TAG_UID)) {
            replaceUidWithFullPath(child);
            continue;
        }

        QString href = child.attribute(C_HREF_ATTR);
        if (href.isEmpty()) {
            inlineXdbReferencesRecursively(child, currentFilePath, visiting, depth + 1, allowUnroll);
            continue;
        }

        href = absolutizeHrefValue(baseDirPath, href);
        child.setAttribute(C_HREF_ATTR, href);

        const HrefReference reference = splitHref(href);

        // Ссылки на dds/txt и прочее не вшиваем, но детей обходим.
        if (!reference.path.endsWith(C_EXT_XDB, Qt::CaseInsensitive)) {
            inlineXdbReferencesRecursively(child, currentFilePath, visiting, depth + 1, allowUnroll);
            continue;
        }

        const QString targetPath = resolveHrefToAbsolutePath(baseDirPath, reference.path);

        // Файла по ссылке нет — оставляем href в исходном виде, не вшиваем.
        if (!QFileInfo::exists(targetPath)) {
            qCritical() << "Предупреждение: файл по ссылке не существует, оставлена как есть:"
                        << href << "в" << baseDirPath;
            continue;
        }

        // Циклическая ссылка: либо разворачиваем ещё одну итерацию кольца,
        // либо помечаем hrefCycle и оставляем как есть.
        if (visiting.contains(targetPath)) {
            const XdbDocumentPtr target = loadXdbDocument(targetPath);
            const QDomElement targetNode = target->ok
                                               ? findXpointerTarget(target->document, reference.xpointer)
                                               : QDomElement();

            if (allowUnroll && !targetNode.isNull()) {
                QDomElement importedElement = targetNode.cloneNode(true).toElement();
                importedElement.setAttribute(C_HREF_CYCLE_ATTR, buildCycleDescription(targetPath));

                replaceElementWithImport(child, importedElement);

                qCritical() << "Цикл: развёрнут повторный заход в файл, кольцо замыкается на:" << targetPath;

                // Внутри копии дочищаем uid и оставшиеся циклы, дальше не разворачиваем.
                inlineXdbReferencesRecursively(importedElement, targetPath, visiting, depth + 1, false);
                continue;
            }

            qCritical() << "Предупреждение: циклическая ссылка, оставлена как есть:"
                        << href << "в" << baseDirPath;
            if (!child.hasAttribute(C_HREF_CYCLE_ATTR)) {
                child.setAttribute(C_HREF_CYCLE_ATTR, buildCycleDescription(targetPath));
            }
            continue;
        }

        const XdbDocumentPtr target = loadXdbDocument(targetPath);
        if (!target->ok) {
            qCritical() << "Предупреждение: не удалось загрузить ссылку, оставлена как есть:"
                        << href << "в" << baseDirPath;
            continue;
        }

        // Сшиваем целевой документ на его копии — кэш не трогаем.
        QDomDocument targetWorking = target->document.cloneNode(true).toDocument();

        QSet<QString> nextVisiting = visiting;
        nextVisiting.insert(targetPath);
        inlineXdbReferencesRecursively(targetWorking.documentElement(),
                                       targetPath,
                                       nextVisiting, depth + 1, allowUnroll);

        const QDomElement targetNode = findXpointerTarget(targetWorking, reference.xpointer);
        if (targetNode.isNull()) {
            qCritical() << "Предупреждение: xpointer не найден, ссылка оставлена как есть:" << href;
            continue;
        }

        replaceElementWithImport(child, targetNode);
    }

    if (pushedOnStack) {
        g_pathStack.pop_back();
    }
}

// ============================================================
// Список существ: ссылки из Creatures.xdb
// ============================================================

static QStringList collectCreatureXdbPaths()
{
    const QString creaturesXdbPath = g_unpackedRootDir + C_PATH_CREATURES_XDB;

    QFile file(creaturesXdbPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть Creatures.xdb:" << creaturesXdbPath;
        return QStringList();
    }

    QStringList creaturePaths;
    QSet<QString> seenPaths;

    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine();

        QString href;
        if (!extractHrefUpToExtension(line, C_EXT_XDB, href)) {
            continue;
        }

        const QString fullPath = resolveHrefToAbsolutePath(QFileInfo(creaturesXdbPath).absolutePath(), href);
        if (!seenPaths.contains(fullPath)) {
            seenPaths.insert(fullPath);
            creaturePaths.push_back(fullPath);
        }
    }

    file.close();
    return creaturePaths;
}

// ============================================================
// Перенос упомянутых файлов в папку существа
// и переписывание абсолютных путей на новые.
//
// Файлы копируются (а не перемещаются): одни и те же текстуры и
// анимации используются разными существами, перемещение из
// data-unpacked сломало бы обработку следующих существ.
// Структура подкаталогов относительно data-unpacked сохраняется,
// поэтому коллизий имён не возникает.
//
// Имена файлов НЕ меняются. Для bin-файлов из каталогов из
// C_BIN_EXTENSION_RULES при отсутствии расширения дописывается
// указанное: bin/Sounds/ -> .wav, bin/Skeletons/ -> .gr2,
// bin/animations/ -> .gr2.
// ============================================================

// Новый путь файла внутри папки существа.
static QString targetPathForFile(const QString &oldAbsPath, const QString &creatureDirPath)
{
    const QString relativeToRoot = QDir(g_unpackedRootDir).relativeFilePath(oldAbsPath);
    if (relativeToRoot.isEmpty() || relativeToRoot.startsWith(C_RELATIVE_ESCAPE_PREFIX)) {
        return QString(); // вне data-unpacked — не переносим
    }
    return creatureDirPath + QLatin1Char('/') + QDir::fromNativeSeparators(relativeToRoot);
}

// Правило дописывания расширения для пути или отсутствие такового.
static bool findExtensionRuleForPath(const QString &absPath, BinExtensionRule &rule)
{
    const QString relativeToRoot = QDir(g_unpackedRootDir).relativeFilePath(absPath);
    if (relativeToRoot.isEmpty() || relativeToRoot.startsWith(C_RELATIVE_ESCAPE_PREFIX)) {
        return false;
    }

    const QString normalized = QDir::fromNativeSeparators(relativeToRoot);
    for (const BinExtensionRule &candidate : C_BIN_EXTENSION_RULES) {
        if (normalized.startsWith(candidate.prefix, Qt::CaseInsensitive)) {
            rule = candidate;
            return true;
        }
    }
    return false;
}

static bool copyReferencedFile(const QString &oldAbsPath, const QString &newAbsPath, QSet<QString> &copied)
{
    // Дедупликация по пути назначения.
    if (copied.contains(newAbsPath)) {
        return true;
    }
    if (!QDir().mkpath(QFileInfo(newAbsPath).absolutePath())) {
        qCritical() << "Ошибка: не удалось создать каталог:" << QFileInfo(newAbsPath).absolutePath();
        return false;
    }
    if (QFileInfo::exists(newAbsPath)) {
        copied.insert(newAbsPath);
        return true;
    }
    if (!QFile::copy(oldAbsPath, newAbsPath)) {
        qCritical() << "Ошибка: не удалось скопировать файл:" << oldAbsPath << "->" << newAbsPath;
        return false;
    }
    copied.insert(newAbsPath);
    return true;
}

// Пытается перенести один абсолютный путь. Возвращает новый путь
// или пустую строку, если переносить нечего.
// forcedExtension — расширение, дописывается, если у имени нет своего.
static QString relocateOnePath(const QString &oldAbsPath,
                               const QString &creatureDirPath,
                               QSet<QString> &copied,
                               bool &ok,
                               const QString &forcedExtension = QString())
{
    ok = true;

    QFileInfo info(oldAbsPath);
    if (!info.exists() || info.isDir()) {
        return QString();
    }

    QString newAbsPath = targetPathForFile(oldAbsPath, creatureDirPath);
    if (newAbsPath.isEmpty()) {
        return QString();
    }

    // Имя файла не меняется. Если у bin-файла нет расширения —
    // дописываем восстановленное по каталогу.
    if (!forcedExtension.isEmpty() && QFileInfo(newAbsPath).suffix().isEmpty()) {
        newAbsPath += forcedExtension;
    }

    if (!copyReferencedFile(oldAbsPath, newAbsPath, copied)) {
        ok = false;
        return QString();
    }
    return newAbsPath;
}

// Обход поддерева: абсолютные пути в href и в uid переписываются
// на новые внутри папки существа, сами файлы копируются туда же.
// Имена файлов не меняются; bin-файлам из известных каталогов
// дописывается расширение.
static bool relocateFilesInElementRecursively(QDomElement parentElement, const QString &creatureDirPath, QSet<QString> &copied)
{
    bool allOk = true;

    for (QDomElement child = parentElement;
         !child.isNull();
         child = child.nextSiblingElement())
    {
        // href: абсолютный путь + возможный хвост "#xpointer(...)"
        if (child.hasAttribute(C_HREF_ATTR)) {
            const QString href = child.attribute(C_HREF_ATTR);
            if (isDriveLetterPath(href)) {
                const HrefReference reference = splitHref(href);
                bool ok = false;
                const QString newPath = relocateOnePath(reference.path, creatureDirPath, copied, ok);
                if (ok && !newPath.isEmpty()) {
                    child.setAttribute(C_HREF_ATTR, newPath + href.mid(reference.path.length()));
                }
                allOk = allOk && ok;
            }
        }

        // uid: обёрнутый в кавычки заменённый путь
        if (tagNameEquals(child, C_TAG_UID)) {
            const QString value = child.text().trimmed();
            const bool quoted = isQuoted(value);
            const QString unquoted = unquote(value);
            if (isDriveLetterPath(unquoted)) {
                QString forcedExtension;
                BinExtensionRule rule;
                if (findExtensionRuleForPath(unquoted, rule)) {
                    forcedExtension = rule.extension;
                }

                bool ok = false;
                const QString newPath = relocateOnePath(unquoted, creatureDirPath, copied, ok, forcedExtension);
                if (ok && !newPath.isEmpty()) {
                    setElementText(child, quoted ? QStringLiteral("\"%1\"").arg(newPath) : newPath);
                }
                allOk = allOk && ok;
            }
        }

        if (!relocateFilesInElementRecursively(child.firstChildElement(), creatureDirPath, copied)) {
            allOk = false;
        }
    }

    return allOk;
}

// ============================================================
// Запись готового документа.
// filterQuotes == true: остаются только строки, содержащие символ ",
// плюс строки тегов-обёрток из C_FILTER_KEEP_TAGS — они могут быть
// без атрибутов (<Sound>), но нужны в выходном xdb.
// Табуляция пересчитывается заново: у каждой оставшейся строки
// новой глубиной становится «глубина ближайшей предыдущей
// оставшейся строки с меньшей исходной глубиной + 1».
// filterQuotes == false: документ пишется целиком, как есть.
// ============================================================

// Теги-обёртки без атрибутов, которые не должны выпадать при фильтрации.
static const QStringList C_FILTER_KEEP_TAGS = {
    QStringLiteral("Sound")
};

static bool isKeepTagLine(const QString &trimmedLine)
{
    for (const QString &tag : C_FILTER_KEEP_TAGS) {
        if (trimmedLine.compare(QLatin1Char('<') + tag + QLatin1Char('>'), Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

static bool writeXmlToFile(const QDomDocument &document,
                           const QString &outputFilePath,
                           bool filterQuotes)
{
    QString xmlText;
    QTextStream xmlStream(&xmlText);

    document.save(xmlStream, C_XML_SAVE_INDENT);
    xmlStream.flush();

    QString content = xmlText;

    if (filterQuotes) {
        const QStringList lines = xmlText.split(QLatin1Char('\n'));

        struct DepthEntry {
            int origDepth = 0; // исходная глубина строки (пробелы)
            int newDepth  = 0; // глубина после пересчёта
        };

        QVector<DepthEntry> depthStack;          // стек для вычисления вложенности
        QVector<QPair<int, QString>> outEntries; // (новая глубина, текст строки)

        for (const QString &line : lines) {
            const QString trimmed = line.trimmed();
            if (!line.contains(QLatin1Char('"')) && !isKeepTagLine(trimmed)) {
                continue;
            }

            int origDepth = 0;
            while (origDepth < line.size() && line.at(origDepth) == QLatin1Char(' ')) {
                ++origDepth;
            }

            // Родитель — последняя сохранённая строка с меньшей исходной глубиной.
            while (!depthStack.isEmpty() && depthStack.back().origDepth >= origDepth) {
                depthStack.pop_back();
            }

            DepthEntry entry;
            entry.origDepth = origDepth;
            entry.newDepth  = depthStack.isEmpty() ? 0 : depthStack.back().newDepth + 1;
            depthStack.push_back(entry);

            outEntries.append(qMakePair(entry.newDepth, trimmed));
        }

        QStringList keptLines;
        keptLines.reserve(outEntries.size());
        for (const auto &item : outEntries) {
            keptLines.append(QString(item.first * C_XML_SAVE_INDENT, QLatin1Char(' '))
                             + item.second);
        }
        content = keptLines.join(QLatin1Char('\n')) + QLatin1Char('\n');
    }

    QFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось записать файл:" << outputFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    outStream << content;
    outFile.close();

    return true;
}

// ============================================================
// Копирование файла для дерева: создание каталога назначения,
// замена существующего файла, дедупликация по пути назначения.
// Определено ДО материализации печатного дерева.
// ============================================================

static bool copyTreeFile(const QString &sourcePath, const QString &destPath, QSet<QString> &copied)
{
    if (copied.contains(destPath)) {
        return true;
    }
    if (!QDir().mkpath(QFileInfo(destPath).absolutePath())) {
        qCritical() << "Ошибка: не удалось создать каталог:" << QFileInfo(destPath).absolutePath();
        return false;
    }
    QFile::remove(destPath);
    if (!QFile::copy(sourcePath, destPath)) {
        qCritical() << "Ошибка: не удалось скопировать файл (дерево):" << sourcePath << "->" << destPath;
        return false;
    }
    copied.insert(destPath);
    return true;
}

// ============================================================
// Этап «дерево»: tree/... по сшитому документу.
//
//   * элемент создаёт узел-папку по тегу из C_FOLDER_TAGS: папки
//     определяются тегами, а не ObjectRecordID, который есть не у
//     всех узлов во всех существах; если ID есть — он добавляется
//     в имя («Tag=ID»), если нет — папка зовётся одним тегом;
//     обёртки inline (href="#n:inline(...)") прозрачны — их содержимое
//     ложится в папку родителя; пустые элементы без детей не дают
//     папок (их отсеивает обрезка пустых веток);
//   * имя файла собирается как <SrcName>[+<имя>]+<имя ресурса>:
//     необязательный средний сегмент: у анимаций — Kind
//     (attack00, move, death...), у геометрии — название тега
//     (Geometry, AIGeometry), у остальных файлов его нет:
//     Angel_SwordADD_LOD+Angel_LOD-Angel_SwordADD_LOD.dds.
//     Совпадения не схлопываются, плюс ставится безусловно;
//   * «.(Тег)»-вставки из имён вырезаются, в конце имени файла —
//     только реальное расширение ресурса (.dds, .wav, .gr2; для
//     bin-файлов без расширения — восстановленное по каталогу);
//   * источник: для uid — сам файл по uid-пути, для текстур — DestName
//     (файл уже перенесён в папку существа), иначе поиск по имени
//     в data-unpacked (.tga ищется и как .dds);
//   * СТРУКТУРА ПАПОК И *_tree.txt СТРОЯТСЯ ИЗ ОДНОГО ПЕЧАТНОГО
//     ДЕРЕВА и совпадают один в один:
//     - узел с единственным ребёнком склеивается с ним в имя через
//       "+", цепочка продолжается, пока ребёнок снова единственный;
//       верхний уровень (строка существа) не склеивается;
//     - каждая запись внутри родителя нумеруется 001+, 002+, ...;
//     - запись становится ФАЙЛОМ, если цепочка заканчивается файлом
//       (001+Material=1012001+Texture=1008786+... .dds лежит прямо
//       в родительской папке), и ПАПКОЙ, если заканчивается узлом
//       с несколькими детьми (003+Effect=279+ParticleInstance=1000492);
//   * ПУСТЫХ ПАПОК НЕТ: печатное дерево собирается из всех узлов
//     документа, затем пустые ветки обрезаются прямо на нём: папка
//     остаётся, только если в ней самой или в одном из её потомков
//     есть файл. Фильтр по путям каталогов неприменим — у одноимённых
//     соседних папок без ObjectRecordID (Effect, Sound, BasicSkelAnim
//     внутри разных анимаций) пути при сборке совпадают, и файл из
//     одной ветки легитимизировал бы пустые папки во всех остальных;
//   * в <Существо>_tree.txt пишется точное зеркало созданной
//     структуры папок tree;
//   * старое содержимое tree удаляется перед генерацией — папки
//     со старой схемой имён не должны оставаться после прогона.
// ============================================================

// Узел документа для дерева: папка или файл, ещё без номеров и склейки.
struct PlannedTreeEntry {
    int depth = 0;
    bool isFile = false;
    QString label;      // папка: "Tag=ID"; файл: "<SrcName>+<ресурс>"
    QString sourcePath; // только для файлов: что копировать
};

// Строка печатного дерева: глубина отступа и готовый текст с номером.
struct TreeLine {
    int depth = 0;
    QString text;
};

// Узел печатного дерева: склеенная цепочка меток. Если цепочка
// заканчивается файлом — это файл с путём источника, иначе папка.
struct PrintedTreeNode {
    bool isFile = false;
    QString label;
    QString sourcePath;
    QVector<PrintedTreeNode *> children;
};

// Собирает печатное дерево из плоского списка узлов: родитель —
// ближайший предыдущий узел с меньшей глубиной (порядок обхода — DFS).
static PrintedTreeNode *buildPrintedTree(const QVector<PlannedTreeEntry> &entries)
{
    PrintedTreeNode *top = new PrintedTreeNode(); // обёртка над узлами верхнего уровня
    QVector<PrintedTreeNode *> stack;
    QVector<int> stackDepths;

    for (const PlannedTreeEntry &entry : entries) {
        while (!stack.isEmpty() && stackDepths.back() >= entry.depth) {
            stack.pop_back();
            stackDepths.pop_back();
        }

        PrintedTreeNode *node = new PrintedTreeNode();
        node->isFile = entry.isFile;
        node->label = entry.label;
        node->sourcePath = entry.sourcePath;

        if (stack.isEmpty()) {
            top->children.append(node);
        } else {
            stack.back()->children.append(node);
        }

        stack.append(node);
        stackDepths.append(entry.depth);
    }

    return top;
}

// Освобождает узлы печатного дерева.
static void freePrintedTree(PrintedTreeNode *node)
{
    if (node == nullptr) {
        return;
    }
    for (PrintedTreeNode *child : node->children) {
        freePrintedTree(child);
    }
    delete node;
}

// Обрезка пустых веток печатного дерева: папка остаётся, только если
// в ней самой или в одном из её потомков есть файл. Возвращает true,
// если в поддереве узла есть хотя бы один файл.
//
// Фильтр по путям каталогов здесь неприменим: у одноимённых соседних
// папок без ObjectRecordID (Effect, Sound, BasicSkelAnim внутри разных
// анимаций) пути при сборке совпадают, и файл из одной ветки
// «легитимизировал» бы пустые папки во всех остальных.
static bool pruneEmptySubtrees(PrintedTreeNode *node)
{
    bool hasFile = node->isFile;

    QVector<PrintedTreeNode *> kept;
    kept.reserve(node->children.size());
    for (PrintedTreeNode *child : node->children) {
        if (pruneEmptySubtrees(child)) {
            kept.append(child);
        } else {
            freePrintedTree(child);
        }
    }
    node->children = kept;

    return hasFile || !node->children.isEmpty();
}

// Схлопывание: узел с ровно одним ребёнком втягивает его в своё имя
// (метки соединяются через "+"), затем то же повторяется для результата.
// Узлы верхнего уровня не схлопываются со своими детьми — строка
// существа остаётся отдельной. Цепочка заканчивается файлом (запись
// станет файлом) либо узлом с несколькими детьми (запись станет папкой).
static void collapseSingleChildChains(PrintedTreeNode *node, bool isTopLevel)
{
    if (!isTopLevel) {
        while (node->children.size() == 1) {
            PrintedTreeNode *only = node->children.first();
            node->label += C_TREE_NAME_SEPARATOR + only->label;
            node->isFile = only->isFile;
            node->sourcePath = only->sourcePath;

            const QVector<PrintedTreeNode *> grandchildren = only->children;
            only->children.clear();
            delete only;

            node->children = grandchildren;
        }
    }

    for (PrintedTreeNode *child : node->children) {
        collapseSingleChildChains(child, false);
    }
}

// Номер записи: 001, 002, ... заданной ширины.
static QString formatTreeNumber(int number)
{
    return QString::number(number).rightJustified(C_TREE_NUMBER_WIDTH, QLatin1Char('0'));
}

// Материализация узла: создаёт файл или папку с номером и склеенным
// именем внутри родителя и рекурсивно — его детей со своими номерами.
// Заодно наполняет печатный список строк для *_tree.txt: txt и диск
// строятся синхронно, поэтому совпадают гарантированно.
static bool materializePrintedNode(const PrintedTreeNode *node,
                                   int number,
                                   int depth,
                                   const QString &parentDirPath,
                                   QSet<QString> &copied,
                                   QVector<TreeLine> &out)
{
    const QString entryName = formatTreeNumber(number) + C_TREE_NAME_SEPARATOR + node->label;
    bool ok = true;

    if (node->isFile) {
        const QString destPath = parentDirPath + QLatin1Char('/') + entryName;
        if (!copyTreeFile(node->sourcePath, destPath, copied)) {
            ok = false;
        }
        out.append(TreeLine{depth, entryName});
        return ok;
    }

    const QString dirPath = parentDirPath + QLatin1Char('/') + entryName;
    if (!QDir().mkpath(dirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << dirPath;
        ok = false;
    }
    out.append(TreeLine{depth, entryName});

    int childNumber = 1;
    for (const PrintedTreeNode *child : node->children) {
        if (!materializePrintedNode(child, childNumber, depth + 1, dirPath, copied, out)) {
            ok = false;
        }
        ++childNumber;
    }
    return ok;
}

// SrcName внутри элемента: атрибут href или текст (в кавычках или без).
static QString elementSrcNameValue(const QDomElement &ownerElement)
{
    const QDomElement srcNameElement = ownerElement.firstChildElement(C_TAG_SRCNAME);
    if (srcNameElement.isNull()) {
        return QString();
    }

    QString value = srcNameElement.attribute(C_HREF_ATTR);
    if (value.isEmpty()) {
        value = unquote(srcNameElement.text().trimmed());
    }
    return value;
}

// Узел печатного дерева — по тегу, а не по ObjectRecordID:
//   * тег должен быть в C_FOLDER_TAGS — без дополнительных условий:
//     у многих существ нужные узлы не имеют ни ObjectRecordID,
//     ни SrcName (Creature, AdvMapMonsterShared, Model, AnimSet),
//     и их уровни обязаны существовать;
//   * обёртки inline (href="#n:inline(...)") прозрачны: вшитый объект
//     внутри сам создаёт узел, иначе уровень задублируется;
//   * пустые элементы без детей отсеются обрезкой пустых веток.
static bool isFolderElementForTree(const QDomElement &element)
{
    const QString href = element.attribute(C_HREF_ATTR);
    if (!href.isEmpty() && href.startsWith(QLatin1Char('#'))) {
        return false;
    }
    return isFolderTag(element.tagName());
}

// Срезает все вставки вида ".(Texture)", ".(Sound)" и подобные.
static QString stripTagSegments(const QString &name)
{
    static const QRegularExpression tagSegment(QStringLiteral("\\.\\([^)]*\\)"));
    QString result = name;
    result.remove(tagSegment);
    return result;
}

// SrcName без пути, без расширения и без «.(Тег)»-сегментов:
// "FlashGlow07.tga" -> "FlashGlow07".
static QString cleanNameBase(const QString &rawName)
{
    const QString fileName = QFileInfo(QDir::fromNativeSeparators(rawName)).fileName();
    if (fileName.isEmpty()) {
        return QString();
    }
    return stripTagSegments(QFileInfo(fileName).completeBaseName());
}

// Расширение bin-ресурса по подкаталогу в абсолютном пути.
static QString extensionForBinPath(const QString &absolutePath)
{
    const QString normalized = QDir::fromNativeSeparators(absolutePath);
    if (normalized.contains(QStringLiteral("/bin/Sounds/"), Qt::CaseInsensitive)) {
        return C_EXT_WAV;
    }
    if (normalized.contains(QStringLiteral("/bin/Skeletons/"), Qt::CaseInsensitive)) {
        return C_EXT_GR2;
    }
    if (normalized.contains(QStringLiteral("/bin/animations/"), Qt::CaseInsensitive)) {
        return C_EXT_GR2;
    }
    return QString();
}

// Имя анимации для дерева: по <Kind>, соседнему с <BasicSkelAnim>
// (в AnimSet он идёт прямо перед ней), при отсутствии Kind — по имени
// клипа из ExpSrcClip: "WindElemental.attack00.ma" -> "attack00".
// Пустая строка — имя определить не удалось, сегмент не добавляем.
static QString animationNameForTree(const QDomElement &basicSkelAnimElement)
{
    const QDomElement kindElement =
        basicSkelAnimElement.previousSiblingElement(QStringLiteral("Kind"));
    if (!kindElement.isNull()) {
        const QString kindName = kindElement.text().trimmed();
        if (!kindName.isEmpty()) {
            return kindName;
        }
    }

    const QDomElement clipElement =
        basicSkelAnimElement.firstChildElement(QStringLiteral("ExpSrcClip"));
    if (clipElement.isNull()) {
        return QString();
    }

    const QString clipHref = clipElement.attribute(C_HREF_ATTR);
    if (clipHref.isEmpty()) {
        return QString();
    }

    const QString clipFileName =
        QFileInfo(QDir::fromNativeSeparators(clipHref)).fileName();
    // "WindElemental.attack00.ma" -> "WindElemental.attack00" -> "attack00"
    const QString withoutExtension = QFileInfo(clipFileName).completeBaseName();
    const int lastDot = withoutExtension.lastIndexOf(QLatin1Char('.'));
    if (lastDot < 0 || lastDot + 1 >= withoutExtension.length()) {
        return withoutExtension;
    }
    return withoutExtension.mid(lastDot + 1);
}

// План файла для элемента: имя в дереве и путь источника.
// Пустое fileName — файла у этого элемента не будет.
struct PlannedTreeFile {
    QString fileName;   // имя файла для дерева: <SrcName>[+<имя>]+<ресурс>
    QString sourcePath; // что копировать
};

// Собирает имя и источник файла по элементу:
// 1) uid, 2) DestName, 3) SrcName в data-unpacked.
static PlannedTreeFile planElementTreeFile(const QDomElement &current)
{
    PlannedTreeFile result;

    const QString ownBase = cleanNameBase(elementSrcNameValue(current));
    if (ownBase.isEmpty()) {
        return result; // без SrcName файла не создаём — не из чего собрать имя
    }

    // Дополнительный сегмент имени: у анимаций — Kind (attack00, move,
    // death и т. п.), у геометрии — название тега. Текущее имя не
    // заменяется: сегмент вставляется перед именем ресурса.
    QString addedName;
    if (tagNameEquals(current, QStringLiteral("BasicSkelAnim"))) {
        addedName = animationNameForTree(current);
    } else if (tagNameEquals(current, QStringLiteral("Geometry"))) {
        addedName = QStringLiteral("Geometry");
    } else if (tagNameEquals(current, QStringLiteral("AIGeometry"))) {
        addedName = QStringLiteral("AIGeometry");
    }

    QString sourcePath;

    // 1. uid: бинарный ресурс, путь уже абсолютный. После конвертации
    //    анимаций путь уже на .smd — дерево копирует именно его.
    const QDomElement uidElement = current.firstChildElement(C_TAG_UID);
    if (!uidElement.isNull()) {
        const QString uidPath = unquote(uidElement.text().trimmed());
        if (isDriveLetterPath(uidPath) && QFileInfo::exists(uidPath)) {
            sourcePath = uidPath;
        }
    }

    // 2. DestName: уже перенесённая текстура рядом с SrcName.
    if (sourcePath.isEmpty()) {
        const QDomElement destElement = current.firstChildElement(C_TAG_DESTNAME);
        if (!destElement.isNull()) {
            const QString destHref = destElement.attribute(C_HREF_ATTR);
            if (isDriveLetterPath(destHref) && QFileInfo::exists(destHref)) {
                sourcePath = destHref;
            }
        }
    }

    // 3. Только SrcName: ищем исходный файл в data-unpacked.
    //    Текстуры в SrcName указаны как .tga, а лежат как .dds —
    //    пробуем оба варианта имени через индекс.
    if (sourcePath.isEmpty()) {
        const QString srcValue = elementSrcNameValue(current);
        if (!srcValue.isEmpty()) {
            const QString srcFileName = QFileInfo(QDir::fromNativeSeparators(srcValue)).fileName();

            const QString directPath = resolveFromUnpackedRoot(srcValue);
            if (QFileInfo::exists(directPath)) {
                sourcePath = directPath;
            } else {
                const auto found = g_uidIndex.constFind(srcFileName.toUpper());
                if (found != g_uidIndex.constEnd()) {
                    sourcePath = found.value();
                } else {
                    const QString ddsName = QFileInfo(srcFileName).completeBaseName() + C_EXT_DDS;
                    const auto foundDds = g_uidIndex.constFind(ddsName.toUpper());
                    if (foundDds != g_uidIndex.constEnd()) {
                        sourcePath = foundDds.value();
                    }
                }
            }
        }
    }

    if (sourcePath.isEmpty()) {
        return result;
    }

    const QFileInfo sourceInfo(sourcePath);
    QString resourcePart = stripTagSegments(sourceInfo.fileName());

    // bin-файлы лежат без расширения — дописываем восстановленное
    // по каталогу (.wav / .gr2), чтобы имя ресурса было с расширением.
    if (QFileInfo(resourcePart).suffix().isEmpty()) {
        const QString binExt = extensionForBinPath(sourcePath);
        if (!binExt.isEmpty()) {
            resourcePart += binExt;
        }
    }

    if (addedName.isEmpty()) {
        result.fileName = ownBase + C_TREE_NAME_SEPARATOR + resourcePart;
    } else {
        result.fileName = ownBase + C_TREE_NAME_SEPARATOR + addedName
                          + C_TREE_NAME_SEPARATOR + resourcePart;
    }
    result.sourcePath = sourcePath;
    return result;
}

// Проход по сшитому документу: собирает ВСЕ узлы дерева — и папки,
// и файлы — плоским списком с глубинами (порядок обхода DFS). На диск
// в этот момент не пишется ничего. Пути каталогов здесь не нужны:
// структура печатного дерева восстанавливается по глубинам, а пустые
// папки обрезаются позже, прямо на дереве.
static void collectTreeEntries(const QDomElement &firstElement,
                               QVector<PlannedTreeEntry> &entries,
                               int depth)
{
    for (QDomElement current = firstElement;
         !current.isNull();
         current = current.nextSiblingElement())
    {
        // Папка узла: по тегу из C_FOLDER_TAGS. Обёртки inline прозрачны
        // (см. isFolderElementForTree).
        const QString recordId = current.attribute(C_RECORD_ID_ATTR);
        const bool isFolderElement = isFolderElementForTree(current);

        if (isFolderElement) {
            QString folderName = current.tagName();
            if (!recordId.isEmpty()) {
                folderName += QLatin1Char('=') + recordId;
            }
            entries.append(PlannedTreeEntry{depth, false, folderName, QString()});
        }

        // Глубина файла: если элемент сам папковый — файл на уровень
        // глубже его узла; если непапковый — на уровне самого элемента.
        const int fileDepth = isFolderElement ? depth + 1 : depth;

        // 0. Ссылка на txt по href (Item, *FileRef и подобные):
        //    SrcName у таких элементов нет, файл кладётся в папку
        //    ближайшего родителя под собственным именем.
        const QString hrefValue = current.attribute(C_HREF_ATTR);
        if (isDriveLetterPath(hrefValue)
            && hrefValue.endsWith(C_EXT_TXT, Qt::CaseInsensitive)) {
            const HrefReference reference = splitHref(hrefValue);
            if (QFileInfo::exists(reference.path)) {
                entries.append(PlannedTreeEntry{fileDepth, true,
                                                QFileInfo(reference.path).fileName(),
                                                reference.path});
            }
        }

        // 1–3. Обычный ресурс: uid / DestName / SrcName в data-unpacked.
        const PlannedTreeFile planned = planElementTreeFile(current);
        if (!planned.fileName.isEmpty()) {
            entries.append(PlannedTreeEntry{fileDepth, true, planned.fileName,
                                            planned.sourcePath});
        }

        collectTreeEntries(current.firstChildElement(), entries,
                           isFolderElement ? depth + 1 : depth);
    }
}

static void exportCreatureTree(const QDomDocument &workingDocument,
                               const QString &outputDirPath,
                               const QString &creatureName)
{
    const QString treeDirPath = outputDirPath + QLatin1Char('/') + C_DIR_TREE;
    const QDomElement rootElement = workingDocument.documentElement();

    // Дерево регенерируется целиком при каждом прогоне: папки со
    // старой схемой имён не должны оставаться вперемешку с новыми.
    QDir(treeDirPath).removeRecursively();

    // Проход по документу: собираем все узлы, ничего не пишем на диск.
    QVector<PlannedTreeEntry> allEntries;
    collectTreeEntries(rootElement, allEntries, 0);

    if (allEntries.isEmpty()) {
        qCritical() << "Дерево: файлов не найдено для" << creatureName;
    }

    // Печатное дерево: сборка из всех узлов, обрезка пустых веток,
    // склейка цепочек, нумерация, создание папок, копирование файлов
    // и сбор строк txt — всё из одного дерева.
    QString treeText;
    if (!allEntries.isEmpty()) {
        PrintedTreeNode *top = buildPrintedTree(allEntries);

        // Пустые ветки обрезаем прямо на дереве, ДО склейки — иначе
        // пустая папка втянулась бы в имя цепочки через "+".
        pruneEmptySubtrees(top);

        // Верхний уровень не схлопываем: строка существа остаётся отдельной.
        for (PrintedTreeNode *child : top->children) {
            collapseSingleChildChains(child, true);
        }

        QSet<QString> copiedFiles;
        QVector<TreeLine> renderedLines;

        bool allOk = true;
        int topNumber = 1;
        for (const PrintedTreeNode *child : top->children) {
            if (!materializePrintedNode(child, topNumber, 0, treeDirPath,
                                        copiedFiles, renderedLines)) {
                allOk = false;
            }
            ++topNumber;
        }
        freePrintedTree(top);

        if (!allOk) {
            qCritical() << "Предупреждение: часть файлов дерева не скопирована:" << creatureName;
        }

        QStringList textLines;
        textLines.reserve(renderedLines.size());
        for (const TreeLine &line : renderedLines) {
            textLines.append(QString(line.depth * C_TREE_INDENT_WIDTH, QLatin1Char(' ')) + line.text);
        }
        treeText = textLines.join(QLatin1Char('\n'));

        qCritical() << "Дерево:" << copiedFiles.size() << "файлов для" << creatureName;
    }

    // txt — точное зеркало созданной структуры папок.
    const QString treeFilePath = outputDirPath + QLatin1Char('/')
                                 + creatureName + C_TREE_FILE_SUFFIX + C_EXT_TXT;
    QFile treeFile(treeFilePath);
    if (!treeFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        qCritical() << "Ошибка: не удалось записать файл:" << treeFilePath;
        return;
    }

    QTextStream treeStream(&treeFile);
    treeStream.setEncoding(QStringConverter::Utf8);
    treeStream << treeText;
    treeFile.close();
}


// ============================================================
// Этап «модели»: data-final/<Существо>/Model001, Model002, ...
//
// Группы собираются из готового дерева <Существо>_tree.txt:
//   * группа создаётся для каждой папки с тегом Model (в том числе
//     склеенной, вида Win3DObj=15+Model=2178) и для каждой папки
//     ModelInstance — в порядке обхода дерева; Model внутри
//     ModelInstance отдельной группы не создаёт;
//   * одинаковые группы НЕ схлопываются: каждая встреча даёт свою
//     папку (у существ бывает несколько одинаковых ModelInstance);
//   * внутри data-final/<Существо>/Model00N для каждой записи группы
//     создаётся ФАЙЛ-КОПИЯ ресурса, названная
//       <префикс>+++<строка tree>
//     (TEXTURE_001+++001+Material=...+....dds, SKELETON+++003+...,
//     GEOMETRY+++001+..., ANIMATION_001+++001+Peasant+death+....smd);
//     тип с одной записью — префикс без номера, с несколькими —
//     с номером (_001, _002, ...);
//   * источник копии: та же запись в tree/ — путь восстанавливается
//     по цепочке строк-предков (txt — точное зеркало структуры
//     папок tree); если файла там нет — поиск по имени ресурса
//     (последний сегмент строки) в папке существа, с вариантами
//     расширений;
//   * материал внутри Model встречается в двух видах: плоский лист
//     ("001+Material=1012026+Texture=...") и папка "001+Material=1006676"
//     с листьями Texture внутри — у папки каждая текстура даёт
//     отдельную запись, строка составляется как у плоского материала:
//     <номер>+Material=<id>+<метка листа>;
//   * тег папки распознаётся и без "=ID" (записи вида 004+BasicSkelAnim);
//   * анимации для Model берутся из соседнего AnimSet (в том же
//     родителе): прямые листья .smd его папок BasicSkelAnim; для
//     ModelInstance — прямые листья .smd самого ModelInstance;
//   * GEOMETRY — листья папки Geometry без AIGeometry;
//   * папка data-final/<Существо> пересоздаётся при каждом прогоне.
// ============================================================

// Узел разобранного tree.
struct ParsedTreeNode {
    int level = 0;
    QString number;   // "001"; пусто, если номера нет
    QString label;    // текст после номера
    QString line;     // "001+<label>" — строка записи как в tree
    QString treePath; // путь этой записи в tree/ (для листа — сам файл)
    bool isFolder = false;
    ParsedTreeNode *parent = nullptr;
    QVector<ParsedTreeNode *> children;
};

// Разбор tree-файла в дерево узлов. Родитель — ближайший предыдущий
// узел с меньшим уровнем. treeDirPath — корень tree/: путь каждой
// записи строится из цепочки строк-предков. Возвращает корень-обёртку
// или nullptr.
static ParsedTreeNode *parseTreeFileToNodes(const QString &treeFilePath,
                                            const QString &treeDirPath)
{
    QFile file(treeFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть tree для разбора:" << treeFilePath;
        return nullptr;
    }

    ParsedTreeNode *top = new ParsedTreeNode(); // корень-обёртка
    top->isFolder = true;
    top->treePath = treeDirPath;

    QVector<ParsedTreeNode *> stack;

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    while (!stream.atEnd()) {
        const QString rawLine = stream.readLine();
        if (rawLine.trimmed().isEmpty()) {
            continue;
        }

        int indent = 0;
        while (indent < rawLine.size() && rawLine.at(indent) == QLatin1Char(' ')) {
            ++indent;
        }

        ParsedTreeNode *node = new ParsedTreeNode();
        node->level = indent / C_TREE_INDENT_WIDTH;
        node->line  = rawLine.mid(indent);

        const int separatorPos = node->line.indexOf(C_TREE_NAME_SEPARATOR);
        if (separatorPos == C_TREE_NUMBER_WIDTH) {
            node->number = node->line.left(C_TREE_NUMBER_WIDTH);
            node->label  = node->line.mid(C_TREE_NUMBER_WIDTH + C_TREE_NAME_SEPARATOR.length());
        } else {
            node->label = node->line;
        }

        while (!stack.isEmpty() && stack.back()->level >= node->level) {
            stack.pop_back();
        }
        node->parent = stack.isEmpty() ? top : stack.back();
        node->treePath = node->parent->treePath + QLatin1Char('/') + node->line;
        node->parent->children.append(node);
        stack.append(node);
    }
    file.close();

    // Папка — узел с детьми, лист — без детей.
    QVector<ParsedTreeNode *> pending;
    pending.append(top);
    while (!pending.isEmpty()) {
        ParsedTreeNode *node = pending.takeLast();
        node->isFolder = !node->children.isEmpty();
        for (ParsedTreeNode *child : node->children) {
            pending.append(child);
        }
    }

    return top;
}

// Освобождает узлы разобранного tree.
static void freeParsedTree(ParsedTreeNode *node)
{
    if (node == nullptr) {
        return;
    }
    for (ParsedTreeNode *child : node->children) {
        freeParsedTree(child);
    }
    delete node;
}

// Сегмент — тег папкового типа: либо «Tag=ID», либо просто тег
// (записи вида «004+BasicSkelAnim» без ObjectRecordID).
static QString labelSegmentTag(const QString &segment)
{
    const int eqPos = segment.indexOf(QLatin1Char('='));
    const QString candidate = eqPos < 0 ? segment : segment.left(eqPos);
    return isFolderTag(candidate) ? candidate : QString();
}

static bool tagEquals(const QString &tag, const QString &name)
{
    return !tag.isEmpty() && tag.compare(name, Qt::CaseInsensitive) == 0;
}

// Тег первого сегмента: у файлов ресурс задаёт первый сегмент
// ("Material=1012026+Texture=...dds" -> "Material").
static QString firstSegmentTag(const QString &label)
{
    const int plusPos = label.indexOf(C_TREE_NAME_SEPARATOR);
    const QString segment = plusPos < 0 ? label : label.left(plusPos);
    return labelSegmentTag(segment);
}

// Тег последнего тегированного сегмента: у папок склейка содержит
// всю цепочку уровней, содержимое — последний
// ("Win3DObj=15+Model=2178" -> "Model").
static QString lastSegmentTag(const QString &label)
{
    const QStringList segments = label.split(C_TREE_NAME_SEPARATOR);
    for (int i = segments.size() - 1; i >= 0; --i) {
        const QString tag = labelSegmentTag(segments.at(i));
        if (!tag.isEmpty()) {
            return tag;
        }
    }
    return QString();
}

// Значение первого сегмента после '=': "Material=1006676" -> "1006676",
// при склейке берётся до '+'.
static QString firstSegmentValue(const QString &label)
{
    const int eqPos = label.indexOf(QLatin1Char('='));
    if (eqPos < 0) {
        return QString();
    }
    const int plusPos = label.indexOf(C_TREE_NAME_SEPARATOR, eqPos + 1);
    return plusPos < 0 ? label.mid(eqPos + 1)
                       : label.mid(eqPos + 1, plusPos - eqPos - 1);
}

// Строка текстуры из папки Material: лист "001+Texture=1000918+..."
// разворачивается в формат плоского материала:
// "001+Material=1006676+Texture=1000918+...".
static QString composeMaterialTextureLine(const QString &leafLine, const QString &materialId)
{
    const int sepPos = leafLine.indexOf(C_TREE_NAME_SEPARATOR);
    if (materialId.isEmpty() || sepPos != C_TREE_NUMBER_WIDTH) {
        return leafLine;
    }
    return leafLine.left(C_TREE_NUMBER_WIDTH + 1)
           + C_TAG_MATERIAL + QLatin1Char('=') + materialId + C_TREE_NAME_SEPARATOR
           + leafLine.mid(C_TREE_NUMBER_WIDTH + 1);
}

// Запись группы: строка tree и путь ресурса в tree/.
struct ModelGroupEntry {
    QString content;  // "001+Material=...+....dds"
    QString treePath; // путь этой записи в tree/
};

// Группа модели: записи по типам.
struct ModelGroup {
    QVector<ModelGroupEntry> textures;
    QVector<ModelGroupEntry> skeletons;
    QVector<ModelGroupEntry> geometries;
    QVector<ModelGroupEntry> animations;

    bool isEmpty() const
    {
        return textures.isEmpty() && skeletons.isEmpty()
        && geometries.isEmpty() && animations.isEmpty();
    }
};

// Разбор детей папки Model: материалы (лист или папка) -> текстуры,
// Skeleton -> скелет, Geometry (лист или папка) -> геометрия без
// AIGeometry, прочие листья .smd -> анимации. Прочие папки строк не дают.
static void classifyModelChildren(const ParsedTreeNode *modelFolder, ModelGroup &group)
{
    for (const ParsedTreeNode *child : modelFolder->children) {
        if (!child->isFolder) {
            const QString tag = firstSegmentTag(child->label);
            if (tagEquals(tag, C_TAG_MATERIAL)) {
                group.textures.append({child->line, child->treePath});
            } else if (tagEquals(tag, C_TAG_SKELETON)) {
                group.skeletons.append({child->line, child->treePath});
            } else if (tagEquals(tag, C_TAG_GEOMETRY)) {
                group.geometries.append({child->line, child->treePath});
            } else if (child->label.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
                group.animations.append({child->line, child->treePath});
            }
            continue;
        }

        const QString childTag = lastSegmentTag(child->label);

        if (tagEquals(childTag, C_TAG_MATERIAL)) {
            // Папка Material: каждая текстура внутри — отдельная запись,
            // источник — лист в tree/, строка — в формате плоского материала.
            for (const ParsedTreeNode *leaf : child->children) {
                if (leaf->isFolder) {
                    continue;
                }
                group.textures.append({composeMaterialTextureLine(leaf->line,
                                                                  firstSegmentValue(child->label)),
                                       leaf->treePath});
            }
        } else if (tagEquals(childTag, C_TAG_GEOMETRY)) {
            // Листья внутри папки Geometry: всё, кроме AIGeometry.
            for (const ParsedTreeNode *leaf : child->children) {
                if (leaf->isFolder) {
                    continue;
                }
                if (tagEquals(firstSegmentTag(leaf->label), C_TAG_AI_GEOMETRY)) {
                    continue;
                }
                group.geometries.append({leaf->line, leaf->treePath});
            }
        }
    }
}

// Анимации из AnimSet: прямые листья .smd его папок BasicSkelAnim.
static void collectAnimSetAnimations(const ParsedTreeNode *animSetFolder, ModelGroup &group)
{
    for (const ParsedTreeNode *entry : animSetFolder->children) {
        if (!entry->isFolder) {
            continue; // листовые BasicSkelAnim (звук) без детей — .smd внутри нет
        }
        if (!tagEquals(lastSegmentTag(entry->label), C_TAG_BASIC_SKEL_ANIM)) {
            continue; // Effect и прочие папки прямых .smd не дают
        }
        for (const ParsedTreeNode *leaf : entry->children) {
            if (!leaf->isFolder
                && leaf->label.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
                group.animations.append({leaf->line, leaf->treePath});
            }
        }
    }
}

// Группа для папки Model: свои дети плюс анимации соседнего AnimSet.
static ModelGroup buildGroupFromModel(const ParsedTreeNode *modelFolder)
{
    ModelGroup group;
    classifyModelChildren(modelFolder, group);

    const ParsedTreeNode *parent = modelFolder->parent;
    if (parent != nullptr) {
        for (const ParsedTreeNode *sibling : parent->children) {
            if (sibling == modelFolder || !sibling->isFolder) {
                continue;
            }
            if (tagEquals(lastSegmentTag(sibling->label), C_TAG_ANIMSET)) {
                collectAnimSetAnimations(sibling, group);
            }
        }
    }
    return group;
}

// Группа для ModelInstance: содержимое вложенных Model (текстуры,
// скелет, геометрия) плюс собственные листья .smd.
static ModelGroup buildGroupFromModelInstance(const ParsedTreeNode *instanceFolder)
{
    ModelGroup group;
    for (const ParsedTreeNode *child : instanceFolder->children) {
        if (child->isFolder) {
            if (tagEquals(lastSegmentTag(child->label), C_TAG_MODEL)) {
                classifyModelChildren(child, group);
            }
        } else if (child->label.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
            group.animations.append({child->line, child->treePath});
        }
    }
    return group;
}

// Обход дерева: для каждой папки Model (не внутри ModelInstance) и
// каждой папки ModelInstance — своя группа, в порядке обхода.
static void collectModelGroups(const ParsedTreeNode *node, QVector<ModelGroup> &outGroups)
{
    for (const ParsedTreeNode *child : node->children) {
        if (!child->isFolder) {
            continue;
        }

        const QString tag = lastSegmentTag(child->label);
        const QString parentTag =
            child->parent != nullptr ? lastSegmentTag(child->parent->label) : QString();

        if (tagEquals(tag, C_TAG_MODEL) && !tagEquals(parentTag, C_TAG_MODEL_INSTANCE)) {
            outGroups.append(buildGroupFromModel(child));
        } else if (tagEquals(tag, C_TAG_MODEL_INSTANCE)) {
            outGroups.append(buildGroupFromModelInstance(child));
        }

        collectModelGroups(child, outGroups);
    }
}

// Файл группы: имя копии и путь ресурса.
struct ModelGroupFile {
    QString fileName;   // "TEXTURE_001+++001+Material=...dds"
    QString sourcePath; // путь ресурса (обычно в tree/)
};

// Список файлов группы: имя каждой — <префикс>+++<строка tree>.
// Тип с одной записью — префикс без номера, с несколькими — с номером.
static void appendGroupFiles(const ModelGroup &group, QVector<ModelGroupFile> &outFiles)
{
    const auto appendEntries = [&outFiles](const QVector<ModelGroupEntry> &entries,
                                           const QString &basePrefix) {
        const bool numbered = entries.size() > 1;
        int index = 1;
        for (const ModelGroupEntry &entry : entries) {
            QString prefix = basePrefix;
            if (numbered) {
                prefix += QLatin1Char('_') + formatTreeNumber(index);
            }
            outFiles.append(ModelGroupFile{prefix + C_GROUP_SEPARATOR + entry.content,
                                           entry.treePath});
            ++index;
        }
    };

    appendEntries(group.textures,    C_GROUP_PREFIX_TEXTURE);
    appendEntries(group.skeletons,   C_GROUP_PREFIX_SKELETON);
    appendEntries(group.geometries,  C_GROUP_PREFIX_GEOMETRY);
    appendEntries(group.animations,  C_GROUP_PREFIX_ANIMATION);
}

// Индекс файлов папки существа: имя файла (ВЕРХНИЙ регистр) -> путь.
// Резервный поиск, если копии записей не нашлись в tree/.
static QHash<QString, QString> buildCreatureFileIndex(const QString &creatureDirPath)
{
    QHash<QString, QString> index;
    QDirIterator iterator(creatureDirPath, QDir::Files, QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString absolutePath = QDir::cleanPath(iterator.next());
        const QString key = QFileInfo(absolutePath).fileName().toUpper();
        if (!index.contains(key)) {
            index.insert(key, absolutePath);
        }
    }
    return index;
}

// Поиск ресурса по имени (последний сегмент строки записи) в папке
// существа: точное совпадение, затем варианты расширений, затем
// совпадение по началу имени.
static QString findResourceInCreatureDir(const QString &resourceName,
                                         const QHash<QString, QString> &creatureFileIndex)
{
    const QString nameUpper = resourceName.toUpper();
    if (nameUpper.isEmpty()) {
        return QString();
    }

    const auto exact = creatureFileIndex.constFind(nameUpper);
    if (exact != creatureFileIndex.constEnd()) {
        return exact.value();
    }

    const QStringList extensionVariants = {
        C_EXT_GR2, C_EXT_DDS, C_EXT_SMD, C_EXT_WAV,
        QStringLiteral(".tga"), QStringLiteral(".tga.dds")
    };
    const QString base = QFileInfo(resourceName).completeBaseName().toUpper();
    for (const QString &extension : extensionVariants) {
        const auto found = creatureFileIndex.constFind(base + extension.toUpper());
        if (found != creatureFileIndex.constEnd()) {
            return found.value();
        }
    }

    for (auto it = creatureFileIndex.constBegin(); it != creatureFileIndex.constEnd(); ++it) {
        if (it.key().startsWith(nameUpper)) {
            return it.value();
        }
    }

    return QString();
}

// Путь ресурса для записи: сначала — та же запись в tree/, затем
// поиск по имени ресурса в папке существа.
static QString resolveModelResourceFile(const ModelGroupFile &file,
                                        const QHash<QString, QString> &creatureFileIndex)
{
    if (!file.sourcePath.isEmpty() && QFileInfo::exists(file.sourcePath)) {
        return file.sourcePath;
    }

    const int plusPos = file.fileName.lastIndexOf(C_TREE_NAME_SEPARATOR);
    const QString resourceName = plusPos < 0 ? file.fileName : file.fileName.mid(plusPos + 1);
    return findResourceInCreatureDir(resourceName, creatureFileIndex);
}

// Префикс копии текстуры в группе — тем же правилом, что в
// appendGroupFiles: несколько текстур — с номером (_001, _002, ...),
// одна — без номера.
static QString textureCopyPrefix(const QVector<ModelGroupEntry> &textures, int textureIndex)
{
    QString prefix = C_GROUP_PREFIX_TEXTURE;
    if (textures.size() > 1) {
        prefix += QLatin1Char('_') + formatTreeNumber(textureIndex + 1);
    }
    return prefix;
}

// ID материала из строки записи текстуры:
// "001+Material=1012026+Texture=1000918+..." -> "1012026".
static QString textureLineMaterialId(const QString &line)
{
    const QStringList segments = line.split(C_TREE_NAME_SEPARATOR);
    const QString materialPrefix = C_TAG_MATERIAL + QLatin1Char('=');
    for (const QString &segment : segments) {
        if (segment.startsWith(materialPrefix, Qt::CaseInsensitive)) {
            return segment.mid(materialPrefix.size());
        }
    }
    return QString();
}

// Этап: разбор tree существа и заполнение data-final/<Существо>/
// Model001... файлами-копиями ресурсов. Вызывается ПОСЛЕ
// exportCreatureTree — читает уже записанный <Существо>_tree.txt.
static void exportCreatureModelGroups(const QString &outputDirPath, const QString &creatureName)
{
    const QString treeDirPath  = outputDirPath + QLatin1Char('/') + C_DIR_TREE;
    const QString treeFilePath = outputDirPath + QLatin1Char('/')
                                 + creatureName + C_TREE_FILE_SUFFIX + C_EXT_TXT;

    ParsedTreeNode *top = parseTreeFileToNodes(treeFilePath, treeDirPath);
    if (top == nullptr) {
        return;
    }

    QVector<ModelGroup> allGroups;
    collectModelGroups(top, allGroups);
    freeParsedTree(top);

    QVector<ModelGroup> filledGroups;
    filledGroups.reserve(allGroups.size());
    for (const ModelGroup &group : allGroups) {
        if (!group.isEmpty()) {
            filledGroups.append(group);
        }
    }

    if (filledGroups.isEmpty()) {
        qCritical() << "Модели: группы не найдены для" << creatureName;
        return;
    }

    const QString creatureFinalDirPath = g_finalRootDir + QLatin1Char('/') + creatureName;

    // Папка пересоздаётся целиком при каждом прогоне.
    QDir(creatureFinalDirPath).removeRecursively();
    if (!QDir().mkpath(creatureFinalDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << creatureFinalDirPath;
        return;
    }

    const QHash<QString, QString> creatureFileIndex = buildCreatureFileIndex(outputDirPath);

    int modelNumber = 1;
    for (const ModelGroup &group : filledGroups) {
        // Папка группы: data-final/<Существо>/Model00N.
        const QString modelDirPath = creatureFinalDirPath + QLatin1Char('/')
                                     + C_MODEL_FILE_PREFIX + formatTreeNumber(modelNumber);
        if (!QDir().mkpath(modelDirPath)) {
            qCritical() << "Ошибка: не удалось создать каталог:" << modelDirPath;
            continue;
        }

        QVector<ModelGroupFile> files;
        appendGroupFiles(group, files);

        if (files.isEmpty()) {
            qCritical() << "Ошибка: в группе" << modelDirPath << "нет записей";
            ++modelNumber;
            continue;
        }

        // Карта материалов группы: порядок материалов — порядок появления
        // Material= в записях текстур (он совпадает с порядком <Materials>),
        // строка — префикс первой (diffuse) текстуры материала.
        {
            QVector<QString> materialIds;
            QVector<QString> materialPrefixes;
            for (int textureIndex = 0; textureIndex < group.textures.size(); ++textureIndex) {
                const QString materialId =
                    textureLineMaterialId(group.textures.at(textureIndex).content);
                if (materialId.isEmpty()) {
                    continue;
                }
                if (!materialIds.contains(materialId)) {
                    materialIds.append(materialId);
                    materialPrefixes.append(textureCopyPrefix(group.textures, textureIndex));
                }
            }
            if (!materialPrefixes.isEmpty()) {
                QFile materialMapFile(modelDirPath + QLatin1Char('/') + C_FILE_MATERIAL_MAP);
                if (materialMapFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                    for (const QString &prefix : materialPrefixes) {
                        materialMapFile.write((prefix + QLatin1Char('\n')).toLatin1());
                    }
                }
            }
        }

        int writtenFiles = 0;
        for (const ModelGroupFile &file : files) {
            const QString sourcePath = resolveModelResourceFile(file, creatureFileIndex);
            if (sourcePath.isEmpty()) {
                qCritical() << "Модели: файл ресурса не найден для записи"
                            << file.fileName << "(папка" << modelDirPath << ")";
                continue;
            }

            const QString destPath = modelDirPath + QLatin1Char('/') + file.fileName;
            QFile::remove(destPath);
            if (!QFile::copy(sourcePath, destPath)) {
                qCritical() << "Ошибка: не удалось скопировать файл:"
                            << sourcePath << "->" << destPath;
                continue;
            }
            ++writtenFiles;
        }

        if (writtenFiles == 0) {
            qCritical() << "Ошибка: в группе" << modelDirPath << "не скопировано ни одного файла";
        }

        ++modelNumber;
    }

    qCritical() << "Модели:" << filledGroups.size() << "для" << creatureName;
}

// ============================================================
// Конвертация анимаций (Noesis): gr2 -> smd.
// Вызывается по папке существа ПОСЛЕ переноса файлов и ДО построения
// дерева и записи xdb. Конвертируются только .gr2 из каталогов
// анимаций (bin/animations или bin/animation); скелеты из
// bin/Skeletons не конвертируются.
// Для каждой успешной конвертации: Noesis пишет Anim_mainsequence.smd,
// он переименовывается в целевое имя, .gr2 удаляется.
// Заполненный словарь gr2 -> smd используется затем для синхронизации
// путей в документе. У не сконвертированных анимаций .gr2 остаётся
// на месте — ссылка на него в документе остаётся честной.
// ============================================================

// Признак: путь лежит в каталоге анимаций (оба написания).
static bool isAnimationDirectoryPath(const QString &absolutePath)
{
    const QString normalized = QDir::fromNativeSeparators(absolutePath);
    return normalized.contains(C_DIR_ANIMATIONS, Qt::CaseInsensitive)
           || normalized.contains(C_DIR_ANIMATIONS_ALT, Qt::CaseInsensitive);
}

static int convertAnimationsInCreatureFolder(const QString &creatureDirPath,
                                             QHash<QString, QString> &gr2ToSmdPaths)
{
    const QString noesisExecutablePath = g_rootDir + QLatin1Char('/') + C_DIR_PROGRAMMS
                                         + QLatin1Char('/') + C_DIR_NOESIS
                                         + QLatin1Char('/') + C_FILE_NOESIS;
    if (!QFileInfo::exists(noesisExecutablePath)) {
        qCritical() << "Программа Noesis не найдена:" << noesisExecutablePath;
        return 0;
    }

    QProcessEnvironment processEnvironment = QProcessEnvironment::systemEnvironment();
    processEnvironment.insert(C_ENV_NOESIS_MODE, C_VALUE_NOESIS_MODE);
    processEnvironment.insert(C_ENV_NOESIS_TRACK, C_VALUE_NOESIS_TRACK);

    int foundGr2Count  = 0;
    int convertedCount = 0;
    int failedCount    = 0;

    QDirIterator gr2Iterator(creatureDirPath, QStringList() << QStringLiteral("*") + C_EXT_GR2,
                             QDir::Files, QDirIterator::Subdirectories);

    while (gr2Iterator.hasNext()) {
        const QString gr2FilePath = gr2Iterator.next();

        // Только анимации: путь должен содержать каталог анимаций.
        if (!isAnimationDirectoryPath(gr2FilePath)) {
            continue;
        }

        ++foundGr2Count;

        const QFileInfo gr2FileInfo(gr2FilePath);
        const QString smdFilePath = gr2FileInfo.absolutePath() + QLatin1Char('/')
                                    + gr2FileInfo.completeBaseName() + C_EXT_SMD;

        // Уборка результатов прошлых запусков, чтобы не мешали rename.
        const QDir animationDir(gr2FileInfo.absolutePath());
        const QStringList staleSmdFiles =
            animationDir.entryList(QStringList() << C_FILTER_STALE_SMD, QDir::Files);
        for (const QString &staleSmdFileName : staleSmdFiles) {
            QFile::remove(animationDir.filePath(staleSmdFileName));
        }
        QFile::remove(smdFilePath);

        qCritical() << "[конвертация]" << gr2FilePath;

        QProcess noesisProcess;
        noesisProcess.setProcessEnvironment(processEnvironment);
        noesisProcess.setProgram(noesisExecutablePath);
        noesisProcess.setArguments({C_ARG_NOESIS_CONVERT, gr2FilePath, smdFilePath});
        noesisProcess.start();

        if (!noesisProcess.waitForStarted(10000) || !noesisProcess.waitForFinished(-1)) {
            qCritical() << "[ошибка] Не удалось запустить Noesis для:" << gr2FilePath;
            ++failedCount;
            continue;
        }

        // Noesis пишет результат в Anim_mainsequence.smd — переименовываем в целевое имя.
        const QString animSequenceSmdPath = animationDir.filePath(C_FILE_ANIM_SEQ);
        if (QFile::exists(animSequenceSmdPath)) {
            QFile::remove(smdFilePath);
            QFile::rename(animSequenceSmdPath, smdFilePath);
        }

        if (QFile::exists(smdFilePath)) {
            // Синхронизация: .gr2 удалён, остаётся только .smd.
            QFile::remove(gr2FilePath);
            gr2ToSmdPaths.insert(QDir::fromNativeSeparators(gr2FilePath),
                                 QDir::fromNativeSeparators(smdFilePath));
            ++convertedCount;
        } else {
            qCritical() << "[ошибка] Анимация не экспортирована:" << gr2FilePath;
            ++failedCount;
        }
    }

    qCritical() << "Конвертация анимаций | существо:" << QFileInfo(creatureDirPath).fileName()
                << "| найдено .gr2:" << foundGr2Count
                << "| конвертировано:" << convertedCount
                << "| с ошибкой:" << failedCount;

    return failedCount;
}

// ============================================================
// Синхронизация документа с результатами конвертации:
// пути на удалённые .gr2 переписываются на .smd в uid и в href.
// Ключи словаря — точные пути, поэтому совпадение проверяем
// по нормализованному пути целиком (без частичных замен).
// ============================================================

static void rewriteConvertedPathsRecursively(QDomElement parentElement,
                                             const QHash<QString, QString> &gr2ToSmdPaths)
{
    for (QDomElement child = parentElement;
         !child.isNull();
         child = child.nextSiblingElement())
    {
        // uid: обёрнутый в кавычки полный путь.
        if (tagNameEquals(child, C_TAG_UID)) {
            const QString value = child.text().trimmed();
            const bool quoted = isQuoted(value);
            const QString unquoted = QDir::fromNativeSeparators(unquote(value));
            const auto found = gr2ToSmdPaths.constFind(unquoted);
            if (found != gr2ToSmdPaths.constEnd()) {
                setElementText(child, quoted
                                          ? QStringLiteral("\"%1\"").arg(found.value())
                                          : found.value());
            }
        }

        // href: абсолютный путь + возможный хвост "#xpointer(...)".
        if (child.hasAttribute(C_HREF_ATTR)) {
            const QString href = child.attribute(C_HREF_ATTR);
            if (isDriveLetterPath(href)) {
                const HrefReference reference = splitHref(href);
                const auto found = gr2ToSmdPaths.constFind(
                    QDir::fromNativeSeparators(reference.path));
                if (found != gr2ToSmdPaths.constEnd()) {
                    child.setAttribute(C_HREF_ATTR, found.value() + href.mid(reference.path.length()));
                }
            }
        }

        rewriteConvertedPathsRecursively(child.firstChildElement(), gr2ToSmdPaths);
    }
}

// ============================================================
// Сшивка анимаций data-final: все ANIMATION*.smd в каждой группе
// Model00N объединяются в один файл ANIMATION.smd.
// Порядок кадров: файлы берутся по имени (ANIMATION_001, _002, ...),
// кадры перенумеровываются сквозной нумерацией time 0..N-1.
// Секция nodes берётся из первого файла, секция triangles не пишется:
// анимационные smd её не содержат.
// ============================================================

static const QString C_FILE_ANIMATION_MERGED = QStringLiteral("ANIMATION.smd");

// Секция nodes файла: строки от "nodes" до "end" включительно.
static bool readSmdNodesSection(const QString &filePath, QByteArray &outBlock)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    bool inNodes = false;
    bool found = false;
    while (!file.atEnd()) {
        const QByteArray line = file.readLine();
        const QByteArray trimmed = line.trimmed();
        if (!inNodes) {
            if (trimmed == "nodes") {
                inNodes = true;
                found = true;
                outBlock += line;
            }
            continue;
        }
        outBlock += line;
        if (trimmed == "end") {
            break;
        }
    }
    return found;
}

// Все кадры skeleton файла: каждый кадр — строки костей без "time N".
// Строки "time" пропускаются, нумерация назначается заново при записи.
static void readSmdSkeletonFrames(const QString &filePath, QVector<QByteArrayList> &outFrames)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Сшивка анимаций: не удалось открыть файл:" << filePath << "(пропущен)";
        return;
    }

    bool inSkeleton = false;
    bool frameStarted = false;
    QByteArrayList currentFrame;

    while (!file.atEnd()) {
        const QByteArray line = file.readLine();
        const QByteArray trimmed = line.trimmed();

        if (!inSkeleton) {
            if (trimmed == "skeleton") {
                inSkeleton = true;
            }
            continue;
        }

        const bool isTimeLine = trimmed.startsWith("time ");
        if (isTimeLine) {
            if (frameStarted && !currentFrame.isEmpty()) {
                outFrames.append(currentFrame);
                currentFrame.clear();
            }
            frameStarted = true;
            continue;
        }
        if (trimmed == "end") {
            if (frameStarted && !currentFrame.isEmpty()) {
                outFrames.append(currentFrame);
                currentFrame.clear();
            }
            break;
        }
        if (frameStarted && !trimmed.isEmpty()) {
            currentFrame.append(line);
        }
    }

    if (frameStarted && !currentFrame.isEmpty()) {
        outFrames.append(currentFrame); // файл кончился без "end"
    }
}

static bool mergeSmdAnimationFiles(const QStringList &inputFilePaths,
                                   const QString &outputFilePath)
{
    if (inputFilePaths.isEmpty()) {
        return false;
    }

    QByteArray nodesBlock;
    if (!readSmdNodesSection(inputFilePaths.first(), nodesBlock)) {
        qCritical() << "Сшивка анимаций: секция nodes не найдена в" << inputFilePaths.first();
        return false;
    }

    QVector<QByteArrayList> allFrames;
    for (const QString &filePath : inputFilePaths) {
        readSmdSkeletonFrames(filePath, allFrames);
    }

    if (allFrames.isEmpty()) {
        qCritical() << "Сшивка анимаций: не найдено ни одного кадра";
        return false;
    }

    QFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCritical() << "Сшивка анимаций: не удалось записать файл:" << outputFilePath;
        return false;
    }

    outFile.write("version 1\n");
    outFile.write(nodesBlock);
    outFile.write("skeleton\n");
    for (int frameIndex = 0; frameIndex < allFrames.size(); ++frameIndex) {
        outFile.write("time " + QByteArray::number(frameIndex) + "\n");
        for (const QByteArray &boneLine : allFrames.at(frameIndex)) {
            outFile.write(boneLine);
        }
    }
    outFile.write("end\n");
    outFile.close();

    qCritical() << "Сшивка анимаций:" << allFrames.size() << "кадров из"
                << inputFilePaths.size() << "файлов ->" << outputFilePath;
    return true;
}

// Сшивает анимации одной группы: все ANIMATION*.smd -> ANIMATION.smd.
// Индивидуальные файлы удаляются только после успешной записи.
static void mergeAnimationsInModelDir(const QString &modelDirPath)
{
    QDir modelDir(modelDirPath);
    const QStringList candidates =
        modelDir.entryList(QStringList() << C_GROUP_PREFIX_ANIMATION + QStringLiteral("*") + C_EXT_SMD,
                           QDir::Files, QDir::Name);

    QStringList animationFilePaths;
    for (const QString &fileName : candidates) {
        // Уникальное имя результата исключаем — чтобы повторная сшивка не вложила сама в себя.
        if (fileName.compare(C_FILE_ANIMATION_MERGED, Qt::CaseInsensitive) == 0) {
            continue;
        }
        animationFilePaths.append(modelDir.filePath(fileName));
    }

    if (animationFilePaths.isEmpty()) {
        return; // в группе нет анимаций — нечего сшивать
    }

    const QString mergedFilePath = modelDir.filePath(C_FILE_ANIMATION_MERGED);
    if (!mergeSmdAnimationFiles(animationFilePaths, mergedFilePath)) {
        return;
    }

    for (const QString &filePath : animationFilePaths) {
        QFile::remove(filePath);
    }
}

// Сшивает анимации во всех группах Model00N существа.
static void mergeAnimationsInCreatureFinalDir(const QString &creatureFinalDirPath)
{
    QDir creatureDir(creatureFinalDirPath);
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);

    for (const QString &modelDirName : modelDirNames) {
        mergeAnimationsInModelDir(creatureDir.filePath(modelDirName));
    }
}

// ============================================================
// Косметическая очистка имён файлов data-final.
// Имя вида  NAME+++NNN+REST         -> NAME            (без расширения);
// имя вида  NAME+++NNN+REST.ext     -> NAME.ext;
// имя вида  NAME+++NNN+REST.smd     -> NAME+++NNN.smd  (номер сохраняется).
// Имена без маркера "+++" не трогаются. Примеры:
//   GEOMETRY+++001+Peasant+Geometry+GUID       -> GEOMETRY
//   SKELETON+++003+Skeleton=207+...+GUID.gr2   -> SKELETON.gr2
//   TEXTURE_001+++001+...+Peasant.tga.dds      -> TEXTURE_001.dds
//   GEOMETRY+++001+Peasant+Geometry+GUID.smd   -> GEOMETRY+++001.smd
// ============================================================

// Возвращает очищенное имя или пустую строку, если имя трогать нельзя.
static QString cleanedExportFileName(const QString &fileName)
{
    const int separatorIndex = fileName.indexOf(C_GROUP_SEPARATOR);
    if (separatorIndex < 0) {
        return QString(); // имя без маркера не трогаем
    }

    const QString base = fileName.left(separatorIndex);
    const QString suffix = QFileInfo(fileName).suffix();

    if (QStringLiteral(".") + suffix == C_EXT_SMD) {
        // Для .smd сохраняем номер модели: GEOMETRY+++001.smd.
        const QString afterSeparator = fileName.mid(separatorIndex + C_GROUP_SEPARATOR.size());
        const int nextPlusIndex = afterSeparator.indexOf(C_TREE_NAME_SEPARATOR);
        const QString number = (nextPlusIndex < 0) ? afterSeparator
                                                   : afterSeparator.left(nextPlusIndex);
        return base + C_GROUP_SEPARATOR + number + C_EXT_SMD;
    }

    if (suffix.isEmpty()) {
        return base;
    }
    return base + QLatin1Char('.') + suffix;
}

// Переименовывает экспортированные файлы одной группы Model00N.
static void renameExportedFilesInModelDir(const QString &modelDirPath)
{
    QDir modelDir(modelDirPath);
    const QStringList fileNames = modelDir.entryList(QDir::Files, QDir::Name);

    for (const QString &fileName : fileNames) {
        const QString newName = cleanedExportFileName(fileName);
        if (newName.isEmpty() || newName == fileName) {
            continue;
        }

        const QString oldPath = modelDir.filePath(fileName);
        const QString newPath = modelDir.filePath(newName);
        if (QFile::exists(newPath)) {
            qCritical() << "Очистка имён: файл уже существует, пропущен:" << newPath;
            continue;
        }
        if (!QFile::rename(oldPath, newPath)) {
            qCritical() << "Очистка имён: не удалось переименовать" << oldPath << "->" << newPath;
        }
    }
}

// Очищает имена экспортированных файлов во всех группах Model00N существа.
static void renameExportedFilesInCreatureFinalDir(const QString &creatureFinalDirPath)
{
    QDir creatureDir(creatureFinalDirPath);
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);

    for (const QString &modelDirName : modelDirNames) {
        renameExportedFilesInModelDir(creatureDir.filePath(modelDirName));
    }
}


// ============================================================
// Этап «итоговый MODEL.smd».
//
// Бинарная GEOMETRY (bin/Geometries/<uid>) разбирается по
// GEOMETRY_FORMAT.md: дерево записей <tag><size><payload>; поле размера
// помечено чётностью — чётный байт s задаёт длину s/2 сразу за собой,
// нечётный — u32 на своём месте и длина (v-1)/2, данные через 4 байта.
// Массив — контейнер «1: u32 count, 2: данные»; пустой массив оставляет
// только count. Дерево:
//   /4  u32 версия (всегда 4)
//   /1  корень
//     /2  список мешей: /2 u32 число блоков, /1 блок на именованный меш
//       /2  u32 число групп
//       /1  группа на каждый кусочек материала:
//         /2  позиции        count × vec3<f32>
//         /3  вершины        count × 20 байт: uv 2×int16/2048, uv2,
//                            нормаль, тангент, бинормаль; упакованные
//                            векторы хранятся байтами z, y, x
//                            (порядок D3DCOLOR: B, G, R), (b-128)/127
//         /4  skin           count × 24 байта: 4 float-веса, 4
//                            квантованных веса (запас) и 4 индекса
//                            костей байтами; пуст на статичных мешах
//         /5  remap          count × u16: вершина отрисовки -> позиция
//         /6  first twin     count × u16
//         /7  треугольники   count × 3 u16 в вершины отрисовки
//         /8..12             служебные поля, для SMD не нужны
//
// Результат — MODEL.smd в папке группы: секция triangle с мешем,
// узлы и все кадры скелета из сшитого ANIMATION.smd. Имена материалов
// берутся из имён текстур группы: порядок групп совпадает с порядком
// <Materials> модели, а вызов выполняется ДО переименования файлов,
// так что имена TEXTURE_00N+++... ещё несут имена ресурсов.
// ============================================================

// Ориентация U в итоговом SMD. V всегда инвертируется: V = -(int16/2048),
// это подтверждено сравнением с эталонным MODEL.smd.
static const bool C_GEOMETRY_SMD_FLIP_U = false;

// ---- Чтение чисел из буфера (little-endian, без зависимости от версии Qt) ----

static quint32 geomReadU32(const uchar *p)
{
    return quint32(p[0]) | (quint32(p[1]) << 8)
    | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
}

static quint16 geomReadU16(const uchar *p)
{
    return quint16(quint16(p[0]) | (quint16(p[1]) << 8));
}

static float geomReadF32(const uchar *p)
{
    float value = 0.0f;
    memcpy(&value, p, sizeof(float)); // little-endian платформы: как в файле
    return value;
}

// ---- Грамматика контейнера ----

struct GeomRecord {
    quint8 tag = 0;
    QByteArray payload;
};

class GeomRecordReader {
public:
    GeomRecordReader(const uchar *data, int length)
        : m_data(data), m_length(length), m_position(0) {}

    bool next(GeomRecord &record)
    {
        if (m_position >= m_length) {
            return false;
        }
        const quint8 tag = m_data[m_position];
        const int sizeFieldPosition = m_position + 1;
        if (sizeFieldPosition >= m_length) {
            return false;
        }
        const quint8 sizeByte = m_data[sizeFieldPosition];
        quint32 payloadLength = 0;
        int headerSize = 0;
        if ((sizeByte & 1) == 0) {
            payloadLength = quint32(sizeByte) / 2;
            headerSize = 1;
        } else {
            if (sizeFieldPosition + 4 > m_length) {
                return false;
            }
            const quint32 value = geomReadU32(m_data + sizeFieldPosition);
            if (value < 1) {
                return false;
            }
            payloadLength = (value - 1) / 2;
            headerSize = 4;
        }
        const int payloadPosition = sizeFieldPosition + headerSize;
        if (payloadPosition + int(payloadLength) > m_length) {
            return false;
        }
        record.tag = tag;
        record.payload = QByteArray(reinterpret_cast<const char *>(m_data + payloadPosition),
                                    int(payloadLength));
        m_position = payloadPosition + int(payloadLength);
        return true;
    }

private:
    const uchar *m_data;
    int m_length;
    int m_position;
};

// Массив в группе — пара записей-соседей: счётчик (tag1, 4-байтовый payload)
// непосредственно перед записью данных. Пустой массив сохраняет счётчик 0
// без записи данных.
struct GeomArray {
    quint32 count = 0;
    QByteArray data;
};

static bool geomTakeArray(const QByteArray &payload, bool havePendingCount,
                          quint32 pendingCount, int itemSize, GeomArray &out)
{
    out.count = 0;
    out.data.clear();

    // Форма 1: внутри payload записи лежит вложенный контейнер «1: count, 2: данные».
    {
        GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()),
                                payload.size());
        GeomRecord inner;
        bool haveInnerCount = false;
        quint32 innerCount = 0;
        QByteArray innerData;
        while (reader.next(inner)) {
            if (inner.tag == 1 && inner.payload.size() == 4) {
                innerCount = geomReadU32(reinterpret_cast<const uchar *>(inner.payload.constData()));
                haveInnerCount = true;
            } else if (inner.tag == 2) {
                innerData = inner.payload;
            }
        }
        if (haveInnerCount && !innerData.isEmpty()
            && quint64(innerData.size()) >= quint64(innerCount) * quint64(itemSize)) {
            out.count = innerCount;
            out.data = innerData;
            return true;
        }
    }

    // Форма 2: счётчик — соседняя запись перед данными (payload записи — сами данные).
    if (havePendingCount) {
        quint32 effective = pendingCount;
        if (effective > 0 && quint64(payload.size()) < quint64(effective) * quint64(itemSize)) {
            // Счётчик не сходится с фактическим размером — берём что есть.
            effective = (itemSize > 0) ? quint32(payload.size() / itemSize) : 0;
            qCritical() << "MODEL: счётчик массива не сходится с размером данных"
                        << "- использовано" << effective;
        }
        out.count = effective;
        out.data = payload;
        return true;
    }

    // Форма 3: данных нет ни счётчика — данные лежат листом, размер по факту.
    if (payload.isEmpty()) {
        return true;
    }
    if (itemSize > 0 && payload.size() % itemSize == 0) {
        out.count = quint32(payload.size() / itemSize);
        out.data = payload;
        return true;
    }
    return false;
}

// ---- Располовиненные данные ----

struct GeomSkinBind {
    quint32 bone[4] = {0, 0, 0, 0};
    float weight[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    quint8 weightByte[4] = {0, 0, 0, 0}; // сырые квантованные веса (байт/255)
};

struct GeomRenderVertex {
    int positionIndex = -1;
    float u = 0.0f;
    float v = 0.0f;
    float nx = 0.0f;
    float ny = 0.0f;
    float nz = 1.0f;
};

struct GeomTriangle {
    int renderVertex[3] = {-1, -1, -1};
};

struct GeomGroup {
    QVector<float> positions; // x, y, z на каждую позицию
    QVector<float> positionNormals; // x,y,z на позицию; пуст, если массив не найден
    quint32 positionCount = 0;
    QVector<GeomRenderVertex> renderVertices;
    QVector<GeomTriangle> triangles;
    QVector<GeomSkinBind> skin; // по позициям; пуст на статичных мешах
};

struct GeomMesh {
    QVector<GeomGroup> groups;
};

struct GeomModel {
    quint32 version = 0;
    QVector<GeomMesh> meshes;
};

static bool geomParseGroupBlock(const QByteArray &payload, GeomGroup &group)
{
    group = GeomGroup();

    GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()), payload.size());
    GeomRecord record;
    bool havePositions = false;
    bool haveVertices = false;
    bool haveTriangles = false;
    QVector<quint16> remap;
    QVector<QPair<int, QByteArray>> unknownArrays; // теги 6, 8..12 — кандидаты в нормали

    // Счётчик следующего массива: запись tag1 с 4-байтовым payload,
    // стоит непосредственно перед записью данных (tag2..tag7).
    quint32 pendingCount = 0;
    bool havePendingCount = false;

    while (reader.next(record)) {
        if (record.tag == 1 && record.payload.size() == 4) {
            pendingCount = geomReadU32(reinterpret_cast<const uchar *>(record.payload.constData()));
            havePendingCount = true;
            continue;
        }

        GeomArray array;
        switch (record.tag) {
        case 2: { // позиции: count × vec3<f32>
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 12, array)) {
                qCritical() << "MODEL: не разобрать массив позиций группы";
                break;
            }
            havePendingCount = false;
            group.positionCount = array.count;
            group.positions.resize(int(array.count) * 3);
            for (quint32 i = 0; i < array.count; ++i) {
                const uchar *p = reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 12;
                group.positions[int(i) * 3 + 0] = geomReadF32(p);
                group.positions[int(i) * 3 + 1] = geomReadF32(p + 4);
                group.positions[int(i) * 3 + 2] = geomReadF32(p + 8);
            }
            havePositions = true;
            break;
        }
        case 3: { // вершины отрисовки: count × 20 байт
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 20, array)) {
                qCritical() << "MODEL: не разобрать массив вершин группы";
                break;
            }
            havePendingCount = false;
            group.renderVertices.resize(int(array.count));
            for (quint32 i = 0; i < array.count; ++i) {
                const uchar *p = reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 20;
                GeomRenderVertex vertex;
                vertex.u = float(qint16(geomReadU16(p))) / 2048.0f;      // U выходит за [0,1] — тайлинг
                vertex.v = float(qint16(geomReadU16(p + 2))) / 2048.0f;
                // Нормаль как D3DCOLOR: в памяти B, G, R — это z, y, x.
                vertex.nz = (float(p[8])  - 128.0f) / 127.0f;
                vertex.ny = (float(p[9])  - 128.0f) / 127.0f;
                vertex.nx = (float(p[10]) - 128.0f) / 127.0f;
                group.renderVertices[int(i)] = vertex;
            }
            haveVertices = true;
            break;
        }
        case 4: { // skin: count × 24 байта, по ПОЗИЦИЯМ
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 24, array)) {
                qCritical() << "MODEL: не разобрать массив skin группы";
                break;
            }
            havePendingCount = false;
            if (array.count != group.positionCount) {
                qCritical() << "MODEL: размер skin" << array.count
                            << "не совпадает с числом позиций" << group.positionCount;
            }
            group.skin.resize(int(array.count));
            for (quint32 i = 0; i < array.count; ++i) {
                const uchar *p = reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 24;
                GeomSkinBind bind;
                for (int k = 0; k < 4; ++k) {
                    bind.weight[k] = geomReadF32(p + k * 4);
                }
                for (int k = 0; k < 4; ++k) {
                    bind.weightByte[k] = p[16 + k];
                }
                float weightSum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    weightSum += bind.weight[k];
                }
                if (weightSum <= 1e-4f) { // запас: байт/255, без нормировки — как в эталоне
                    for (int k = 0; k < 4; ++k) {
                        bind.weight[k] = float(p[16 + k]) / 255.0f;
                    }
                }
                for (int k = 0; k < 4; ++k) {
                    bind.bone[k] = quint32(p[20 + k]);
                }
                group.skin[int(i)] = bind;
            }
            break;
        }
        case 5: { // remap: вершина отрисовки -> позиция
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 2, array)) {
                qCritical() << "MODEL: не разобрать массив remap группы";
                break;
            }
            havePendingCount = false;
            remap.resize(int(array.count));
            for (quint32 i = 0; i < array.count; ++i) {
                remap[int(i)] = geomReadU16(reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 2);
            }
            break;
        }
        case 7: { // треугольники: count × 3 u16 в вершины отрисовки
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 6, array)) {
                qCritical() << "MODEL: не разобрать массив треугольников группы";
                break;
            }
            havePendingCount = false;
            group.triangles.resize(int(array.count));
            for (quint32 i = 0; i < array.count; ++i) {
                const uchar *p = reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 6;
                GeomTriangle triangle;
                triangle.renderVertex[0] = int(geomReadU16(p));
                triangle.renderVertex[1] = int(geomReadU16(p + 2));
                triangle.renderVertex[2] = int(geomReadU16(p + 4));
                group.triangles[int(i)] = triangle;
            }
            haveTriangles = true;
            break;
        }
        default: // 6 (first twin), 8..12 — сохраняем: среди них может быть массив нормалей
            unknownArrays.append(qMakePair(int(record.tag), record.payload));
            break;
        }
    }

    // Remap: привязка каждой вершины отрисовки к позиции.
    if (haveVertices && havePositions) {
        if (!remap.isEmpty()) {
            if (remap.size() != group.renderVertices.size()) {
                qCritical() << "MODEL: remap" << remap.size() << "не совпадает с числом вершин"
                            << group.renderVertices.size();
            }
            for (int i = 0; i < group.renderVertices.size(); ++i) {
                int positionIndex = (i < remap.size()) ? int(remap.at(i)) : i;
                if (positionIndex < 0 || quint32(positionIndex) >= group.positionCount) {
                    positionIndex = (i < int(group.positionCount)) ? i : int(group.positionCount) - 1;
                }
                group.renderVertices[i].positionIndex = positionIndex;
            }
        } else {
            for (int i = 0; i < group.renderVertices.size(); ++i) {
                group.renderVertices[i].positionIndex =
                    (i < int(group.positionCount)) ? i : int(group.positionCount) - 1;
            }
        }
    }

    // Поиск массива нормалей по позициям: float3, длина каждой тройки ~1.
    if (havePositions && group.positionNormals.isEmpty()) {
        auto tryAsNormals = [&](quint32 expectedCount, int &foundTag) -> bool {
            for (const QPair<int, QByteArray> &entry : unknownArrays) {
                const QByteArray &payload = entry.second;
                if (payload.size() < 12 || payload.size() % 12 != 0) {
                    continue;
                }
                if (quint32(payload.size() / 12) != expectedCount || expectedCount == 0) {
                    continue;
                }
                bool allUnit = true;
                for (quint32 i = 0; i < expectedCount; ++i) {
                    const uchar *p = reinterpret_cast<const uchar *>(payload.constData()) + int(i) * 12;
                    const float nx = geomReadF32(p);
                    const float ny = geomReadF32(p + 4);
                    const float nz = geomReadF32(p + 8);
                    const float len2 = nx * nx + ny * ny + nz * nz;
                    if (len2 < 0.85f || len2 > 1.15f) {
                        allUnit = false;
                        break;
                    }
                }
                if (allUnit) {
                    foundTag = entry.first;
                    group.positionNormals.resize(int(expectedCount) * 3);
                    for (quint32 i = 0; i < expectedCount; ++i) {
                        const uchar *p = reinterpret_cast<const uchar *>(payload.constData()) + int(i) * 12;
                        group.positionNormals[int(i) * 3 + 0] = geomReadF32(p);
                        group.positionNormals[int(i) * 3 + 1] = geomReadF32(p + 4);
                        group.positionNormals[int(i) * 3 + 2] = geomReadF32(p + 8);
                    }
                    return true;
                }
            }
            return false;
        };
        int foundTag = 0;
        if (tryAsNormals(group.positionCount, foundTag)
            || tryAsNormals(quint32(group.renderVertices.size()), foundTag)) {
            qCritical() << "MODEL: нормали взяты из массива тега" << foundTag;
        } else {
            QString dump;
            for (const QPair<int, QByteArray> &entry : unknownArrays) {
                dump += QStringLiteral(" tag%1:%2").arg(entry.first).arg(entry.second.size());
            }
            qCritical().noquote() << "MODEL: массив нормалей не найден — нормали из байтов вершин." << dump;
        }
    }

    return havePositions && haveVertices && haveTriangles;
}

static bool geomPayloadStartsWithScalar(const QByteArray &payload)
{
    GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()), payload.size());
    GeomRecord inner;
    return reader.next(inner) && inner.tag == 2 && inner.payload.size() == 4;
}

static bool geomParseMeshBlock(const QByteArray &payload, GeomMesh &mesh)
{
    mesh.groups.clear();

    GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()), payload.size());
    GeomRecord record;
    while (reader.next(record)) {
        if (record.tag == 1 && !record.payload.isEmpty()) {
            GeomGroup group;
            if (geomParseGroupBlock(record.payload, group)) {
                mesh.groups.append(group);
            } else {
                qCritical() << "GEOMETRY: группа без позиций/вершин/треугольников пропущена";
            }
        } else if (record.tag == 2 && record.payload.size() > 4 && geomPayloadStartsWithScalar(record.payload)) {
            // Запасной путь: список групп без обрамляющего блока.
            GeomMesh nested;
            if (geomParseMeshBlock(record.payload, nested)) {
                mesh.groups += nested.groups;
            }
        }
        // Прочее (число групп tag2 и служебное) — игнорируем.
    }
    return !mesh.groups.isEmpty();
}

static void geomParseMeshList(const QByteArray &payload, GeomModel &model)
{
    GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()), payload.size());
    GeomRecord record;
    while (reader.next(record)) {
        if (record.tag == 1 && !record.payload.isEmpty()) {
            GeomMesh mesh;
            if (geomParseMeshBlock(record.payload, mesh)) {
                model.meshes.append(mesh);
            }
        } else if (record.tag == 2 && record.payload.size() > 4 && geomPayloadStartsWithScalar(record.payload)) {
            geomParseMeshList(record.payload, model);
        }
    }
}

static bool geomParseGeometry(const QByteArray &buffer, GeomModel &model)
{
    model.version = 0;
    model.meshes.clear();

    GeomRecordReader reader(reinterpret_cast<const uchar *>(buffer.constData()), buffer.size());
    GeomRecord record;
    while (reader.next(record)) {
        if (record.tag == 4 && record.payload.size() == 4) {
            model.version = geomReadU32(reinterpret_cast<const uchar *>(record.payload.constData()));
        } else if (record.tag == 1 && !record.payload.isEmpty()) {
            geomParseMeshList(record.payload, model);
        }
        // Завершающие пустые записи — игнор.
    }
    return !model.meshes.isEmpty();
}

// ---- Отладочный дамп дерева записей (совместимо с Qt старше 5.9) ----

static bool geomRecordPayloadWalkable(const QByteArray &payload)
{
    if (payload.size() <= 4) {
        return false;
    }
    GeomRecordReader reader(reinterpret_cast<const uchar *>(payload.constData()), payload.size());
    GeomRecord record;
    int count = 0;
    while (reader.next(record)) {
        if (++count > 64) {
            return false;
        }
    }
    return count >= 2;
}

static QString geomHexPreview(const QByteArray &payload)
{
    // Без toHex(char): перегрузка с разделителем появилась только в Qt 5.9.
    const QByteArray hex = payload.left(12).toHex();
    const QString text = QString::fromLatin1(hex);
    QString spaced;
    for (int i = 0; i < text.length(); i += 2) {
        if (!spaced.isEmpty()) {
            spaced += QLatin1Char(' ');
        }
        spaced += text.mid(i, 2);
    }
    return spaced;
}

static void geomDumpRecordTree(const uchar *data, int length, int depth)
{
    if (depth > 5) {
        return;
    }
    GeomRecordReader reader(data, length);
    GeomRecord record;
    while (reader.next(record)) {
        const QString pad = QString(depth * 2, QLatin1Char(' '));
        QString preview;
        if (!record.payload.isEmpty()) {
            preview = geomHexPreview(record.payload);
            if (record.payload.size() > 12) {
                preview += QStringLiteral(" ...");
            }
        }
        qCritical().noquote() << QStringLiteral("%1tag %2, payload %3 байт: %4")
                                     .arg(pad).arg(record.tag).arg(record.payload.size()).arg(preview);
        if (depth < 5 && geomRecordPayloadWalkable(record.payload)) {
            geomDumpRecordTree(reinterpret_cast<const uchar *>(record.payload.constData()),
                               record.payload.size(), depth + 1);
        }
    }
}

// ---- Сборка SMD ----

struct GeomLink {
    int bone;
    float weight;
};

static void geomPickLinks(const GeomSkinBind *bind, QVector<GeomLink> &out)
{
    out.clear();
    if (bind == nullptr) {
        return;
    }
    // Как в эталоне: вес = байт/255, без нормировки. Float-веса используем,
    // только если в записи они реально заполнены.
    float floatSum = 0.0f;
    for (int k = 0; k < 4; ++k) {
        floatSum += bind->weight[k];
    }
    const bool useFloats = floatSum > 1e-4f;
    for (int k = 0; k < 4; ++k) {
        if (bind->bone[k] >= 100000) {
            continue;
        }
        GeomLink link;
        link.bone = int(bind->bone[k]);
        link.weight = useFloats ? bind->weight[k] : float(bind->weightByte[k]) / 255.0f;
        if (link.weight <= 0.0f) {
            continue;
        }
        out.append(link);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const GeomLink &a, const GeomLink &b) { return a.weight > b.weight; });
    if (out.size() > 4) {
        out.resize(4);
    }
}

static QString geomNumber7(float value)
{
    if (value == 0.0f) {
        return QStringLiteral("0.0000000"); // минус-ноль в эталоне не пишется
    }
    return QString::number(double(value), 'f', 7);
}

static QByteArray geomVertexLine(const GeomGroup &group, int renderIndex)
{
    const GeomRenderVertex vertex = group.renderVertices.at(renderIndex);
    const int positionIndex = qBound(0, vertex.positionIndex,
                                     qMax(0, int(group.positionCount) - 1));

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    const int base = positionIndex * 3;
    if (base + 2 < group.positions.size()) {
        x = group.positions.at(base);
        y = group.positions.at(base + 1);
        z = group.positions.at(base + 2);
    }

    // Нормали: приоритет — float3-массив по позициям, иначе байты вершины.
    float nx = vertex.nx;
    float ny = vertex.ny;
    float nz = vertex.nz;
    if (base + 2 < group.positionNormals.size()) {
        nx = group.positionNormals.at(base);
        ny = group.positionNormals.at(base + 1);
        nz = group.positionNormals.at(base + 2);
    }

    // V инвертируется, как в эталоне: V = -(int16/2048).
    float u = vertex.u;
    float v = -vertex.v;
    if (C_GEOMETRY_SMD_FLIP_U) {
        u = -u;
    }

    QVector<GeomLink> links;
    if (positionIndex < group.skin.size()) {
        geomPickLinks(&group.skin.at(positionIndex), links);
    }
    const int parent = links.isEmpty() ? 0 : links.at(0).bone;

    // Отступ в два пробела, 7 знаков после запятой — как в эталоне.
    QString line = QStringLiteral("  %1 %2 %3 %4 %5 %6 %7 %8 %9")
                       .arg(parent)
                       .arg(geomNumber7(x), geomNumber7(y), geomNumber7(z),
                            geomNumber7(nx), geomNumber7(ny), geomNumber7(nz),
                            geomNumber7(u), geomNumber7(v));
    // Блок весов пишется ВСЕГДА, даже при одной кости: count bone weight ...
    if (links.isEmpty()) {
        line += QStringLiteral(" 1 %1 1.0000000").arg(parent);
    } else {
        line += QStringLiteral(" %1").arg(links.size());
        for (const GeomLink &link : links) {
            line += QStringLiteral(" %1 %2").arg(link.bone).arg(geomNumber7(link.weight));
        }
    }
    return line.toLatin1() + '\n';
}

static void geomCollectUsedBones(const GeomModel &model, QSet<int> &usedBones)
{
    for (const GeomMesh &mesh : model.meshes) {
        for (const GeomGroup &group : mesh.groups) {
            for (const GeomSkinBind &bind : group.skin) {
                for (int k = 0; k < 4; ++k) {
                    if (bind.weight[k] > 1e-3f && bind.bone[k] < 100000) {
                        usedBones.insert(int(bind.bone[k]));
                    }
                }
            }
        }
    }
}

static QSet<int> geomNodeIdsFromBlock(const QByteArray &nodesBlock)
{
    QSet<int> ids;
    const QList<QByteArray> lines = nodesBlock.split('\n');
    for (const QByteArray &rawLine : lines) {
        const QByteArray trimmed = rawLine.trimmed();
        if (trimmed.isEmpty() || trimmed == "nodes" || trimmed == "end") {
            continue;
        }
        const QList<QByteArray> tokens = trimmed.split(' ');
        if (tokens.isEmpty()) {
            continue;
        }
        bool ok = false;
        const int id = tokens.first().toInt(&ok);
        if (ok) {
            ids.insert(id);
        }
    }
    return ids;
}

// Строка nodes к формату эталона: два пробела, одинарные пробелы, 7 знаков не трогаем.
static QByteArray geomReformatNodeLine(const QByteArray &rawLine)
{
    QList<QByteArray> tokens;
    const QList<QByteArray> parts = rawLine.trimmed().split(' ');
    for (const QByteArray &part : parts) {
        if (!part.isEmpty()) {
            tokens.append(part);
        }
    }
    if (tokens.size() < 3) {
        return rawLine;
    }
    bool okId = false;
    bool okParent = false;
    const int id = tokens.first().toInt(&okId);
    const int parent = tokens.last().toInt(&okParent);
    if (!okId || !okParent) {
        return rawLine;
    }
    const int quote1 = rawLine.indexOf('\"');
    const int quote2 = rawLine.lastIndexOf('\"');
    if (quote1 < 0 || quote2 <= quote1) {
        return rawLine;
    }
    const QString name = QString::fromLatin1(rawLine.mid(quote1, quote2 - quote1 + 1));
    return QStringLiteral("  %1 %2 %3").arg(id).arg(name).arg(parent).toLatin1();
}

// Строка skeleton к формату эталона: id + 6 чисел с 7 знаками.
static QByteArray geomReformatSkeletonLine(const QByteArray &rawLine)
{
    QList<QByteArray> tokens;
    const QList<QByteArray> parts = rawLine.trimmed().split(' ');
    for (const QByteArray &part : parts) {
        if (!part.isEmpty()) {
            tokens.append(part);
        }
    }
    if (tokens.size() < 7) {
        return rawLine;
    }
    bool ok = false;
    const int id = tokens.first().toInt(&ok);
    if (!ok) {
        return rawLine;
    }
    QString out = QStringLiteral("  %1").arg(id);
    for (int i = 1; i < 7; ++i) {
        out += ' ' + QString::number(tokens.at(i).toDouble(), 'f', 7);
    }
    return out.toLatin1();
}

// Пишет итоговый MODEL.smd: nodes, skeleton, секция triangles.
// При haveMesh треугольники берутся из разобранной модели; иначе в файл
// дословно дописывается готовая секция trianglesBlock (smd-источник).
static bool geomWriteGeometrySmd(const QString &outputFilePath,
                                 const GeomModel &model,
                                 bool haveMesh,
                                 const QByteArray &nodesBlock,
                                 const QVector<QByteArrayList> &frames,
                                 const QByteArray &trianglesBlock,
                                 const QStringList &materialNames)
{
    QSet<int> usedBones;
    if (haveMesh) {
        geomCollectUsedBones(model, usedBones);
    }
    const int maxUsedBone = usedBones.isEmpty()
                                ? 0 : *std::max_element(usedBones.constBegin(), usedBones.constEnd());

    QByteArray smd;
    smd += "version 1\n";

    // ---- nodes: из анимации, с добором костей, отсутствующих в ней ----
    // Блок nodesBlock уже содержит заголовок "nodes" и "end" — свою обёртку не пишем.
    if (!nodesBlock.isEmpty()) {
        const QSet<int> knownIds = geomNodeIdsFromBlock(nodesBlock);
        const QList<QByteArray> nodeLines = nodesBlock.split('\n');
        for (const QByteArray &nodeLine : nodeLines) {
            const QByteArray trimmed = nodeLine.trimmed();
            if (trimmed.isEmpty()) {
                continue;
            }
            if (trimmed == "end") {
                QList<int> missingIds = (usedBones - knownIds).values();
                missingIds.removeAll(0);
                std::sort(missingIds.begin(), missingIds.end());
                for (int boneId : missingIds) {
                    smd += QString("  %1 \"bone_%1\" 0\n").arg(boneId).toLatin1();
                    qCritical() << "GEOMETRY: кость" << boneId
                                << "есть в skin, но нет в nodes — добавлена как bone_" << boneId;
                }
            }
            smd += geomReformatNodeLine(nodeLine) + '\n';
        }
    } else {
        smd += "nodes\n";
        smd += "  0 \"root\" -1\n";
        for (int boneId = 1; boneId <= maxUsedBone; ++boneId) {
            smd += QString("  %1 \"bone_%1\" 0\n").arg(boneId).toLatin1();
        }
        smd += "end\n";
    }

    // ---- skeleton: привязочная поза (первый кадр SKELETON), не анимация ----
    smd += "skeleton\n";
    smd += "time 0\n";
    if (!frames.isEmpty()) {
        const QByteArrayList &frameLines = frames.first();
        for (const QByteArray &frameLine : frameLines) {
            smd += geomReformatSkeletonLine(frameLine);
            smd += '\n';
        }
        qCritical() << "GEOMETRY: привязочная поза взята из SKELETON";
    } else {
        smd += "  0 0.0000000 0.0000000 0.0000000 0.0000000 0.0000000 0.0000000\n";
        for (int boneId = 1; boneId <= maxUsedBone; ++boneId) {
            smd += QString("  %1 0.0000000 0.0000000 0.0000000 0.0000000 0.0000000 0.0000000\n")
            .arg(boneId).toLatin1();
        }
        qCritical() << "GEOMETRY: ВНИМАНИЕ — привязочной позы нет, записан нулевой кадр";
    }
    smd += "end\n";

    // ---- треугольники и материалы: ОДНА секция triangles, материал — строкой ----
    qint64 skippedTriangles = 0;
    if (haveMesh) {
        smd += "triangles\n";
        int groupIndex = 0;
        for (const GeomMesh &mesh : model.meshes) {
            for (const GeomGroup &group : mesh.groups) {
                const QString materialName = (groupIndex < materialNames.size())
                ? materialNames.at(groupIndex)
                : QStringLiteral("TEXTURE_%1").arg(groupIndex + 1, 3, 10, QChar('0'));
                const QByteArray materialLine = (materialName + '\n').toLatin1();
                for (const GeomTriangle &triangle : group.triangles) {
                    bool indicesOk = true;
                    for (int k = 0; k < 3; ++k) {
                        if (triangle.renderVertex[k] < 0
                            || triangle.renderVertex[k] >= group.renderVertices.size()) {
                            indicesOk = false;
                        }
                    }
                    if (!indicesOk) {
                        ++skippedTriangles;
                        continue;
                    }
                    smd += materialLine;
                    for (int k = 0; k < 3; ++k) {
                        smd += geomVertexLine(group, triangle.renderVertex[k]);
                    }
                }
                ++groupIndex;
            }
        }
        smd += "end\n";
        if (skippedTriangles > 0) {
            qCritical() << "GEOMETRY: пропущено треугольников с битыми индексами:" << skippedTriangles;
        }
    } else {
        smd += trianglesBlock; // готовая секция triangles из smd-источника
    }

    QFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCritical() << "MODEL: не удалось записать файл:" << outputFilePath;
        return false;
    }
    outFile.write(smd);
    outFile.close();

    // Проверка: перечитываем файл и считаем секции — в логе видно
    // фактическое содержимое, а не размер буфера.
    int writtenTriangleSections = 0;
    qint64 writtenVertexLines = 0;
    QString firstVertexSample;
    QFile checkFile(outputFilePath);
    if (checkFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        bool insideMesh = false;
        while (!checkFile.atEnd()) {
            const QByteArray rawLine = checkFile.readLine();
            const QByteArray trimmed = rawLine.trimmed();
            if (trimmed == "triangles") {
                ++writtenTriangleSections;
                insideMesh = true;
            } else if (insideMesh) {
                if (trimmed == "end") {
                    insideMesh = false;
                } else if (rawLine.startsWith("  ")) {
                    // строка вершины: две ведущие пробела; имя материала идёт без отступа
                    ++writtenVertexLines;
                    if (firstVertexSample.isEmpty()) {
                        firstVertexSample = QString::fromLatin1(trimmed.left(120));
                    }
                }
            }
        }
        checkFile.close();
    }

    qCritical() << "MODEL: записан" << outputFilePath << "-" << smd.size() << "байт"
                << "| секций triangles" << writtenTriangleSections
                << "| строк вершин" << writtenVertexLines;
    if (haveMesh && writtenTriangleSections == 0) {
        qCritical() << "MODEL: ВНИМАНИЕ — в файле нет секции triangles, меш не записан";
    } else if (!firstVertexSample.isEmpty()) {
        qCritical().noquote() << "MODEL: первая вершина меша:" << firstVertexSample;
    }
    return true;
}

// Имя материала по имени файла текстуры группы:
// "TEXTURE_001+++001+...+Peasant.tga.dds" -> "TEXTURE_001",
// "TEXTURE_001.dds" -> "TEXTURE_001".
static QString geomMaterialNameFromTexture(const QString &fileName)
{
    const int separatorIndex = fileName.indexOf(C_GROUP_SEPARATOR);
    QString base = (separatorIndex >= 0) ? fileName.left(separatorIndex) : fileName;
    const int dotIndex = base.indexOf(QLatin1Char('.'));
    if (dotIndex >= 0) {
        base = base.left(dotIndex);
    }
    return base;
}

// Диапазон вершин: показывает, что позиции не выродились в ноль.
static void geomLogModelBounds(const GeomModel &model)
{
    float minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    bool any = false;
    for (const GeomMesh &mesh : model.meshes) {
        for (const GeomGroup &group : mesh.groups) {
            const int positionCount = group.positions.size();
            for (int i = 0; i + 2 < positionCount; i += 3) {
                const float x = group.positions.at(i);
                const float y = group.positions.at(i + 1);
                const float z = group.positions.at(i + 2);
                if (!any) {
                    minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
                    any = true;
                    continue;
                }
                minX = qMin(minX, x); maxX = qMax(maxX, x);
                minY = qMin(minY, y); maxY = qMax(maxY, y);
                minZ = qMin(minZ, z); maxZ = qMax(maxZ, z);
            }
        }
    }
    if (!any) {
        qCritical() << "MODEL: в модели нет позиций — меш пустой";
        return;
    }
    qCritical().noquote() << QStringLiteral("MODEL: диапазон вершин X[%1; %2] Y[%3; %4] Z[%5; %6]")
                                 .arg(QString::number(minX, 'f', 2), QString::number(maxX, 'f', 2),
                                      QString::number(minY, 'f', 2), QString::number(maxY, 'f', 2),
                                      QString::number(minZ, 'f', 2), QString::number(maxZ, 'f', 2));
    if (maxX - minX <= 1e-6f && maxY - minY <= 1e-6f && maxZ - minZ <= 1e-6f) {
        qCritical() << "MODEL: ВНИМАНИЕ — все вершины в одной точке";
    }
}

// Конвертирует SKELETON*.gr2 в smd с привязочной позой. Режим запуска —
// ровно тот же, что у конвертации анимаций (GR2_ANIM_MODE=2): он работает
// без единого окна. Запуск без этих переменных приводит к тому, что
// Noesis открывает свой интерфейс с выбором файлов — второй проход убран.
static bool geomConvertSkeletonGr2(const QString &gr2Path, const QString &outSmdPath)
{
    const QString noesisExe = g_rootDir + QLatin1Char('/') + C_DIR_PROGRAMMS
                              + QLatin1Char('/') + C_DIR_NOESIS + QLatin1Char('/') + C_FILE_NOESIS;
    if (!QFileInfo::exists(noesisExe)) {
        qCritical() << "SKELETON: Noesis не найден:" << noesisExe;
        return false;
    }
    const QDir dir = QFileInfo(gr2Path).absoluteDir();
    QFile::remove(outSmdPath);
    QFile::remove(dir.filePath(C_FILE_ANIM_SEQ));

    QProcess process;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(C_ENV_NOESIS_MODE, C_VALUE_NOESIS_MODE);
    env.insert(C_ENV_NOESIS_TRACK, C_VALUE_NOESIS_TRACK);
    process.setProcessEnvironment(env);
    process.setProgram(noesisExe);
    process.setArguments({C_ARG_NOESIS_CONVERT, gr2Path, outSmdPath});
    process.start();
    if (!process.waitForStarted(10000) || !process.waitForFinished(-1)) {
        qCritical() << "SKELETON: не удалось запустить Noesis для:" << gr2Path;
        return false;
    }

    // Результат может прийти под целевым именем, Anim_mainsequence.smd
    // или новым .smd в каталоге — как у анимаций.
    QString produced;
    if (QFile::exists(outSmdPath)) {
        produced = outSmdPath;
    } else if (QFile::exists(dir.filePath(C_FILE_ANIM_SEQ))) {
        produced = dir.filePath(C_FILE_ANIM_SEQ);
    } else {
        for (const QString &f : dir.entryList(QStringList() << QStringLiteral("*") + C_EXT_SMD,
                                              QDir::Files)) {
            produced = dir.filePath(f);
            break;
        }
    }
    if (produced.isEmpty()) {
        qCritical() << "SKELETON: Noesis не экспортировал" << gr2Path;
        return false;
    }
    if (produced != outSmdPath) {
        QFile::remove(outSmdPath);
        QFile::rename(produced, outSmdPath);
    }

    QVector<QByteArrayList> checkFrames;
    readSmdSkeletonFrames(outSmdPath, checkFrames);
    if (checkFrames.isEmpty()) {
        qCritical() << "SKELETON: в экспорте нет кадра скелета:" << outSmdPath;
        QFile::remove(outSmdPath);
        return false;
    }
    return true;
}

// Собирает итоговый MODEL.smd одной группы Model00N. Возвращает false, если
// геометрия в группе есть, но собрать её не удалось.
static bool buildGeometrySmdInModelDir(const QString &modelDirPath)
{
    QDir modelDir(modelDirPath);
    const QStringList geometryNames = modelDir.entryList(
        QStringList() << C_GROUP_PREFIX_GEOMETRY + QStringLiteral("*"),
        QDir::Files, QDir::Name);

    QStringList binaryPaths;
    QStringList smdSourcePaths;
    const QRegularExpression ownOutputPattern(
        QStringLiteral("^MODEL(_\\d+)?\\.smd$"), QRegularExpression::CaseInsensitiveOption);

    for (const QString &fileName : geometryNames) {
        if (fileName.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
            // Свои результаты пропускаем; smd-ресурс — запасной источник меша.
            if (!ownOutputPattern.match(fileName).hasMatch()) {
                smdSourcePaths.append(modelDir.filePath(fileName));
            }
            continue;
        }
        binaryPaths.append(modelDir.filePath(fileName));
    }

    if (binaryPaths.isEmpty() && smdSourcePaths.isEmpty()) {
        return true; // геометрии в группе нет — собирать нечего
    }

    // Текстуры группы — для проверки соответствия числу групп.
    const QStringList textureNames = modelDir.entryList(
        QStringList() << C_GROUP_PREFIX_TEXTURE + QStringLiteral("*"), QDir::Files, QDir::Name);

    // nodes и привязочная поза: из SKELETON группы, запасной путь — nodes из ANIMATION.
    QByteArray nodesBlock;
    QVector<QByteArrayList> frames;

    QString bindSkeletonPath;
    const QStringList skeletonNames = modelDir.entryList(
        QStringList() << C_GROUP_PREFIX_SKELETON + QStringLiteral("*"), QDir::Files, QDir::Name);
    for (const QString &skelName : skeletonNames) {
        if (skelName.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
            bindSkeletonPath = modelDir.filePath(skelName);
            break;
        }
    }
    if (bindSkeletonPath.isEmpty()) {
        for (const QString &skelName : skeletonNames) {
            if (!skelName.endsWith(C_EXT_GR2, Qt::CaseInsensitive)) {
                continue;
            }
            const QString outPath = modelDir.filePath(QStringLiteral("SKELETON.smd"));
            if (geomConvertSkeletonGr2(modelDir.filePath(skelName), outPath)) {
                bindSkeletonPath = outPath;
                break;
            }
        }
    }
    if (!bindSkeletonPath.isEmpty()) {
        readSmdSkeletonFrames(bindSkeletonPath, frames);
        readSmdNodesSection(bindSkeletonPath, nodesBlock);
        qCritical() << "MODEL: привязочная поза из" << QFileInfo(bindSkeletonPath).fileName();
    }
    if (nodesBlock.isEmpty()) {
        const QStringList animNames = modelDir.entryList(
            QStringList() << C_GROUP_PREFIX_ANIMATION + QStringLiteral("*"), QDir::Files, QDir::Name);
        for (const QString &animName : animNames) {
            if (!animName.endsWith(C_EXT_SMD, Qt::CaseInsensitive)) {
                continue;
            }
            if (readSmdNodesSection(modelDir.filePath(animName), nodesBlock)) {
                break;
            }
        }
    }
    qCritical() << "MODEL: кадров привязочной позы:" << frames.size();

    // Разбор всех бинарных GEOMETRY группы.
    QVector<GeomModel> models;
    bool parseFailed = false;
    for (const QString &binaryPath : binaryPaths) {
        QFile file(binaryPath);
        if (!file.open(QIODevice::ReadOnly)) {
            qCritical() << "MODEL: не удалось открыть" << binaryPath;
            parseFailed = true;
            continue;
        }
        const QByteArray buffer = file.readAll();
        file.close();

        GeomModel model;
        if (!geomParseGeometry(buffer, model)) {
            qCritical() << "MODEL: не удалось разобрать" << binaryPath << "— дерево записей:";
            geomDumpRecordTree(reinterpret_cast<const uchar *>(buffer.constData()),
                               buffer.size(), 0);
            parseFailed = true;
            continue;
        }

        int groupCount = 0;
        qint64 vertexCount = 0;
        qint64 triangleCount = 0;
        for (const GeomMesh &mesh : model.meshes) {
            groupCount += mesh.groups.size();
            for (const GeomGroup &group : mesh.groups) {
                vertexCount += group.renderVertices.size();
                triangleCount += group.triangles.size();
            }
        }
        qCritical() << "MODEL:" << QFileInfo(binaryPath).fileName()
                    << "— версия" << model.version
                    << "| мешей" << model.meshes.size()
                    << "| групп" << groupCount
                    << "| вершин" << vertexCount
                    << "| треугольников" << triangleCount;
        geomLogModelBounds(model);
        models.append(model);
    }

    // Материалы по группам: строка k карты _materials.txt — имя материала
    // k-й группы геометрии (префикс первой, diffuse, текстуры k-го
    // материала). Без карты — fallback по порядку TEXTURE_00N.
    int totalGroups = 0;
    for (const GeomModel &model : models) {
        for (const GeomMesh &mesh : model.meshes) {
            totalGroups += mesh.groups.size();
        }
    }

    QStringList materialNames;
    {
        QFile materialMapFile(modelDir.filePath(C_FILE_MATERIAL_MAP));
        if (materialMapFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            while (!materialMapFile.atEnd()) {
                const QString mapLine = QString::fromLatin1(materialMapFile.readLine()).trimmed();
                if (!mapLine.isEmpty()) {
                    materialNames.append(mapLine);
                }
            }
        }
    }

    if (materialNames.isEmpty()) {
        for (int groupIndex = 0; groupIndex < totalGroups; ++groupIndex) {
            materialNames.append(QStringLiteral("TEXTURE_%1")
                                     .arg(groupIndex + 1, 3, 10, QLatin1Char('0')));
        }
        if (totalGroups > 0 && textureNames.size() != totalGroups) {
            qCritical() << "MODEL: текстур" << textureNames.size() << "| групп" << totalGroups
                        << "— карты материалов нет, материалы названы по порядку TEXTURE_00N";
        }
    } else {
        const int materialCount = materialNames.size();
        while (materialNames.size() < totalGroups) {
            materialNames.append(materialNames.last()); // кусков больше, чем материалов
        }
        if (materialCount != totalGroups) {
            qCritical() << "MODEL: материалов" << materialCount << "| групп" << totalGroups
                        << "— имена материалов взяты из" << C_FILE_MATERIAL_MAP;
        }
    }

    // Запись результата. Бинарные GEOMETRY сохраняются — источник для
    // повторных прогонов, вся информация дублируется в MODEL.smd.
    bool allWritten = true;
    for (int modelIndex = 0; modelIndex < models.size(); ++modelIndex) {
        const QString outputFileName = (models.size() == 1)
        ? QStringLiteral("MODEL.smd")
        : QString("MODEL_%1.smd").arg(modelIndex + 1, 3, 10, QLatin1Char('0'));
        const QString outputFilePath = modelDir.filePath(outputFileName);

        if (!geomWriteGeometrySmd(outputFilePath, models.at(modelIndex), true,
                                  nodesBlock, frames, QByteArray(), materialNames)) {
            allWritten = false;
        }
    }

    // Запасной путь: бинарника нет, но GEOMETRY уже лежит smd-файлом —
    // переносим его секцию triangles как есть.
    if (models.isEmpty() && !smdSourcePaths.isEmpty()) {
        QFile sourceFile(smdSourcePaths.first());
        if (!sourceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qCritical() << "MODEL: не удалось открыть smd-источник:" << smdSourcePaths.first();
            return false;
        }
        QByteArray trianglesBlock;
        bool inTriangles = false;
        while (!sourceFile.atEnd()) {
            const QByteArray line = sourceFile.readLine();
            const QByteArray trimmed = line.trimmed();
            if (!inTriangles) {
                if (trimmed.startsWith("triangle")) {
                    inTriangles = true;
                    trianglesBlock += line;
                }
                continue;
            }
            trianglesBlock += line;
        }
        sourceFile.close();

        if (trianglesBlock.isEmpty()) {
            qCritical() << "MODEL: в smd-источнике нет секции triangles:" << smdSourcePaths.first();
            return false;
        }

        const QStringList fallbackMaterials = textureNames.isEmpty()
                                                  ? QStringList() << QStringLiteral("TEXTURE_001")
                                                  : QStringList() << geomMaterialNameFromTexture(textureNames.first());
        allWritten = geomWriteGeometrySmd(modelDir.filePath(QStringLiteral("MODEL.smd")),
                                          GeomModel(), false, nodesBlock, frames,
                                          trianglesBlock, fallbackMaterials);
    }

    return allWritten && !parseFailed;
}

// Собирает MODEL.smd во всех группах Model00N существа: материалы —
// по карте C_FILE_MATERIAL_MAP, записанной на этапе «модели».
// Возвращает число групп, где собрать не удалось.
static int buildGeometrySmdInCreatureFinalDir(const QString &creatureFinalDirPath)
{
    int failures = 0;

    QDir creatureDir(creatureFinalDirPath);
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);

    for (const QString &modelDirName : modelDirNames) {
        if (!buildGeometrySmdInModelDir(creatureDir.filePath(modelDirName))) {
            ++failures;
        }
    }
    return failures;
}


// ============================================================
// Сшивка и запись одного существа.
// Порядок строго такой:
//   1. загрузили документ из кэша -> глубокая копия;
//   2. в памяти: сшивка href, разворот циклов, замена uid;
//   3. дочистка: uid во вшитых копиях, SrcName в кавычки;
//   4. переносим упомянутые файлы в папку существа
//      (имена не меняются, bin-файлам дописывается расширение
//      по каталогу: Sounds -> .wav, Skeletons и animations -> .gr2),
//      переписываем абсолютные пути на новые;
//   5. конвертируем анимации в папке существа:
//      конвертация -> переименование Anim_mainsequence.smd ->
//      удаление .gr2; несостоявшиеся конвертации оставляют .gr2;
//   6. синхронизируем документ: пути на удалённые .gr2 -> .smd;
//   7. строим дерево по обновлённому документу: tree и
//      <Существо>_tree.txt копируют уже .smd и показывают .smd;
//   8. из готового tree собираем группы моделей в
//      data-final/<Существо>/Model001, Model002, ...;
//      сшиваем анимации каждой группы в ANIMATION.smd;
//      собираем MODEL.smd;
//      после сборки в группе остаются MODEL*.smd,
//      ANIMATION.smd и TEXTURE*;
//      очищаем имена файлов: NAME+++NNN+... -> NAME[.ext],
//      для .smd номер сохраняется (GEOMETRY+++001.smd);
//   9. пишем два файла: отфильтрованный (только строки с ",
//      плюс теги-обёртки из C_FILTER_KEEP_TAGS) и полный, без фильтрации.
// ============================================================

// ============================================================
// Очистка групп после сборки: в каждой Model00N остаются только
// MODEL*.smd, ANIMATION.smd и TEXTURE*. Каталоги не трогаются.
// Внимание: после очистки повторный прогон по готовым папкам
// не сможет пересобрать MODEL.smd — бинарные GEOMETRY и
// SKELETON удалены. Конвейер должен идти с нуля.
// ============================================================

static int cleanupModelDirRecursive(const QDir &dir)
{
    int removedCount = 0;
    const QFileInfoList entries =
        dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        if (entry.isDir()) {
            removedCount += cleanupModelDirRecursive(QDir(entry.absoluteFilePath()));
            continue;
        }
        const QString fileName = entry.fileName();
        const bool keep =
            (fileName.startsWith(QStringLiteral("MODEL"), Qt::CaseInsensitive)
             && fileName.endsWith(C_EXT_SMD, Qt::CaseInsensitive))
            || fileName.compare(C_FILE_ANIMATION_MERGED, Qt::CaseInsensitive) == 0
            || fileName.startsWith(C_GROUP_PREFIX_TEXTURE, Qt::CaseInsensitive);
        if (keep) {
            continue;
        }
        if (QFile::remove(entry.absoluteFilePath())) {
            ++removedCount;
        } else {
            qCritical() << "Очистка: не удалось удалить" << entry.absoluteFilePath();
        }
    }
    return removedCount;
}

// Обходит все группы Model00N существа и чистит каждую.
static void cleanupModelDirs(const QString &creatureFinalDirPath)
{
    QDir creatureDir(creatureFinalDirPath);
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);

    for (const QString &modelDirName : modelDirNames) {
        const int removed = cleanupModelDirRecursive(QDir(creatureDir.filePath(modelDirName)));
        qCritical() << "Очистка:" << modelDirName << "— удалено файлов:" << removed;
    }
}


// ============================================================
// Этап «Blender»: сборка .blend из готовой группы Model00N.
// Вход: очищенная группа — MODEL*.smd, ANIMATION*.smd, TEXTURE*.
// Выход: <Model00N>.blend на уровень выше (в data-final/<Существо>),
// папка группы удаляется. При неудаче папка остаётся нетронутой —
// прогон можно повторить без пересборки конвейера.
// Импорт SMD выполняет Blender Source Tools: формат Valve, привязочная
// поза и веса читаются штатным аддоном без ручного пересбора.
// ============================================================

// Поиск Blender: константа, переменная окружения, Program Files.
static QString findBlenderExecutable()
{
    if (QFileInfo::exists(C_BLENDER_PATH)) {
        return C_BLENDER_PATH;
    }

    const QString environmentPath =
        qEnvironmentVariable(C_ENV_BLENDER_PATH.toUtf8().constData());
    if (!environmentPath.isEmpty() && QFileInfo::exists(environmentPath)) {
        return environmentPath;
    }

    for (const QString &baseDirPath : { QStringLiteral("C:/Program Files/Blender Foundation"),
                                       QStringLiteral("C:/Program Files (x86)/Blender Foundation") }) {
        QDirIterator blenderIterator(baseDirPath, QStringList() << QStringLiteral("blender.exe"),
                                     QDir::Files, QDirIterator::Subdirectories);
        if (blenderIterator.hasNext()) {
            return blenderIterator.next();
        }
    }
    return QString();
}

// Сборка .blend одной группы. Возвращает false, если собрать не удалось.
static bool buildBlendInModelDir(const QString &modelDirPath, const QString &blenderExecutablePath)
{
    QDir modelDir(modelDirPath);
    const QString modelName = modelDir.dirName();
    const QString creatureDirPath = QFileInfo(modelDirPath).absolutePath();

    const QStringList modelSmdNames =
        modelDir.entryList(QStringList() << C_PREFIX_MODEL_SMD + QStringLiteral("*") + C_EXT_SMD,
                           QDir::Files, QDir::Name);
    if (modelSmdNames.isEmpty()) {
        qCritical() << "Blend: в группе нет MODEL*.smd:" << modelDirPath;
        return false;
    }
    const QString modelSmdPath = modelDir.filePath(modelSmdNames.first());

    const QStringList animationSmdNames =
        modelDir.entryList(QStringList() << C_PREFIX_ANIMATION_SMD + QStringLiteral("*") + C_EXT_SMD,
                           QDir::Files, QDir::Name);
    const QString animationSmdPath =
        animationSmdNames.isEmpty() ? QString() : modelDir.filePath(animationSmdNames.first());

    // Результат сразу на уровень выше: data-final/<Существо>/Model00N.blend.
    const QString outBlendPath = creatureDirPath + QLatin1Char('/') + modelName + C_EXT_BLEND;
    QFile::remove(outBlendPath);

    // Скрипт пишется в папку модели и удаляется вместе с ней.
    const QString scriptPath = modelDir.filePath(C_FILE_BLEND_SCRIPT);
    {
        QFile scriptFile(scriptPath);
        if (!scriptFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            qCritical() << "Ошибка: не удалось записать скрипт:" << scriptPath;
            return false;
        }
        scriptFile.write(C_PY_BLEND_SCRIPT);
    }

    qCritical() << "[blender]" << modelDirPath;

    QProcess blenderProcess;
    blenderProcess.setProcessChannelMode(QProcess::MergedChannels);
    blenderProcess.setProgram(blenderExecutablePath);
    blenderProcess.setArguments({ QStringLiteral("--background"),
                                 QStringLiteral("--python"), scriptPath,
                                 QStringLiteral("--"),
                                 modelSmdPath, animationSmdPath, outBlendPath, modelDirPath });
    blenderProcess.start();

    if (!blenderProcess.waitForStarted(10000)) {
        qCritical() << "Blend: не удалось запустить Blender для:" << modelDirPath;
        return false;
    }

    // Вывод Blender печатается в общий лог целиком, включая строки PY_LOG
    // из скрипта: без них не видно ни диагностики альфы, ни списка мешей.
    // Пока процесс жив — читаем по мере поступления.
    while (blenderProcess.waitForReadyRead(500)) {
        const QStringList readyLines =
            QString::fromLocal8Bit(blenderProcess.readAll())
                .split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : readyLines) {
            const QString trimmed = line.trimmed();
            if (!trimmed.isEmpty()) {
                qCritical().noquote() << "[blender]" << trimmed;
            }
        }
    }
    // После waitForFinished в буфере QProcess остаётся хвост вывода —
    // дочитываем его обязательно, иначе всё, что скрипт напечатал в конце,
    // пропадает.
    blenderProcess.waitForFinished(-1);
    const QStringList tailLines =
        QString::fromLocal8Bit(blenderProcess.readAll())
            .split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : tailLines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            qCritical().noquote() << "[blender]" << trimmed;
        }
    }
    if (blenderProcess.exitStatus() != QProcess::NormalExit || blenderProcess.exitCode() != 0) {
        qCritical() << "Blend: Blender завершился с кодом" << blenderProcess.exitCode();
    }

    if (!QFile::exists(outBlendPath)) {
        qCritical() << "Blend: .blend не создан:" << modelDirPath;
        return false;
    }

    // Группа больше не нужна — модель упакована в .blend.
    const qint64 removedCount =
        QDir(modelDirPath).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
    if (!QDir(modelDirPath).removeRecursively()) {
        qCritical() << "Предупреждение: .blend собран, но папка не удалена:" << modelDirPath;
        return true;
    }
    qCritical() << "Blend:" << outBlendPath << "| удалено файлов в папке:" << removedCount;
    return true;
}

// Собирает .blend во всех группах Model00N существа.
// Возвращает число групп, где собрать не удалось.
static int buildBlendInCreatureFinalDir(const QString &creatureFinalDirPath)
{
    const QString blenderExecutablePath = findBlenderExecutable();
    if (blenderExecutablePath.isEmpty()) {
        qCritical() << "Blend: Blender не найден. Проверь" << C_BLENDER_PATH
                    << "или переменную окружения" << C_ENV_BLENDER_PATH;
        QDir creatureDir(creatureFinalDirPath);
        return creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                                     QDir::Dirs, QDir::Name).size();
    }

    int failures = 0;

    QDir creatureDir(creatureFinalDirPath);
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);

    for (const QString &modelDirName : modelDirNames) {
        if (!buildBlendInModelDir(creatureDir.filePath(modelDirName), blenderExecutablePath)) {
            ++failures;
        }
    }
    return failures;
}

static bool mergeAndExportCreature(const QString &creatureXdbPath)
{
    const QString creatureName   = QFileInfo(creatureXdbPath).baseName();
    const QString outputDirPath  = g_outputRootDir + QLatin1Char('/') + creatureName;
    const QString outputFilePath = outputDirPath + QLatin1Char('/') + creatureName + C_EXT_XDB;

    g_currentCreaturePath = creatureXdbPath;

    const XdbDocumentPtr loaded = loadXdbDocument(creatureXdbPath);
    if (!loaded->ok) {
        return false;
    }

    // Работаем на глубокой копии — кэш остаётся нетронутым.
    QDomDocument workingDocument = loaded->document.cloneNode(true).toDocument();

    QSet<QString> visiting;
    visiting.insert(creatureXdbPath);

    g_pathStack.clear();
    inlineXdbReferencesRecursively(workingDocument.documentElement(),
                                   creatureXdbPath,
                                   visiting, 0, true);

    // Дочищаем uid во вшитых копиях — всё ещё в памяти, файла ещё нет.
    replaceUidElementsRecursively(workingDocument.documentElement());

    // Оборачиваем SrcName в кавычки — тогда строки с ними
    // проходят фильтр записи по символу ".
    wrapSrcNameElementsRecursively(workingDocument.documentElement());

    // Переносим упомянутые файлы в папку существа и переписываем пути.
    QSet<QString> copiedFiles;
    const bool relocated = relocateFilesInElementRecursively(workingDocument.documentElement(),
                                                             outputDirPath, copiedFiles);
    if (!relocated) {
        qCritical() << "Предупреждение: часть файлов не удалось перенести:" << creatureXdbPath;
    }

    // Конвертация анимаций: только что перенесённые копии .gr2 из
    // bin/animations (bin/animation) -> .smd, затем удаление .gr2.
    QHash<QString, QString> gr2ToSmdPaths;
    g_conversionFailures += convertAnimationsInCreatureFolder(outputDirPath, gr2ToSmdPaths);

    // Синхронизация: документ ссылается на .smd, а не на удалённый .gr2.
    if (!gr2ToSmdPaths.isEmpty()) {
        rewriteConvertedPathsRecursively(workingDocument.documentElement(), gr2ToSmdPaths);
    }

    // Всё готово — только теперь создаём выходной каталог и файлы.
    if (!QDir().mkpath(outputDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outputDirPath;
        return false;
    }

    // Дерево строится ПОСЛЕ конвертации: копирует .smd и показывает .smd в txt.
    exportCreatureTree(workingDocument, outputDirPath, creatureName);

    // Группы моделей data-final/<Существо>/Model00N собираются из готового tree.
    exportCreatureModelGroups(outputDirPath, creatureName);

    // Сшивка анимаций каждой группы в один ANIMATION.smd.
    mergeAnimationsInCreatureFinalDir(g_finalRootDir + QLatin1Char('/') + creatureName);
    // Косметическая очистка имён файлов групп: GEOMETRY+++001+... -> GEOMETRY и т. п.
    renameExportedFilesInCreatureFinalDir(g_finalRootDir + QLatin1Char('/') + creatureName);
    // Итоговый MODEL.smd группы: меш из бинарной GEOMETRY + nodes и
    // привязочная поза из SKELETON + материалы TEXTURE_001, TEXTURE_002, ...
    g_geometrySmdFailures += buildGeometrySmdInCreatureFinalDir(
        g_finalRootDir + QLatin1Char('/') + creatureName);
    // После сборки в группе остаются MODEL*.smd, ANIMATION.smd и TEXTURE*.
    cleanupModelDirs(g_finalRootDir + QLatin1Char('/') + creatureName);
    // Сборка .blend из группы: импорт через Blender Source Tools, пакование
    // DDS, результат data-final/<Существо>/Model00N.blend, папка удаляется.
    g_blendFailures += buildBlendInCreatureFinalDir(
        g_finalRootDir + QLatin1Char('/') + creatureName);

    qCritical() << "Файлов перенесено:" << copiedFiles.size() << "для" << creatureName;

    // Файл 1: отфильтрованный — только строки с символом ".
    if (!writeXmlToFile(workingDocument, outputFilePath, true)) {
        return false;
    }

    // Файл 2: полный, без фильтрации.
    const QString fullFilePath = outputDirPath + QLatin1Char('/')
                                 + creatureName + C_FULL_FILE_SUFFIX + C_EXT_TXT;
    if (!writeXmlToFile(workingDocument, fullFilePath, false)) {
        return false;
    }

    return true;
}

// ============================================================
// main
// ============================================================

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);

    if (!initGlobalPaths()) {
        return 1;
    }

    buildUidIndex();

    const QStringList creaturePaths = collectCreatureXdbPaths();
    qCritical() << "Существ найдено:" << creaturePaths.size();

    int mergedCount = 0;
    int failedCount = 0;

    for (const QString &creaturePath : creaturePaths) {
        if (mergeAndExportCreature(creaturePath)) {
            ++mergedCount;
        } else {
            ++failedCount;
        }
    }

    qCritical() << "Сшито:" << mergedCount << "| с ошибкой:" << failedCount
                << "| не сконвертировано анимаций:" << g_conversionFailures
                << "| не собрано MODEL.smd:" << g_geometrySmdFailures
                << "| не собрано .blend:" << g_blendFailures;

    return (failedCount == 0 && g_conversionFailures == 0
            && g_geometrySmdFailures == 0
            && g_blendFailures == 0
            ) ? 0 : 1;
}
