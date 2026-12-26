#include <QThread>
#include <qt_windows.h>
#include <QCoreApplication>
#include <QtGlobal>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QDebug>
#include <QTextStream>
#include <QStringConverter>
#include <QStringList>
#include <QSet>
#include <QHash>
#include <QVector>
#include <QDomDocument>
#include <QDomNode>
#include <QDomElement>
#include <QRegularExpression>
#include <QProcess>
#include <algorithm>
#include <memory>
#include <QTextStream>

static const QString C_DIR_ROOT_NAME = QStringLiteral("3DMODELSHOMAM5");
static const QString C_DIR_UNPACKED  = QStringLiteral("data-unpacked");
static const QString C_DIR_END_DATA  = QStringLiteral("data-struct");

static const QString C_PATH_CREATURES_XDB = QStringLiteral("/GameMechanics/RefTables/Creatures.xdb");
static const QString C_PATH_CREATURES_DIR = QStringLiteral("/GameMechanics/Creature/Creatures");

static const QString C_EXT_XDB_TXT = QStringLiteral(".xdb.txt");

static const QString C_EXT_XDB = QStringLiteral(".xdb");
static const QString C_HREF_ATTR        = QStringLiteral("href");
static const QString C_HREF_CYCLE_ATTR  = QStringLiteral("hrefCycle");
static const QString C_HREF_ATTR_PREFIX = QStringLiteral("href=\"");
static const QString C_XPOINTER_MARK    = QStringLiteral("#xpointer(");

static const QString C_TAG_UID     = QStringLiteral("uid");
static const QString C_TAG_SRCNAME = QStringLiteral("SrcName");

static const QString C_RELATIVE_ESCAPE_PREFIX = QStringLiteral("..");
static const QString C_FULL_FILE_SUFFIX       = QStringLiteral("_full");
static const QString C_CLEAR_FILE_SUFFIX      = QStringLiteral("_clear");

static const QString C_DIR_CLEAN_OUT        = QStringLiteral("data-clean");
static const QString C_DIR_BLEND_OUT        = QStringLiteral("data-blend");
static const QString C_DIR_DATA_MODELS      = QStringLiteral("data-models");

static const QString C_FILE_CLEAN_SUFFIX    = QStringLiteral("_clean.xdb.txt");
static const QString C_FILE_BLEND_SUFFIX    = QStringLiteral("_blend.xdb.txt");

static const QString C_EXT_AI_GEOMETRIES    = QStringLiteral(".AIGeometries");
static const QString C_EXT_EFFECTS          = QStringLiteral(".effects");
static const QString C_EXT_DDS              = QStringLiteral(".dds");

static const int C_MAX_INLINE_DEPTH = 64;
static const int C_XML_INDENT_SPACES = 4;

static const QString C_DIR_DATA_TREE          = QStringLiteral("data-tree");
static const QString C_DIR_DATA_CONVERTATION  = QStringLiteral("data-convertation");
static const QString C_DIR_ICONS        = QStringLiteral("icons");
static const QString C_FILE_INFORMATION = QStringLiteral("information.txt");

static const QString C_FILE_TREE_SUFFIX = QStringLiteral("_tree.xdb.txt");

static const QString C_FILE_CONVERTATION_SUFFIX = QStringLiteral("_convertation.xdb.txt");

static const QString C_TREE_MERGE_SEPARATOR = QStringLiteral("===");

static const QString C_SECTION_NUMBER_SUFFIX = QStringLiteral("+");

static const QString C_FILE_FINAL_SUFFIX = QStringLiteral("_final.xdb.txt");

static const QStringList C_ICON_MARKERS = {
    QStringLiteral("UI/"),
    QStringLiteral("Interface/"),
    QStringLiteral("Textures/Test/NoPicture.dds")
};

static const QStringList C_TREE_RECORD_LINE_PATTERNS = {
    QStringLiteral("<DestName href=\".*\"/>"),
    QStringLiteral("<SrcName href=\".*\"/>")
};

static const QString C_TAG_OBJECT_TYPE_REF = QStringLiteral("ObjectTypeFileRef");
static const QString C_TAG_NAME_REF        = QStringLiteral("CreatureNameFileRef");
static const QString C_TAG_ABILITIES_REF   = QStringLiteral("CreatureAbilitiesFileRef");
static const QString C_TAG_DESCRIPTION_REF = QStringLiteral("DescriptionFileRef");

static const QRegularExpression C_LINE_DESTNAME_RE(
    QStringLiteral("<DestName href=\".*\"/>"));

static const QStringList C_TREE_EXCLUDED_LINE_PATTERNS = {
    R"(<ObjectTypeFileRef href="[^"]+"/>)",
    R"(<CreatureNameFileRef href="[^"]+"/>)",
    R"(<CreatureAbilitiesFileRef href="[^"]+"/>)",
    R"(<DescriptionFileRef href="[^"]+"/>)",
    R"(<Item\s+href="[^"]*"/>)"
};

struct InformationRefSpec {
    QString tagName;
    QString fieldTitle;
};

static const QVector<InformationRefSpec> C_INFORMATION_REF_SPECS = {
    { C_TAG_OBJECT_TYPE_REF, QStringLiteral("ТИП") },
    { C_TAG_NAME_REF,        QStringLiteral("НАЗВАНИЕ") },
    { C_TAG_ABILITIES_REF,   QStringLiteral("ОСОБЕННОСТИ") },
    { C_TAG_DESCRIPTION_REF, QStringLiteral("ОПИСАНИЕ") },
    };

static QString g_rootDir;
static QString g_unpackedRootDir;
static QString g_outputRootDir;
static QString g_currentCreaturePath;
static QString g_dataTreeRootDir;
static QString g_dataConvertationRootDir;
static QString g_modelsRootDir;

static const QStringList C_CLEAR_LINE_PATTERNS = {
    R"(<Kind[ >].*</Kind>)",
    R"(<ObjectTypeFileRef href="[^"]+"/>)",
    R"(<CreatureNameFileRef href="[^"]+"/>)",
    R"(<CreatureAbilitiesFileRef href="[^"]+"/>)",
    R"(<DescriptionFileRef href="[^"]+"/>)",
    R"(<SrcName href="[^"]+"/>)",
    R"(<DestName href="[^"]+"/>)",
    R"(<uid href="[^"]+"/>)",
    R"(<uid\b[^>]*hrefCycle="[^"]*"[^>]*/>)",
    R"(<Creature[ >])",
    R"(</Creature>)",
    R"(<AdvMapMonsterShared[ >])",
    R"(</AdvMapMonsterShared>)",
    R"(<CreatureVisual[ >])",
    R"(</CreatureVisual>)",
    R"(<Texture[ >])",
    R"(</Texture>)",
    R"(<Character[ >])",
    R"(</Character>)",
    R"(<Materials[ >])",
    R"(</Materials>)",
    R"(<Material[ >])",
    R"(</Material>)",
    R"(<CreatureDamage[ >])",
    R"(</CreatureDamage>)",
    R"(<Effects[ >])",
    R"(</Effects>)",
    R"(<Effect[ >])",
    R"(</Effect>)",
    R"(<Instances[ >])",
    R"(</Instances>)",
    R"(<ParticleInstance[ >])",
    R"(</ParticleInstance>)",
    R"(<Particle[ >])",
    R"(</Particle>)",
    R"(<Textures[ >])",
    R"(</Textures>)",
    R"(<Models[ >])",
    R"(</Models>)",
    R"(<ModelInstance[ >])",
    R"(</ModelInstance>)",
    R"(<Model[ >])",
    R"(</Model>)",
    R"(<Skeleton[ >])",
    R"(</Skeleton>)",
    R"(<Geometry[ >])",
    R"(</Geometry>)",
    R"(<AIGeometry[ >])",
    R"(</AIGeometry>)",
    R"(<AnimSet[ >])",
    R"(</AnimSet>)",
    R"(<animations[ >])",
    R"(</animations>)",
    R"(<Item[ >])",
    R"(</Item>)",
    R"(<BasicSkelAnim[ >])",
    R"(</BasicSkelAnim>)",
    R"(<Sound[ >])",
    R"(</Sound>)",
    R"(<Win3DView[ >])",
    R"(</Win3DView>)",
    R"(<Win3DObj[ >])",
    R"(</Win3DObj>)",
    R"(<Shot[ >])",
    R"(</Shot>)",
    R"(<MissileShot[ >])",
    R"(</MissileShot>)",
    R"(<LineShot[ >])",
    R"(</LineShot>)",
    R"(<TeleportingMove[ >])",
    R"(</TeleportingMove>)",
    R"(<SpellVisual[ >])",
    R"(</SpellVisual>)",
    R"(<Lights[ >])",
    R"(</Lights>)",
    R"(<Light[ >])",
    R"(</Light>)",
    R"(<LightInstance[ >])",
    R"(</LightInstance>)",
    R"(<AnimLight[ >])",
    R"(</AnimLight>)",
    R"(<SpeedLineMaterial[ >])",
    R"(</SpeedLineMaterial>)",
    R"(<DamageEffect[ >])",
    R"(</DamageEffect>)",
};

static bool isDriveLetterPath(const QString &path)
{
    return path.length() > 1 && path.at(1) == QLatin1Char(':');
}

static bool isQuoted(const QString &text)
{
    return text.length() >= 2
           && text.startsWith(QLatin1Char('"'))
           && text.endsWith(QLatin1Char('"'));
}

static QString unquote(const QString &text)
{
    return isQuoted(text) ? text.mid(1, text.length() - 2) : text;
}

static QString quoteIfNeeded(bool wasQuoted, const QString &text)
{
    return wasQuoted ? QStringLiteral("\"%1\"").arg(text) : text;
}

static bool tagNameEquals(const QDomElement &element, const QString &tagName)
{
    return element.tagName().compare(tagName, Qt::CaseInsensitive) == 0;
}

static void setElementText(QDomElement element, const QString &text)
{
    while (!element.firstChild().isNull()) {
        element.removeChild(element.firstChild());
    }
    element.appendChild(element.ownerDocument().createTextNode(text));
}

static void setElementTextPreservingQuotes(QDomElement element,
                                           bool wasQuoted,
                                           const QString &text)
{
    setElementText(element, quoteIfNeeded(wasQuoted, text));
}

template <typename Visitor>
void forEachElement(QDomElement root, Visitor &&visitor)
{
    visitor(root);
    for (QDomElement child = root.firstChildElement();
         !child.isNull();
         child = child.nextSiblingElement())
    {
        forEachElement(child, visitor);
    }
}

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

    g_rootDir         = foundRootDir;
    g_unpackedRootDir = g_rootDir + QLatin1Char('/') + C_DIR_UNPACKED;
    g_outputRootDir   = g_rootDir + QLatin1Char('/') + C_DIR_END_DATA;
    g_dataTreeRootDir = g_rootDir + QLatin1Char('/') + C_DIR_DATA_TREE;
    g_dataConvertationRootDir = g_rootDir + QLatin1Char('/') + C_DIR_DATA_CONVERTATION;
    g_modelsRootDir = g_rootDir + QLatin1Char('/') + C_DIR_DATA_MODELS;
    return true;
}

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

static QString resolveHrefToAbsolutePath(const QString &baseDirPath, const QString &rawHref)
{
    if (rawHref.startsWith(QLatin1Char('/'))) {
        return QDir::cleanPath(g_unpackedRootDir + QLatin1Char('/') + rawHref);
    }
    return QDir::cleanPath(QFileInfo(baseDirPath, rawHref).absoluteFilePath());
}

static QString relativeToUnpackedRoot(const QString &absPath)
{
    const QString rel = QDir(g_unpackedRootDir).relativeFilePath(absPath);
    if (rel.isEmpty()
        || rel == C_RELATIVE_ESCAPE_PREFIX
        || rel.startsWith(C_RELATIVE_ESCAPE_PREFIX + QLatin1Char('/'))) {
        return {};
    }
    return rel;
}

struct HrefReference {
    QString path;
    QString xpointer;
};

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

static QString absolutizeHrefValue(const QString &baseDirPath, const QString &href)
{
    if (href.isEmpty() || href.startsWith(QLatin1Char('#'))) {
        return href;
    }

    const HrefReference reference = splitHref(href);
    const QString absolutePath = resolveHrefToAbsolutePath(baseDirPath, reference.path);

    if (!QFileInfo::exists(absolutePath)) {
        return href;
    }

    if (relativeToUnpackedRoot(absolutePath).isEmpty()) {
        return href;
    }

    return absolutePath + href.mid(reference.path.length());
}

static bool extractHrefUpToExtension(const QString &line, const QString &extension, QString &extractedHref)
{
    const int hrefPos = line.indexOf(C_HREF_ATTR_PREFIX);
    if (hrefPos < 0) return false;

    const int hrefStart    = hrefPos + C_HREF_ATTR_PREFIX.length();
    const int extensionPos = line.indexOf(extension, hrefStart);
    if (extensionPos < 0) return false;

    const int afterExtension = extensionPos + extension.length();

    if (afterExtension < line.length()) {
        const QChar next = line.at(afterExtension);
        const bool isFilenameContinuation =
            next.isLetterOrNumber()
            || next == QLatin1Char('_')
            || next == QLatin1Char('-')
            || next == QLatin1Char('.')
            || next == QLatin1Char('/')
            || next == QLatin1Char('\\');
        if (isFilenameContinuation) {
            return false;
        }
    }

    extractedHref = line.mid(hrefStart, afterExtension - hrefStart);
    return true;
}

static QHash<QString, QString> g_uidIndex;

static void buildUidIndex()
{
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

}

static void replaceUidWithFullPath(QDomElement element)
{
    const QString rawValue = element.text().trimmed();
    if (rawValue.isEmpty() || isQuoted(rawValue)) {
        return;
    }

    const QString resolvedPath = resolveFromUnpackedRoot(rawValue);
    if (QFileInfo::exists(resolvedPath)) {
        setElementText(element, QStringLiteral("\"%1\"").arg(resolvedPath));
        return;
    }

    const QString baseName = QFileInfo(resolvedPath).fileName().toUpper();
    const auto found = g_uidIndex.constFind(baseName);
    if (found != g_uidIndex.constEnd()) {
        setElementText(element, QStringLiteral("\"%1\"").arg(found.value()));
        return;
    }

    element.setAttribute(C_HREF_CYCLE_ATTR,
                         QStringLiteral("uidNotFound: %1").arg(rawValue));

    qCritical() << "Предупреждение: uid не найден в data-unpacked:" << rawValue
                << "| родительский узел:" << element.parentNode().nodeName()
                << "| существо:" << g_currentCreaturePath;
}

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

    auto loaded = std::make_shared<XdbDocument>();

    QFile file(fullPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть xdb:" << fullPath;
        g_xdbCache.insert(fullPath, loaded);
        return loaded;
    }

    bool parseOk = false;
    QString errorMsg;
    int errorLine = 0;
    int errorColumn = 0;

    const QDomDocument::ParseResult parseResult = loaded->document.setContent(&file);
    parseOk     = static_cast<bool>(parseResult);
    errorMsg    = parseResult.errorMessage;
    errorLine   = parseResult.errorLine;
    errorColumn = parseResult.errorColumn;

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

static QString buildCycleDescription(const QStringList &pathStack, const QString &targetPath)
{
    if (pathStack.isEmpty() || !pathStack.contains(targetPath)) {
        return targetPath;
    }

    QStringList chain;
    for (int i = 0; i < pathStack.size(); ++i) {
        chain.append(pathStack.at(i));
    }
    chain.append(targetPath);

    return chain.join(QStringLiteral(" -> "));
}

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
            if (current.tagName() != segmentName) return QDomElement();
            continue;
        }

        const QDomElement child = current.firstChildElement(segmentName);
        if (child.isNull()) return QDomElement();
        current = child;
    }
    return current;
}

static void replaceElementWithImport(const QDomElement &linkElement,
                                     const QDomElement &targetElement)
{
    QDomDocument currentDocument = linkElement.ownerDocument();
    QDomNode importedNode = currentDocument.importNode(targetElement.cloneNode(true), true);

    QDomNode parentNode = linkElement.parentNode();
    parentNode.insertBefore(importedNode, linkElement);
    parentNode.removeChild(linkElement);
}

static void inlineXdbReferencesRecursively(QDomElement parentElement,
                                           const QString &currentFilePath,
                                           QStringList &pathStack,
                                           int depth)
{
    if (depth > C_MAX_INLINE_DEPTH) {
        qCritical() << "Предупреждение: слишком глубокая вложенность ссылок, остановка на глубине" << depth;
        return;
    }

    const bool pushed = pathStack.isEmpty() || pathStack.back() != currentFilePath;
    if (pushed) pathStack.push_back(currentFilePath);

    const QString baseDirPath = QFileInfo(currentFilePath).absolutePath();

    QList<QDomElement> children;
    for (QDomNode node = parentElement.firstChild(); !node.isNull(); node = node.nextSibling()) {
        if (node.isElement()) children.push_back(node.toElement());
    }

    for (QDomElement child : children) {

        if (tagNameEquals(child, C_TAG_UID)) {
            replaceUidWithFullPath(child);
            continue;
        }

        QString href = child.attribute(C_HREF_ATTR);
        if (href.isEmpty()) {
            inlineXdbReferencesRecursively(child, currentFilePath, pathStack, depth + 1);
            continue;
        }

        href = absolutizeHrefValue(baseDirPath, href);
        child.setAttribute(C_HREF_ATTR, href);

        const HrefReference reference = splitHref(href);

        if (!reference.path.endsWith(C_EXT_XDB, Qt::CaseInsensitive)) {
            inlineXdbReferencesRecursively(child, currentFilePath, pathStack, depth + 1);
            continue;
        }

        const QString targetPath = resolveHrefToAbsolutePath(baseDirPath, reference.path);

        if (!QFileInfo::exists(targetPath)) {
            qCritical() << "Предупреждение: файл по ссылке не существует, оставлен как есть:"
                        << href << "в" << baseDirPath;

            inlineXdbReferencesRecursively(child, currentFilePath, pathStack, depth + 1);
            continue;
        }

        if (pathStack.contains(targetPath)) {
            qCritical() << "Цикл: обнаружена циклическая ссылка, оставлена как есть:"
                        << href << "в" << baseDirPath;
            if (!child.hasAttribute(C_HREF_CYCLE_ATTR)) {
                child.setAttribute(C_HREF_CYCLE_ATTR,
                                   buildCycleDescription(pathStack, targetPath));
            }
            continue;
        }

        const XdbDocumentPtr target = loadXdbDocument(targetPath);
        if (!target->ok) {
            qCritical() << "Предупреждение: не удалось загрузить ссылку, оставлена как есть:" << href;

            inlineXdbReferencesRecursively(child, currentFilePath, pathStack, depth + 1);
            continue;
        }

        QDomDocument targetWorking = target->document.cloneNode(true).toDocument();
        inlineXdbReferencesRecursively(targetWorking.documentElement(),
                                       targetPath, pathStack, depth + 1);

        const QDomElement targetNode = findXpointerTarget(targetWorking, reference.xpointer);
        if (targetNode.isNull()) {
            qCritical() << "Предупреждение: xpointer не найден, ссылка оставлена как есть:" << href;
            continue;
        }

        replaceElementWithImport(child, targetNode);
    }

    if (pushed) pathStack.pop_back();
}

static QStringList collectCreatureXdbPaths()
{
    const QString creaturesXdbPath = g_unpackedRootDir + C_PATH_CREATURES_XDB;

    if (!QFileInfo::exists(creaturesXdbPath)) {
        qCritical() << "Ошибка: файл Creatures.xdb не найден:" << creaturesXdbPath;
        return {};
    }

    QFile file(creaturesXdbPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть Creatures.xdb:" << creaturesXdbPath;
        return {};
    }

    QStringList creaturePaths;
    QSet<QString> seenPaths;
    const QString baseDirPath = QFileInfo(creaturesXdbPath).absolutePath();

    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine();

        QString href;
        if (!extractHrefUpToExtension(line, C_EXT_XDB, href)) continue;

        const QString fullPath = resolveHrefToAbsolutePath(baseDirPath, href);
        if (!QFileInfo::exists(fullPath)) {
            qCritical() << "Предупреждение: файл существа не найден:" << fullPath;
        }
        if (!seenPaths.contains(fullPath)) {
            seenPaths.insert(fullPath);
            creaturePaths.push_back(fullPath);
        }
    }
    file.close();

    return creaturePaths;
}

static QString targetPathForFile(const QString &oldAbsPath, const QString &creatureDirPath)
{
    const QString relativeToRoot = relativeToUnpackedRoot(oldAbsPath);
    if (relativeToRoot.isEmpty()) {
        return {};
    }
    return creatureDirPath + QLatin1Char('/') + QDir::fromNativeSeparators(relativeToRoot);
}

static bool copyReferencedFile(const QString &oldAbsPath, const QString &newAbsPath, QSet<QString> &copied)
{
    if (copied.contains(newAbsPath)) {
        return true;
    }
    const QString targetDir = QFileInfo(newAbsPath).absolutePath();
    if (!QDir().mkpath(targetDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << targetDir;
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

static QString relocateOnePath(const QString &oldAbsPath,
                               const QString &creatureDirPath,
                               QSet<QString> &copied)
{
    QFileInfo info(oldAbsPath);
    if (!info.exists() || info.isDir()) return {};

    const QString newAbsPath = targetPathForFile(oldAbsPath, creatureDirPath);
    if (newAbsPath.isEmpty()) return {};

    if (!copyReferencedFile(oldAbsPath, newAbsPath, copied)) {
        return {};
    }
    return newAbsPath;
}

template <typename TransformFn>
void transformElementPathsRecursively(QDomElement root, TransformFn &&transform)
{
    forEachElement(root, [&](QDomElement el) {

        if (el.hasAttribute(C_HREF_ATTR)) {
            const QString href = el.attribute(C_HREF_ATTR);
            const HrefReference reference = splitHref(href);
            if (isDriveLetterPath(reference.path)) {
                const QString newPath = transform(reference.path);
                if (!newPath.isEmpty()) {
                    el.setAttribute(C_HREF_ATTR, newPath + href.mid(reference.path.length()));
                }
            }
        }

        if (tagNameEquals(el, C_TAG_UID)) {
            const QString value     = el.text().trimmed();
            const bool    wasQuoted = isQuoted(value);
            const QString path      = QDir::fromNativeSeparators(unquote(value));
            if (isDriveLetterPath(path)) {
                const QString newPath = transform(path);
                if (!newPath.isEmpty()) {
                    setElementTextPreservingQuotes(el, wasQuoted, newPath);
                }
            }
        }
    });
}

static void relocateFilesInElementRecursively(QDomElement root,
                                              const QString &creatureDirPath,
                                              QSet<QString> &copied)
{
    transformElementPathsRecursively(root, [&](const QString &path) {
        return relocateOnePath(path, creatureDirPath, copied);
    });
}

static QString makePathRelativeToXdbDir(const QString &absolutePath, const QString &xdbDirPath)
{
    return QDir::fromNativeSeparators(QDir(xdbDirPath).relativeFilePath(absolutePath));
}

static void relativizePathsRecursively(QDomElement root, const QString &xdbDirPath)
{
    transformElementPathsRecursively(root, [&](const QString &path) {
        return makePathRelativeToXdbDir(path, xdbDirPath);
    });
}

static void normalizeSrcNameElementsRecursively(QDomElement root)
{
    forEachElement(root, [](QDomElement el) {
        if (!tagNameEquals(el, C_TAG_SRCNAME)) return;
        if (el.hasAttribute(C_HREF_ATTR)) return;

        const QString rawValue = el.text().trimmed();
        if (rawValue.isEmpty()) return;

        const QString path = QDir::fromNativeSeparators(unquote(rawValue));
        if (path.isEmpty()) return;

        el.setAttribute(C_HREF_ATTR, path);
        while (!el.firstChild().isNull()) {
            el.removeChild(el.firstChild());
        }
    });
}

static void moveUidTextToHrefAttr(QDomElement element)
{
    const QString rawValue = element.text().trimmed();
    if (rawValue.isEmpty()) {
        return;
    }

    const QString path = QDir::fromNativeSeparators(unquote(rawValue));
    if (path.isEmpty()) {
        return;
    }

    element.setAttribute(C_HREF_ATTR, path);
    while (!element.firstChild().isNull()) {
        element.removeChild(element.firstChild());
    }
}

static void normalizeUidElementsRecursively(QDomElement root)
{
    forEachElement(root, [](QDomElement el) {
        if (!tagNameEquals(el, C_TAG_UID)) return;
        if (el.hasAttribute(C_HREF_ATTR)) return;
        moveUidTextToHrefAttr(el);
    });
}

static bool writeXmlToFile(const QDomDocument &document, const QString &outputFilePath)
{
    const QString outDir = QFileInfo(outputFilePath).absolutePath();
    if (!QDir().mkpath(outDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outDir;
        return false;
    }

    QSaveFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << outputFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    document.save(outStream, C_XML_INDENT_SPACES);
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << outputFilePath;
        return false;
    }
    return true;
}

static bool isClearMatchLine(const QString &line)
{
    static const QVector<QRegularExpression> regexes = [] {
        QVector<QRegularExpression> result;
        for (const QString &pattern : C_CLEAR_LINE_PATTERNS) {
            result.append(QRegularExpression(pattern));
        }
        return result;
    }();

    int matchCount = 0;
    for (const QRegularExpression &regex : regexes) {
        if (regex.match(line).hasMatch()) {
            ++matchCount;
        }
    }
    return matchCount == 1;
}

static QSet<QString> clearPairTagNames()
{
    static const QSet<QString> pairNames = [] {
        static const QRegularExpression openPatternRe(
            QStringLiteral("^<(\\w+)\\[ >\\]$"));
        static const QRegularExpression closePatternRe(
            QStringLiteral("^</(\\w+)>$"));

        QStringList openNames;
        QStringList closeNames;
        for (const QString &pattern : C_CLEAR_LINE_PATTERNS) {
            const auto openMatch = openPatternRe.match(pattern);
            if (openMatch.hasMatch())
                openNames.append(openMatch.captured(1));

            const auto closeMatch = closePatternRe.match(pattern);
            if (closeMatch.hasMatch())
                closeNames.append(closeMatch.captured(1));
        }

        QSet<QString> names;
        for (const QString &name : openNames) {
            if (closeNames.contains(name)) {
                names.insert(name);
            }
        }
        return names;
    }();
    return pairNames;
}

struct ClearLineTag {
    bool isPairTag = false;
    bool isCloseTag = false;
    QString tagName;
};

static ClearLineTag classifyClearLine(const QString &line)
{
    ClearLineTag result;
    const QSet<QString> pairNames = clearPairTagNames();
    if (pairNames.isEmpty()) {
        return result;
    }

    const QString trimmed = line.trimmed();
    if (trimmed.isEmpty()) {
        return result;
    }

    if (trimmed.endsWith(QLatin1String("/>"))) {
        return result;
    }

    static const QRegularExpression closeTokenRe(
        QStringLiteral("</\\s*(\\w+)\\s*>$"));
    const auto closeMatch = closeTokenRe.match(trimmed);
    if (closeMatch.hasMatch()) {
        const QString name = closeMatch.captured(1);
        if (pairNames.contains(name)) {
            result.isPairTag  = true;
            result.isCloseTag = true;
            result.tagName    = name;
        }
        return result;
    }

    static const QRegularExpression openTokenRe(
        QStringLiteral("^<(\\w+)(?:\\s[^>]*)?>$"));
    const auto openMatch = openTokenRe.match(trimmed);
    if (openMatch.hasMatch()
        && !openMatch.captured(0).endsWith(QLatin1String("/>"))) {
        const QString name = openMatch.captured(1);
        if (pairNames.contains(name)) {
            result.isPairTag = true;
            result.tagName   = name;
        }
    }
    return result;
}

static QStringList applyClearPairRules(const QStringList &lines, int &removedCount)
{
    removedCount = 0;
    const QSet<QString> pairNames = clearPairTagNames();
    if (pairNames.isEmpty() || lines.isEmpty()) {
        return lines;
    }

    const int lineCount = lines.size();
    QVector<bool> removed(lineCount, false);

    bool changed = true;
    while (changed) {
        changed = false;

        QHash<QString, QVector<int>> openStacks;
        QVector<QPair<int, int>> matchedPairs;

        for (int i = 0; i < lineCount; ++i) {
            if (removed[i]) continue;
            const ClearLineTag tag = classifyClearLine(lines.at(i));
            if (!tag.isPairTag) continue;

            if (tag.isCloseTag) {
                QVector<int> &stack = openStacks[tag.tagName];
                if (!stack.isEmpty()) {
                    matchedPairs.append({ stack.takeLast(), i });
                } else {
                    removed[i] = true;
                    changed = true;
                }
            } else {
                openStacks[tag.tagName].append(i);
            }
        }

        for (auto it = openStacks.constBegin(); it != openStacks.constEnd(); ++it) {
            for (int idx : it.value()) {
                if (!removed[idx]) {
                    removed[idx] = true;
                    changed = true;
                }
            }
        }

        for (const QPair<int, int> &pair : matchedPairs) {
            if (removed[pair.first] || removed[pair.second]) continue;

            bool hasContent = false;
            for (int j = pair.first + 1; j < pair.second; ++j) {
                if (!removed[j] && !lines.at(j).trimmed().isEmpty()) {
                    hasContent = true;
                    break;
                }
            }
            if (!hasContent) {
                removed[pair.first]  = true;
                removed[pair.second] = true;
                changed = true;
            }
        }
    }

    QStringList result;
    result.reserve(lineCount);
    for (int i = 0; i < lineCount; ++i) {
        if (removed[i]) {
            ++removedCount;
        } else {
            result.append(lines.at(i));
        }
    }
    return result;
}

static bool writeClearFileFromFull(const QString &fullFilePath,
                                   const QString &clearFilePath)
{
    QFile fullFile(fullFilePath);
    if (!fullFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть файл для фильтрации:" << fullFilePath;
        return false;
    }

    QStringList clearLines;
    int totalLines = 0;

    QTextStream inputStream(&fullFile);
    inputStream.setEncoding(QStringConverter::Utf8);
    while (!inputStream.atEnd()) {
        const QString line = inputStream.readLine();
        ++totalLines;
        if (isClearMatchLine(line)) {
            clearLines.append(line);
        }
    }
    fullFile.close();

    int removedByPairRules = 0;
    clearLines = applyClearPairRules(clearLines, removedByPairRules);

    QSaveFile outFile(clearFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << clearFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    outStream << QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>") << '\n';

    for (const QString &line : clearLines) {
        outStream << line << '\n';
    }
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << clearFilePath;
        return false;
    }

    return true;
}

static bool extractQuotedHrefFromLine(const QString &line, QString &href)
{
    const int hrefPos = line.indexOf(C_HREF_ATTR_PREFIX);
    if (hrefPos < 0) return false;

    const int hrefStart = hrefPos + C_HREF_ATTR_PREFIX.length();
    const int hrefEnd   = line.indexOf(QLatin1Char('"'), hrefStart);
    if (hrefEnd < 0) return false;

    href = line.mid(hrefStart, hrefEnd - hrefStart);
    return true;
}

static QStringList readClearFileLines(const QString &clearFilePath, bool &ok)
{
    ok = false;
    QFile file(clearFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть clear-файл:" << clearFilePath;
        return {};
    }
    QStringList lines;
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    while (!stream.atEnd()) {
        lines.append(stream.readLine());
    }
    file.close();
    ok = true;
    return lines;
}

static bool findRefHrefInClearLines(const QStringList &lines,
                                    const QString &tagName,
                                    QString &href)
{
    const QRegularExpression tagRe(
        QStringLiteral("<%1[^>]*href=\"[^\"]*\"").arg(tagName));

    for (const QString &line : lines) {
        if (!tagRe.match(line).hasMatch()) continue;
        return extractQuotedHrefFromLine(line, href);
    }
    return false;
}

static void collectXmlTextRecursively(const QDomNode &node, QStringList &parts)
{
    if (node.isText()) {
        const QString chunk = node.toText().data().trimmed();
        if (!chunk.isEmpty()) parts.append(chunk);
        return;
    }
    for (QDomNode child = node.firstChild(); !child.isNull(); child = child.nextSibling()) {
        collectXmlTextRecursively(child, parts);
    }
}

static QString extractTextFromRefFile(const QString &baseDirPath, const QString &rawHref)
{
    if (rawHref.isEmpty()) return {};

    const HrefReference reference = splitHref(rawHref);
    const QString absPath = resolveHrefToAbsolutePath(baseDirPath, reference.path);

    QFile file(absPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Предупреждение: файл текста не найден:" << absPath;
        return {};
    }

    QDomDocument document;
    const QDomDocument::ParseResult parseResult = document.setContent(&file);
    file.close();

    if (parseResult) {
        const QDomElement targetNode = findXpointerTarget(document, reference.xpointer);
        if (targetNode.isNull()) {
            qCritical() << "Предупреждение: xpointer текста не найден:" << rawHref;
            return {};
        }
        QStringList parts;
        collectXmlTextRecursively(targetNode, parts);
        return parts.join(QLatin1Char(' ')).trimmed();
    }

    if (!file.open(QIODevice::ReadOnly)) return {};
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    return stream.readAll().trimmed();
}

static bool buildInformationTxt(const QString &clearFilePath,
                                const QString &outputFilePath)
{
    bool linesOk = false;
    const QStringList lines = readClearFileLines(clearFilePath, linesOk);
    if (!linesOk) return false;

    const QString baseDirPath = QFileInfo(clearFilePath).absolutePath();

    QStringList fieldLines;
    for (const InformationRefSpec &spec : C_INFORMATION_REF_SPECS) {
        QString href;
        QString text;
        if (findRefHrefInClearLines(lines, spec.tagName, href)) {
            text = extractTextFromRefFile(baseDirPath, href);
        } else {
            qCritical() << "Предупреждение: в clear-файле нет строки с"
                        << spec.tagName << ":" << clearFilePath;
        }
        fieldLines.append(spec.fieldTitle + QStringLiteral(": ") + text);
    }

    const QString outDir = QFileInfo(outputFilePath).absolutePath();
    if (!QDir().mkpath(outDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outDir;
        return false;
    }

    QSaveFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << outputFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &fieldLine : fieldLines) {
        outStream << fieldLine << '\n';
    }
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << outputFilePath;
        return false;
    }

    return true;
}

static bool copyDestNameIcons(const QString &clearFilePath,
                              const QString &creatureDirName)
{
    bool linesOk = false;
    const QStringList lines = readClearFileLines(clearFilePath, linesOk);
    if (!linesOk) return false;

    const QString baseDirPath  = QFileInfo(clearFilePath).absolutePath();
    const QString iconsDirPath = g_dataTreeRootDir + QLatin1Char('/') + creatureDirName
                                 + QLatin1Char('/') + C_DIR_ICONS;

    int matchCount  = 0;
    int copiedCount = 0;
    int iconIndex   = 0;

    if (!QDir().mkpath(iconsDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << iconsDirPath;
        return false;
    }

    for (const QString &line : lines) {
        if (!C_LINE_DESTNAME_RE.match(line).hasMatch()) continue;

        bool isIcon = false;
        for (const QString &marker : C_ICON_MARKERS) {
            if (line.contains(marker, Qt::CaseInsensitive)) {
                isIcon = true;
                break;
            }
        }
        if (!isIcon) continue;
        ++matchCount;

        QString href;
        if (!extractQuotedHrefFromLine(line, href)) continue;

        const HrefReference reference = splitHref(href);
        const QString sourcePath = resolveHrefToAbsolutePath(baseDirPath, reference.path);
        if (!QFileInfo::exists(sourcePath)) {
            qCritical() << "Предупреждение: файл иконки не найден:" << href;
            continue;
        }

        ++iconIndex;
        const QString numberedName = QStringLiteral("%1+%2")
                                         .arg(iconIndex, 2, 10, QLatin1Char('0'))
                                         .arg(QFileInfo(sourcePath).fileName());

        const QString targetPath = iconsDirPath + QLatin1Char('/')
                                   + numberedName;

        if (!QFile::copy(sourcePath, targetPath)) {
            qCritical() << "Ошибка: не удалось скопировать иконку:"
                        << sourcePath << "->" << targetPath;
            continue;
        }
        ++copiedCount;
    }

    return true;
}

static bool isTreeIconRecordLine(const QString &line)
{
    static const QVector<QRegularExpression> recordRegexes = [] {
        QVector<QRegularExpression> result;
        for (const QString &pattern : C_TREE_RECORD_LINE_PATTERNS) {
            result.append(QRegularExpression(pattern));
        }
        return result;
    }();

    bool isRecord = false;
    for (const QRegularExpression &regex : recordRegexes) {
        if (regex.match(line).hasMatch()) {
            isRecord = true;
            break;
        }
    }
    if (!isRecord) {
        return false;
    }

    for (const QString &marker : C_ICON_MARKERS) {
        if (line.contains(marker, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

static QStringList removeEmptyPairLines(const QStringList &lines, int &removedCount)
{
    removedCount = 0;
    if (lines.isEmpty()) return lines;

    static const QRegularExpression openRe(
        QStringLiteral("^<([^<>\\s/!?]+)(?:\\s[^>]*)?>$"));
    static const QRegularExpression closeRe(
        QStringLiteral("^</([^<>\\s]+)>$"));

    const int lineCount = lines.size();
    QVector<bool> removed(lineCount, false);

    bool changed = true;
    while (changed) {
        changed = false;

        QHash<QString, QVector<int>> openStacks;
        QVector<QPair<int, int>> matchedPairs;

        for (int i = 0; i < lineCount; ++i) {
            if (removed[i]) continue;

            const QString trimmed = lines.at(i).trimmed();
            if (trimmed.startsWith(QStringLiteral("<?"))) continue;

            const auto openMatch = openRe.match(trimmed);
            if (openMatch.hasMatch()
                && !trimmed.endsWith(QLatin1String("/>"))) {
                openStacks[openMatch.captured(1)].append(i);
                continue;
            }

            const auto closeMatch = closeRe.match(trimmed);
            if (closeMatch.hasMatch()) {
                QVector<int> &stack = openStacks[closeMatch.captured(1)];
                if (!stack.isEmpty()) {
                    matchedPairs.append({ stack.takeLast(), i });
                } else {
                    removed[i] = true;
                    changed = true;
                }
            }
        }

        for (auto it = openStacks.constBegin(); it != openStacks.constEnd(); ++it) {
            for (int idx : it.value()) {
                if (!removed[idx]) {
                    removed[idx] = true;
                    changed = true;
                }
            }
        }

        for (const QPair<int, int> &pair : matchedPairs) {
            if (removed[pair.first] || removed[pair.second]) continue;

            bool hasContent = false;
            for (int j = pair.first + 1; j < pair.second; ++j) {
                if (!removed[j] && !lines.at(j).trimmed().isEmpty()) {
                    hasContent = true;
                    break;
                }
            }
            if (!hasContent) {
                removed[pair.first]  = true;
                removed[pair.second] = true;
                changed = true;
            }
        }
    }

    QStringList result;
    result.reserve(lineCount);
    for (int i = 0; i < lineCount; ++i) {
        if (removed[i]) {
            ++removedCount;
        } else {
            result.append(lines.at(i));
        }
    }
    return result;
}

static int findBasicSkelAnimTarget(const QStringList &lines, int kindIndex)
{
    static const QRegularExpression basicSkelAnimOpenRe(
        QStringLiteral("^\\s*<BasicSkelAnim\\b"));

    for (int j = kindIndex + 1; j < lines.size(); ++j) {
        if (lines.at(j).trimmed().isEmpty()) continue;
        return basicSkelAnimOpenRe.match(lines.at(j)).hasMatch() ? j : -1;
    }
    return -1;
}

static QStringList mergeKindLines(const QStringList &lines, int &mergedCount)
{
    mergedCount = 0;

    static const QRegularExpression kindLineRe(
        QStringLiteral("^\\s*<Kind[ >].*</Kind>\\s*$"));
    static const QRegularExpression kindContentRe(
        QStringLiteral("<Kind[^>]*>([^<]*)</Kind>"));
    static const QRegularExpression objectRecordIdRe(
        QStringLiteral("ObjectRecordID=\"([^\"]*)\""));

    QStringList result;
    result.reserve(lines.size());

    int index = 0;
    while (index < lines.size()) {
        const QString line = lines.at(index);

        if (!kindLineRe.match(line).hasMatch()) {
            result.append(line);
            ++index;
            continue;
        }

        const auto contentMatch = kindContentRe.match(line);
        const QString kindValue = contentMatch.hasMatch()
                                      ? contentMatch.captured(1).trimmed()
                                      : QString();

        const int targetIndex = kindValue.isEmpty()
                                    ? -1
                                    : findBasicSkelAnimTarget(lines, index);

        if (targetIndex < 0) {
            ++index;
            continue;
        }

        QString targetLine = lines.at(targetIndex);
        const auto idMatch = objectRecordIdRe.match(targetLine);
        if (idMatch.hasMatch()) {
            targetLine.replace(idMatch.capturedStart(1), idMatch.capturedLength(1),
                               kindValue + QLatin1Char('+') + idMatch.captured(1));
        } else {
            const int insertPos = targetLine.lastIndexOf(QLatin1Char('>'));
            targetLine.insert(insertPos,
                              QStringLiteral(" ObjectRecordID=\"%1\"").arg(kindValue));
        }

        for (int j = index + 1; j < targetIndex; ++j) {
            result.append(lines.at(j));
        }
        result.append(targetLine);
        ++mergedCount;
        index = targetIndex + 1;
    }

    return result;
}

static bool writeTreeFileFromClear(const QString &clearFilePath,
                                   const QString &treeFilePath)
{
    bool linesOk = false;
    const QStringList clearLines = readClearFileLines(clearFilePath, linesOk);
    if (!linesOk) return false;

    int mergedKindInClearCount = 0;
    const QStringList lines = mergeKindLines(clearLines, mergedKindInClearCount);

    static const QVector<QRegularExpression> excludedRegexes = [] {
        QVector<QRegularExpression> result;
        result.reserve(excludedRegexes.size());
        for (const QString &pattern : C_TREE_EXCLUDED_LINE_PATTERNS) {
            result.append(QRegularExpression(pattern));
        }
        return result;
    }();

    QStringList filteredLines;
    filteredLines.reserve(lines.size());
    int removedIconCount   = 0;
    int removedRefCount    = 0;
    int removedCycleCount  = 0;
    int removedDeclCount   = 0;
    static const QRegularExpression srcNameHrefLineRe(
        QStringLiteral("^\\s*<SrcName href=\"[^\"]*\"/>\\s*$"));

    int removedSrcNameCount = 0;
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines.at(i);
        if (line.contains(C_HREF_CYCLE_ATTR)) {
            ++removedCycleCount;
            while (!filteredLines.isEmpty()
                   && srcNameHrefLineRe.match(filteredLines.last()).hasMatch()) {
                filteredLines.removeLast();
                ++removedSrcNameCount;
            }
            continue;
        }
        if (line.contains(QStringLiteral("<?xml"))) {
            ++removedDeclCount;
            continue;
        }
        if (isTreeIconRecordLine(line)) {
            ++removedIconCount;
            continue;
        }
        bool excluded = false;
        for (const QRegularExpression &regex : excludedRegexes) {
            if (regex.match(line).hasMatch()) {
                ++removedRefCount;
                excluded = true;
                break;
            }
        }
        if (excluded) continue;
        filteredLines.append(line);
    }

    int removedPairCount = 0;
    filteredLines = removeEmptyPairLines(filteredLines, removedPairCount);

    const QString outDir = QFileInfo(treeFilePath).absolutePath();
    if (!QDir().mkpath(outDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outDir;
        return false;
    }

    QSaveFile outFile(treeFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << treeFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    outStream << QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>") << '\n';

    for (const QString &line : filteredLines) {
        outStream << line << '\n';
    }
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << treeFilePath;
        return false;
    }

    return true;
}

static QString appendSrcNameToHrefValue(const QString &href, const QString &srcBaseName)
{
    if (href.isEmpty() || srcBaseName.isEmpty()) {
        return href;
    }

    const HrefReference reference = splitHref(href);
    const QString &path = reference.path;

    const int slashPos = path.lastIndexOf(QLatin1Char('/'));
    const QString filePart = (slashPos >= 0) ? path.mid(slashPos + 1) : path;
    if (filePart.isEmpty()) {
        return href;
    }

    const QString combinedName = srcBaseName + QLatin1Char('+') + filePart;

    return path + C_TREE_MERGE_SEPARATOR + combinedName
           + href.mid(reference.path.length());
}

static bool postProcessTreeFile(const QString &treeFilePath)
{
    bool linesOk = false;
    const QStringList inputLines = readClearFileLines(treeFilePath, linesOk);
    if (!linesOk) return false;

    static const QRegularExpression xmlDeclLineRe(
        QStringLiteral("^\\s*<\\?xml[^>]*\\?>\\s*$"));
    static const QRegularExpression srcNameHrefLineRe(
        QStringLiteral("<SrcName\\s+href=\"([^\"]*)\"\\s*/>"));
    static const QRegularExpression destNameHrefLineRe(
        QStringLiteral("<DestName\\s+href=\"([^\"]*)\"\\s*/>"));
    static const QRegularExpression uidHrefLineRe(
        QStringLiteral("<uid\\s+href=\"([^\"]*)\"\\s*/>"));
    static const QRegularExpression kindLineRe(
        QStringLiteral("^\\s*<Kind[ >].*</Kind>\\s*$"));
    static const QRegularExpression kindContentRe(
        QStringLiteral("<Kind[^>]*>([^<]*)</Kind>"));
    static const QRegularExpression objectRecordIdRe(
        QStringLiteral("ObjectRecordID=\"([^\"]*)\""));

    static const QRegularExpression sectionDestNameRe(
        QStringLiteral("^(\\s*)<DestName\\s+href=\"([^\"]*)\"\\s*/>\\s*$"));
    static const QRegularExpression modelUidLineRe(
        QStringLiteral("^(\\s*)<uid\\s+href=\"([^\"]*)\"\\s*/>\\s*$"));

    static const QRegularExpression sectionHeaderOpenRe(
        QStringLiteral("^\\s*<(?:Materials|Textures)\\b[^>]*>\\s*$"));
    static const QRegularExpression sectionHeaderCloseRe(
        QStringLiteral("^\\s*</(?:Materials|Textures)>\\s*$"));
    static const QRegularExpression modelOpenLineRe(
        QStringLiteral("^\\s*<Model\\b[^>]*>\\s*$"));
    static const QRegularExpression modelCloseLineRe(
        QStringLiteral("^\\s*</Model>\\s*$"));

    const int inputLineCount = inputLines.size();
    QVector<bool> sectionFlags(inputLineCount, false);
    QVector<bool> modelFlags(inputLineCount, false);
    {
        bool inSection = false;
        int modelDepth = 0;
        for (int i = 0; i < inputLineCount; ++i) {
            const QString &line = inputLines.at(i);
            sectionFlags[i] = inSection;
            modelFlags[i]   = modelDepth > 0;

            if (sectionHeaderOpenRe.match(line).hasMatch()) {
                inSection = true;
            } else if (sectionHeaderCloseRe.match(line).hasMatch()) {
                inSection = false;
            }

            const bool isSelfClosing = line.trimmed().endsWith(QLatin1String("/>"));
            if (modelOpenLineRe.match(line).hasMatch() && !isSelfClosing) {
                ++modelDepth;
            } else if (modelCloseLineRe.match(line).hasMatch() && modelDepth > 0) {
                --modelDepth;
            }
        }
    }

    QStringList lines;
    QVector<bool> lineSectionFlags;
    QVector<bool> lineModelFlags;
    lines.reserve(inputLineCount);
    lineSectionFlags.reserve(inputLineCount);
    lineModelFlags.reserve(inputLineCount);
    int removedDeclCount    = 0;
    for (int i = 0; i < inputLineCount; ++i) {
        const QString &line = inputLines.at(i);
        if (xmlDeclLineRe.match(line).hasMatch()) {
            ++removedDeclCount;
            continue;
        }
        lines.append(line);
        lineSectionFlags.append(sectionFlags.at(i));
        lineModelFlags.append(modelFlags.at(i));
    }

    QStringList mergedLines;
    QVector<bool> mergedSectionFlags;
    QVector<bool> mergedModelFlags;
    mergedLines.reserve(lines.size());
    mergedSectionFlags.reserve(lines.size());
    mergedModelFlags.reserve(lines.size());
    int mergedHrefCount      = 0;
    int consumedSrcNameCount = 0;
    QString currentSrcBaseName;
    bool srcScopeActive = false;

    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i);
        const QString trimmed = line.trimmed();

        if (trimmed.isEmpty()) {
            mergedLines.append(line);
            mergedSectionFlags.append(lineSectionFlags.at(i));
            mergedModelFlags.append(lineModelFlags.at(i));
            continue;
        }

        const auto srcMatch = srcNameHrefLineRe.match(line);
        if (srcMatch.hasMatch()) {
            currentSrcBaseName = QFileInfo(srcMatch.captured(1)).completeBaseName();
            srcScopeActive = true;

            bool hasFollowers = false;
            for (int j = i + 1; j < lines.size(); ++j) {
                const QString next = lines.at(j).trimmed();
                if (next.isEmpty()) continue;
                hasFollowers = destNameHrefLineRe.match(next).hasMatch()
                               || uidHrefLineRe.match(next).hasMatch();
                break;
            }

            if (hasFollowers) {
                ++consumedSrcNameCount;
            } else {
                srcScopeActive = false;
                mergedLines.append(line);
                mergedSectionFlags.append(lineSectionFlags.at(i));
                mergedModelFlags.append(lineModelFlags.at(i));
                qCritical() << "Предупреждение: SrcName без последующих DestName/uid оставлен как есть:"
                            << srcMatch.captured(1);
            }
            continue;
        }

        const auto destMatch = destNameHrefLineRe.match(line);
        const auto uidMatch  = uidHrefLineRe.match(line);
        if (srcScopeActive && (destMatch.hasMatch() || uidMatch.hasMatch())) {
            const bool isDestName = destMatch.hasMatch();
            const QRegularExpressionMatch match = isDestName ? destMatch : uidMatch;
            const QString href    = match.captured(1);
            const QString newHref = appendSrcNameToHrefValue(href, currentSrcBaseName);
            if (newHref != href) {
                line.replace(match.capturedStart(1), match.capturedLength(1), newHref);
                ++mergedHrefCount;
            }
            mergedLines.append(line);
            mergedSectionFlags.append(lineSectionFlags.at(i));
            mergedModelFlags.append(lineModelFlags.at(i));
            continue;
        }

        srcScopeActive = false;
        mergedLines.append(line);
        mergedSectionFlags.append(lineSectionFlags.at(i));
        mergedModelFlags.append(lineModelFlags.at(i));
    }

    QStringList result;
    QVector<bool> resultSectionFlags;
    QVector<bool> resultModelFlags;
    result.reserve(mergedLines.size());
    resultSectionFlags.reserve(mergedLines.size());
    resultModelFlags.reserve(mergedLines.size());
    int mergedKindCount = 0;
    int index = 0;
    while (index < mergedLines.size()) {
        const QString line = mergedLines.at(index);

        if (!kindLineRe.match(line).hasMatch()) {
            result.append(line);
            resultSectionFlags.append(mergedSectionFlags.at(index));
            resultModelFlags.append(mergedModelFlags.at(index));
            ++index;
            continue;
        }

        const auto contentMatch = kindContentRe.match(line);
        const QString kindValue = contentMatch.hasMatch()
                                      ? contentMatch.captured(1).trimmed()
                                      : QString();

        const int targetIndex = kindValue.isEmpty()
                                    ? -1
                                    : findBasicSkelAnimTarget(mergedLines, index);

        if (targetIndex < 0) {
            ++index;
            continue;
        }

        QString targetLine = mergedLines.at(targetIndex);
        const auto idMatch = objectRecordIdRe.match(targetLine);
        if (idMatch.hasMatch()) {
            targetLine.replace(idMatch.capturedStart(1), idMatch.capturedLength(1),
                               kindValue + QLatin1Char('+') + idMatch.captured(1));
        } else {
            const int insertPos = targetLine.lastIndexOf(QLatin1Char('>'));
            targetLine.insert(insertPos,
                              QStringLiteral(" ObjectRecordID=\"%1\"").arg(kindValue));
        }

        for (int j = index + 1; j < targetIndex; ++j) {
            result.append(mergedLines.at(j));
            resultSectionFlags.append(mergedSectionFlags.at(j));
            resultModelFlags.append(mergedModelFlags.at(j));
        }
        result.append(targetLine);
        resultSectionFlags.append(mergedSectionFlags.at(targetIndex));
        resultModelFlags.append(mergedModelFlags.at(targetIndex));
        ++mergedKindCount;
        index = targetIndex + 1;
    }

    QStringList finalLines;
    finalLines.reserve(result.size());
    int strippedSectionDestNameCount    = 0;
    int strippedModelUidCount           = 0;
    int sectionIndexCounter             = 0;

    for (int i = 0; i < result.size(); ++i) {
        const QString &line = result.at(i);

        if (sectionHeaderOpenRe.match(line).hasMatch()) {
            sectionIndexCounter = 0;
        }

        if (resultSectionFlags.at(i)) {
            const auto destMatch = sectionDestNameRe.match(line);
            if (destMatch.hasMatch()) {
                ++sectionIndexCounter;
                QString href = destMatch.captured(2);
                const QString number = QStringLiteral("%1")
                                           .arg(sectionIndexCounter, 2, 10, QLatin1Char('0'))
                                       + C_SECTION_NUMBER_SUFFIX;
                const int sepPos = href.lastIndexOf(C_TREE_MERGE_SEPARATOR);
                if (sepPos >= 0) {
                    href.insert(sepPos + C_TREE_MERGE_SEPARATOR.length(), number);
                }
                finalLines.append(destMatch.captured(1) + href);
                ++strippedSectionDestNameCount;
                continue;
            }
        }

        if (resultModelFlags.at(i)) {
            const auto uidMatch = modelUidLineRe.match(line);
            if (uidMatch.hasMatch()) {
                finalLines.append(uidMatch.captured(1) + uidMatch.captured(2));
                ++strippedModelUidCount;
                continue;
            }
        }

        finalLines.append(line);
    }

    const QString outDir = QFileInfo(treeFilePath).absolutePath();
    if (!QDir().mkpath(outDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outDir;
        return false;
    }

    QSaveFile outFile(treeFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << treeFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    outStream << QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>") << '\n';

    static const QRegularExpression finalUidDestNameRe(
        QStringLiteral("^(\\s*)<(?:uid|DestName)\\s+[^>]*\\bhref=\"([^\"]*)\"[^>]*/>\\s*$"));

    QStringList adjustedLines;
    adjustedLines.reserve(finalLines.size());
    int strippedUidDestNameCount = 0;

    for (const QString &line : finalLines) {
        const auto uidDestMatch = finalUidDestNameRe.match(line);
        if (uidDestMatch.hasMatch()) {
            adjustedLines.append(uidDestMatch.captured(1) + uidDestMatch.captured(2));
            ++strippedUidDestNameCount;
            continue;
        }

        adjustedLines.append(line);
    }

    for (const QString &line : adjustedLines) {
        outStream << line << '\n';
    }
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << treeFilePath;
        return false;
    }

    return true;
}

static int treeIndentLevelOfLine(const QString &line)
{
    int spaces = 0;
    int tabs = 0;
    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line.at(i);
        if (ch == QLatin1Char(' ')) {
            ++spaces;
        } else if (ch == QLatin1Char('\t')) {
            ++tabs;
        } else {
            break;
        }
    }
    return spaces / C_XML_INDENT_SPACES + tabs;
}

static const int C_OBJECT_RECORD_ID_DIGITS = 2;

static bool assignObjectRecordIds(const QString &treeFilePath)
{
    bool linesOk = false;
    QStringList lines = readClearFileLines(treeFilePath, linesOk);
    if (!linesOk) return false;

    static const QRegularExpression openTagRe(
        QStringLiteral("^<([A-Za-z_][\\w.]*)(\\s[^>]*)?(/?)>$"));
    static const QRegularExpression closeTagRe(
        QStringLiteral("^</[A-Za-z_][\\w.]*>$"));
    static const QRegularExpression objectRecordIdRe(
        QStringLiteral("ObjectRecordID=\"([^\"]*)\""));

    QVector<int> levelCounters;
    QVector<QString> openFolderStack;

    int assignedCount = 0;
    int keptOldIdCount = 0;

    for (int i = 0; i < lines.size(); ++i) {
        const QString &line = lines.at(i);

        qsizetype indentLen = 0;
        while (indentLen < line.size() && line.at(indentLen).isSpace()) {
            ++indentLen;
        }
        const QString indent = line.left(indentLen);
        const QString trimmed = line.mid(indentLen).trimmed();

        if (trimmed.isEmpty()) continue;

        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            QString folderName;
            if (!openFolderStack.isEmpty()) {
                folderName = openFolderStack.takeLast();
            } else {
                folderName = closeMatch.captured(1);
                qCritical() << "Предупреждение: закрывающий тег без парного "
                               "открывающего, оставлен как есть:" << trimmed;
            }
            lines[i] = indent + QStringLiteral("</%1>").arg(folderName);
            continue;
        }

        const auto openMatch = openTagRe.match(trimmed);
        if (!openMatch.hasMatch()) continue;

        const QString tagName     = openMatch.captured(1);
        const bool    selfClosing = !openMatch.captured(3).isEmpty();

        const int level = treeIndentLevelOfLine(line);
        if (levelCounters.size() > level + 1) {
            levelCounters.resize(level + 1);
        } else if (levelCounters.size() < level + 1) {
            levelCounters.resize(level + 1, 0);
        }
        ++levelCounters[level];

        const QString number = QStringLiteral("%1")
                                   .arg(levelCounters[level],
                                        C_OBJECT_RECORD_ID_DIGITS,
                                        10, QLatin1Char('0'));

        QString recordId = number;
        const auto idMatch = objectRecordIdRe.match(trimmed);
        if (idMatch.hasMatch()) {
            recordId = number + QLatin1Char('+') + idMatch.captured(1);
            ++keptOldIdCount;
        }
        ++assignedCount;

        const QString folderName = recordId + QLatin1Char('+') + tagName;
        if (!selfClosing) {
            openFolderStack.append(folderName);
        }

        lines[i] = indent
                   + QStringLiteral("<%1%2>")
                         .arg(folderName,
                              selfClosing ? QStringLiteral("/")
                                          : QString());
    }

    const QString outDir = QFileInfo(treeFilePath).absolutePath();
    if (!QDir().mkpath(outDir)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << outDir;
        return false;
    }

    QSaveFile outFile(treeFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось записать файл:" << treeFilePath;
        return false;
    }

    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &line : lines) {
        outStream << line << '\n';
    }
    outStream.flush();

    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать файл:" << treeFilePath;
        return false;
    }

    return true;
}

static const QStringList C_BIN_SPECIAL_EXT_FOLDERS = {
    QStringLiteral("AIGeometries"),
    QStringLiteral("animations"),
    QStringLiteral("effects"),
    QStringLiteral("fonts"),
    QStringLiteral("Geometries"),
    QStringLiteral("Lightmaps"),
    QStringLiteral("Lights"),
    QStringLiteral("Skeletons"),
    QStringLiteral("Sounds"),
    QStringLiteral("SoundsLoc"),
};

static QString specialExtensionForSourcePath(const QString &sourceAbsPath)
{
    const QStringList segments = QDir::fromNativeSeparators(sourceAbsPath)
    .split(QLatin1Char('/'), Qt::SkipEmptyParts);

    for (int i = 0; i + 1 < segments.size(); ++i) {
        if (segments.at(i).compare(QStringLiteral("bin"), Qt::CaseInsensitive) != 0) {
            continue;
        }
        const QString folderName = segments.at(i + 1);
        for (const QString &knownFolder : C_BIN_SPECIAL_EXT_FOLDERS) {
            if (folderName.compare(knownFolder, Qt::CaseInsensitive) == 0) {
                return folderName;
            }
        }
    }
    return {};
}

static bool buildDataTreeFolders(const QString &creatureName,
                                 const QString &treeFilePath,
                                 QHash<QString, QString> &destRelToSourceAbs)
{
    bool linesOk = false;
    QStringList lines = readClearFileLines(treeFilePath, linesOk);
    if (!linesOk) return false;

    const QString sourceDirPath       = g_outputRootDir + QLatin1Char('/') + creatureName;
    const QString creatureTreeDirPath = g_dataTreeRootDir + QLatin1Char('/') + creatureName;
    const QDir treeDir(creatureTreeDirPath);

    static const QRegularExpression openTagRe(
        QStringLiteral("^<([0-9A-Za-z_][^<>]*?)(/?)>$"));
    static const QRegularExpression closeTagRe(
        QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression recordIdRe(
        QStringLiteral("ObjectRecordID=\"([^\"]*)\""));
    static const QRegularExpression xpointerTailRe(
        QStringLiteral("#xpointer\\(.*$"));

    QStringList folderStack;
    QSet<QString> copiedDestPaths;
    QSet<QString> missingSourcePaths;
    QVector<QString> copiedList;

    int copiedCount = 0;

    auto buildCurrentDirPath = [&folderStack, &creatureTreeDirPath]() {
        if (folderStack.isEmpty()) {
            return creatureTreeDirPath;
        }
        return creatureTreeDirPath + QLatin1Char('/')
               + folderStack.join(QLatin1Char('/'));
    };

    auto registerCopiedPath = [&copiedDestPaths, &copiedList](const QString &destAbsPath) {
        if (copiedDestPaths.contains(destAbsPath)) {
            return;
        }
        copiedDestPaths.insert(destAbsPath);
        copiedList.append(destAbsPath);
    };

    auto copyRecord = [&](const QString &sourceRelativePath,
                          const QString &destFileNameIn,
                          QString &destFileNameOut) -> bool {
        destFileNameOut = destFileNameIn;
        if (sourceRelativePath.isEmpty() || destFileNameIn.isEmpty()) {
            return false;
        }

        QString sourceAbsPath;
        if (isDriveLetterPath(sourceRelativePath)) {
            sourceAbsPath = QDir::cleanPath(sourceRelativePath);
        } else if (sourceRelativePath.startsWith(QLatin1Char('/'))) {
            sourceAbsPath = QDir::cleanPath(g_unpackedRootDir + sourceRelativePath);
        } else {
            sourceAbsPath = QDir::cleanPath(sourceDirPath + QLatin1Char('/')
                                            + sourceRelativePath);
        }

        if (!QFileInfo::exists(sourceAbsPath)) {
            missingSourcePaths.insert(sourceAbsPath);
            return false;
        }

        const QString specialFolder = specialExtensionForSourcePath(sourceAbsPath);
        if (!specialFolder.isEmpty()) {
            const QFileInfo destInfo(destFileNameIn);
            destFileNameOut = destInfo.completeBaseName()
                              + QLatin1Char('.') + specialFolder;
        }

        const QString destAbsPath = buildCurrentDirPath() + QLatin1Char('/')
                                    + destFileNameOut;
        if (copiedDestPaths.contains(destAbsPath)) {
            return true;
        }

        if (QFileInfo::exists(destAbsPath)) {
            registerCopiedPath(destAbsPath);
            destRelToSourceAbs.insert(
                QDir::fromNativeSeparators(treeDir.relativeFilePath(destAbsPath)),
                sourceAbsPath);
            return true;
        }

        const QString destDirPath = QFileInfo(destAbsPath).absolutePath();
        if (!QDir().mkpath(destDirPath)) {
            qCritical() << "Ошибка: не удалось создать каталог:" << destDirPath;
            return false;
        }

        if (!QFile::copy(sourceAbsPath, destAbsPath)) {
            qCritical() << "Ошибка: не удалось скопировать файл:"
                        << sourceAbsPath << "->" << destAbsPath;
            return false;
        }
        registerCopiedPath(destAbsPath);
        destRelToSourceAbs.insert(
            QDir::fromNativeSeparators(treeDir.relativeFilePath(destAbsPath)),
            sourceAbsPath);
        ++copiedCount;
        return true;
    };

    int rewrittenRecordCount = 0;

    for (int lineIndex = 0; lineIndex < lines.size(); ++lineIndex) {
        const QString rawLine = lines.at(lineIndex);
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        if (closeTagRe.match(line).hasMatch()) {
            if (!folderStack.isEmpty()) {
                folderStack.pop_back();
            }
            continue;
        }

        const auto openMatch = openTagRe.match(line);
        if (openMatch.hasMatch()) {
            const QString inner       = openMatch.captured(1).trimmed();
            const bool    selfClosing = !openMatch.captured(2).isEmpty();

            QString folderName;
            if (inner.contains(QLatin1Char(' '))) {
                const int spacePos = inner.indexOf(QLatin1Char(' '));
                const QString tagName = inner.left(spacePos);
                const auto idMatch = recordIdRe.match(inner);
                if (idMatch.hasMatch()) {
                    folderName = idMatch.captured(1) + QLatin1Char('+') + tagName;
                } else {
                    folderName = tagName;
                    qCritical() << "Предупреждение: тег без ObjectRecordID:"
                                << line << "| существо:" << creatureName;
                }
            } else {
                folderName = inner;
            }

            folderStack.append(folderName);
            const QString dirPath = buildCurrentDirPath();
            if (!QDir().mkpath(dirPath)) {
                qCritical() << "Ошибка: не удалось создать каталог:" << dirPath;
            }
            if (selfClosing) {
                folderStack.pop_back();
            }
            continue;
        }

        if (line.startsWith(QLatin1Char('<'))) {
            continue;
        }

        QString content = line;
        content.remove(xpointerTailRe);
        content = content.trimmed();

        const int sepPos = content.lastIndexOf(C_TREE_MERGE_SEPARATOR);
        if (sepPos >= 0) {
            const QString sourceRelativePath = content.left(sepPos).trimmed();
            const QString destFileName =
                content.mid(sepPos + C_TREE_MERGE_SEPARATOR.length())
                    .remove(xpointerTailRe)
                    .trimmed();

            QString finalDestFileName;
            if (copyRecord(sourceRelativePath, destFileName, finalDestFileName)) {
                QString rightPart =
                    line.mid(sepPos + C_TREE_MERGE_SEPARATOR.length()).trimmed();
                if (finalDestFileName != destFileName) {
                    const qsizetype xpointerPos = rightPart.indexOf(C_XPOINTER_MARK);
                    const QString xpointerTail =
                        (xpointerPos >= 0) ? rightPart.mid(xpointerPos) : QString();
                    rightPart = finalDestFileName + xpointerTail;
                }

                qsizetype indentLen = 0;
                while (indentLen < rawLine.size() && rawLine.at(indentLen).isSpace()) {
                    ++indentLen;
                }
                lines[lineIndex] = rawLine.left(indentLen) + rightPart;
                ++rewrittenRecordCount;
            }
            continue;
        }

        if (content.contains(QLatin1Char('/'))) {
            const QString destFileName = QFileInfo(content).fileName();
            QString finalDestFileName;
            copyRecord(content, destFileName, finalDestFileName);
        }
    }

    if (rewrittenRecordCount > 0) {
        QSaveFile outFile(treeFilePath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            qCritical() << "Ошибка: не удалось записать файл:" << treeFilePath;
            return false;
        }

        QTextStream outStream(&outFile);
        outStream.setEncoding(QStringConverter::Utf8);
        outStream << QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>") << '\n';
        for (const QString &outLine : lines) {
            if (outLine.contains(QStringLiteral("<?xml"))) {
                continue;
            }
            outStream << outLine << '\n';
        }
        outStream.flush();

        if (!outFile.commit()) {
            qCritical() << "Ошибка: не удалось зафиксировать файл:" << treeFilePath;
            return false;
        }
    }

    for (const QString &missingPath : missingSourcePaths) {
        qCritical() << "Предупреждение: файл записи не найден в data-struct:"
                    << missingPath;
    }

    if (!QDir().mkpath(creatureTreeDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << creatureTreeDirPath;
    }

    return true;
}

static QString convertationFileNameFor(const QString &fileName)
{
    if (!fileName.endsWith(C_FILE_TREE_SUFFIX, Qt::CaseInsensitive)) {
        return fileName;
    }
    QString base = fileName;
    base.chop(C_FILE_TREE_SUFFIX.length());
    return base + C_FILE_CONVERTATION_SUFFIX;
}

static bool copyDirRecursively(const QString &srcDirPath, const QString &dstDirPath)
{
    QDir srcDir(srcDirPath);
    if (!srcDir.exists()) {
        qCritical() << "Ошибка: исходная папка не найдена:" << srcDirPath;
        return false;
    }
    if (!QDir().mkpath(dstDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << dstDirPath;
        return false;
    }

    bool ok = true;

    const QFileInfoList entries = srcDir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString dstPath = dstDirPath + QLatin1Char('/')
        + convertationFileNameFor(entry.fileName());
        if (entry.isDir()) {
            if (!copyDirRecursively(entry.absoluteFilePath(), dstPath)) {
                ok = false;
            }
            continue;
        }
        if (QFileInfo::exists(dstPath) && !QFile::remove(dstPath)) {
            qCritical() << "Ошибка: не удалось перезаписать файл:" << dstPath;
            ok = false;
            continue;
        }
        if (!QFile::copy(entry.absoluteFilePath(), dstPath)) {
            qCritical() << "Ошибка: не удалось скопировать файл:"
                        << entry.absoluteFilePath() << "->" << dstPath;
            ok = false;
        }
    }
    return ok;
}

static QString tagFromFolderName(const QString &folderName)
{
    const int plusPos = folderName.lastIndexOf(QLatin1Char('+'));
    return (plusPos < 0) ? folderName : folderName.mid(plusPos + 1);
}

static bool flattenTagFolder(const QString &tagDirPath, const QString &tagName)
{
    QDir tagDir(tagDirPath);
    if (!tagDir.exists()) {
        return true;
    }

    QStringList subDirPaths;
    QDirIterator dirIt(tagDirPath, QDir::Dirs | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (dirIt.hasNext()) {
        subDirPaths.append(dirIt.next());
    }
    if (subDirPaths.isEmpty()) {
        return true;
    }

    QStringList filePaths;
    QDirIterator fileIt(tagDirPath, QDir::Files, QDirIterator::Subdirectories);
    while (fileIt.hasNext()) {
        filePaths.append(fileIt.next());
    }

    int movedCount = 0;
    for (const QString &filePath : filePaths) {
        const QString targetPath = QDir::cleanPath(tagDirPath + QLatin1Char('/')
                                                   + QFileInfo(filePath).fileName());
        if (QFileInfo(filePath).absoluteFilePath() == targetPath) {
            continue;
        }
        if (!QDir().rename(filePath, targetPath)) {
            qCritical() << QStringLiteral("Ошибка: не удалось перенести файл в %1:")
                               .arg(tagName)
                        << filePath << "->" << targetPath;
            return false;
        }
        ++movedCount;
    }

    std::sort(subDirPaths.begin(), subDirPaths.end(),
              [](const QString &a, const QString &b) {
                  const int depthA = a.count(QLatin1Char('/'));
                  const int depthB = b.count(QLatin1Char('/'));
                  if (depthA != depthB) {
                      return depthA > depthB;
                  }
                  return a.length() > b.length();
              });

    int removedDirs = 0;
    for (const QString &subDirPath : subDirPaths) {
        if (QDir(subDirPath).isEmpty() && QDir().rmdir(subDirPath)) {
            ++removedDirs;
        } else {
            qCritical() << QStringLiteral("Предупреждение: подпапка %1 не удалена:")
                               .arg(tagName)
                        << subDirPath;
        }
    }

    Q_UNUSED(movedCount);
    Q_UNUSED(removedDirs);
    return true;
}

static QStringList flattenTagFoldersInConvertation(const QString &creatureConvertDirPath,
                                                   const QString &tagName)
{
    QStringList tagDirPaths;
    QDirIterator it(creatureConvertDirPath, QDir::Dirs | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString dirPath = it.next();
        if (tagFromFolderName(QFileInfo(dirPath).fileName()) == tagName) {
            tagDirPaths.append(dirPath);
        }
    }
    if (tagDirPaths.isEmpty()) {
        return {};
    }

    QStringList flattenedRelPaths;
    for (const QString &tagDirPath : tagDirPaths) {
        if (flattenTagFolder(tagDirPath, tagName)) {
            flattenedRelPaths.append(
                QDir(creatureConvertDirPath).relativeFilePath(tagDirPath));
        }
    }

    return flattenedRelPaths;
}

static bool syncConvertationFileAfterFlatten(const QString &creatureConvertDirPath,
                                             const QStringList &flattenedRelPaths,
                                             const QString &tagName)
{
    if (flattenedRelPaths.isEmpty()) {
        return true;
    }

    const QString creatureName = QFileInfo(creatureConvertDirPath).fileName();
    const QString filePath = creatureConvertDirPath + QLatin1Char('/')
                             + creatureName + C_FILE_CONVERTATION_SUFFIX;

    QFile inFile(filePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть convertation-файл:" << filePath;
        return false;
    }

    QStringList lines;
    {
        QTextStream in(&inFile);
        in.setEncoding(QStringConverter::Utf8);
        while (!in.atEnd()) {
            lines.append(in.readLine());
        }
    }
    inFile.close();

    static const QRegularExpression openTagRe(
        QStringLiteral("^<([^<>]+)>$"));
    static const QRegularExpression closeTagRe(
        QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression selfClosingTagRe(
        QStringLiteral("^<[^<>]+/>$"));
    static const QRegularExpression xmlDeclRe(
        QStringLiteral("^<\\?.*\\?>$"));

    QSet<QString> flattenedSet;
    for (const QString &relPath : flattenedRelPaths) {
        flattenedSet.insert(QDir::fromNativeSeparators(relPath));
    }

    struct Scope {
        QString name;
        QString path;
        bool isFlattenedTag = false;
        QString indent;
    };

    QVector<Scope> scopeStack;
    QStringList resultLines;
    resultLines.reserve(lines.size());

    int removedTagCount = 0;
    int keptFileCount = 0;
    int editedSectionCount = 0;

    auto hasEditedScope = [&scopeStack]() {
        for (const Scope &scope : scopeStack) {
            if (scope.isFlattenedTag) {
                return true;
            }
        }
        return false;
    };
    auto innermostEditedIndent = [&scopeStack]() -> QString {
        for (int i = scopeStack.size() - 1; i >= 0; --i) {
            if (scopeStack.at(i).isFlattenedTag) {
                return scopeStack.at(i).indent;
            }
        }
        return {};
    };

    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const QString indent = line.left(line.length() - trimmed.length());
        const bool insideEditedTag = hasEditedScope();

        if (trimmed.isEmpty() || xmlDeclRe.match(trimmed).hasMatch()) {
            if (!insideEditedTag) {
                resultLines.append(line);
            }
            continue;
        }

        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            if (!scopeStack.isEmpty()
                && scopeStack.last().name == closeMatch.captured(1)) {
                const Scope scope = scopeStack.takeLast();
                if (scope.isFlattenedTag) {
                    resultLines.append(line);
                } else if (insideEditedTag) {
                    ++removedTagCount;
                } else {
                    resultLines.append(line);
                }
            } else if (!insideEditedTag) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        const auto openMatch = openTagRe.match(trimmed);
        if (openMatch.hasMatch()) {
            const QString openTagName = openMatch.captured(1);

            QStringList currentPath;
            for (const Scope &scope : scopeStack) {
                currentPath.append(scope.name);
            }
            currentPath.append(openTagName);
            const QString sectionPath = currentPath.join(QLatin1Char('/'));

            Scope scope;
            scope.name = openTagName;
            scope.path = sectionPath;
            scope.isFlattenedTag = (tagFromFolderName(openTagName) == tagName)
                                   && flattenedSet.contains(sectionPath);
            if (scope.isFlattenedTag) {
                ++editedSectionCount;
            }
            scope.indent = indent;
            scopeStack.append(scope);

            if (!insideEditedTag) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        if (selfClosingTagRe.match(trimmed).hasMatch()) {
            if (!insideEditedTag) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        if (insideEditedTag) {
            resultLines.append(innermostEditedIndent()
                               + QString(C_XML_INDENT_SPACES, QLatin1Char(' '))
                               + trimmed);
            ++keptFileCount;
        } else {
            resultLines.append(line);
        }
    }

    if (editedSectionCount == 0) {
        return true;
    }

    if (!scopeStack.isEmpty()) {
        qCritical() << "Предупреждение: незакрытые теги в convertation-файле:"
                    << filePath;
    }

    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось открыть convertation-файл на запись:" << filePath;
        return false;
    }
    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &outLine : resultLines) {
        outStream << outLine << '\n';
    }
    outStream.flush();
    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать convertation-файл:" << filePath;
        return false;
    }

    Q_UNUSED(removedTagCount);
    Q_UNUSED(keptFileCount);
    return true;
}

static bool isSoundFolderName(const QString &folderName)
{
    return tagFromFolderName(folderName) == QStringLiteral("Sound");
}

static bool isBasicSkelAnimFolderName(const QString &folderName)
{
    return tagFromFolderName(folderName) == QStringLiteral("BasicSkelAnim");
}

static bool flattenSoundFolderIntoBasicSkelAnim(const QString &soundDirPath,
                                                const QString &animDirPath)
{
    QDir soundDir(soundDirPath);
    if (!soundDir.exists()) {
        return true;
    }

    int movedCount = 0;

    QStringList filePaths;
    QDirIterator fileIt(soundDirPath, QDir::Files, QDirIterator::Subdirectories);
    while (fileIt.hasNext()) {
        filePaths.append(fileIt.next());
    }

    for (const QString &filePath : filePaths) {
        const QString targetPath = QDir::cleanPath(animDirPath + QLatin1Char('/')
                                                   + QFileInfo(filePath).fileName());
        if (QFileInfo(filePath).absoluteFilePath() == targetPath) {
            continue;
        }
        if (!QDir().rename(filePath, targetPath)) {
            qCritical() << "Ошибка: не удалось перенести файл из Sound в BasicSkelAnim:"
                        << filePath << "->" << targetPath;
            return false;
        }
        ++movedCount;
    }

    QStringList subDirPaths;
    QDirIterator dirIt(soundDirPath, QDir::Dirs | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (dirIt.hasNext()) {
        subDirPaths.append(dirIt.next());
    }

    std::sort(subDirPaths.begin(), subDirPaths.end(),
              [](const QString &a, const QString &b) {
                  const int depthA = a.count(QLatin1Char('/'));
                  const int depthB = b.count(QLatin1Char('/'));
                  if (depthA != depthB) {
                      return depthA > depthB;
                  }
                  return a.length() > b.length();
              });

    int removedDirs = 0;
    for (const QString &subDirPath : subDirPaths) {
        if (QDir(subDirPath).isEmpty() && QDir().rmdir(subDirPath)) {
            ++removedDirs;
        } else {
            qCritical() << "Предупреждение: подпапка Sound не удалена:" << subDirPath;
        }
    }

    if (!QDir().rmdir(soundDirPath)) {
        qCritical() << "Предупреждение: папка Sound не удалена:" << soundDirPath;
        return false;
    }

    Q_UNUSED(movedCount);
    Q_UNUSED(removedDirs);
    return true;
}

static QStringList flattenSoundFoldersInConvertation(const QString &creatureConvertDirPath)
{
    QStringList animDirPaths;
    QDirIterator it(creatureConvertDirPath, QDir::Dirs | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString dirPath = it.next();
        if (isBasicSkelAnimFolderName(QFileInfo(dirPath).fileName())) {
            animDirPaths.append(dirPath);
        }
    }
    if (animDirPaths.isEmpty()) {
        return {};
    }

    QStringList flattenedSoundRelPaths;
    for (const QString &animDirPath : animDirPaths) {
        const QFileInfoList soundEntries =
            QDir(animDirPath).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : soundEntries) {
            if (!isSoundFolderName(entry.fileName())) {
                continue;
            }
            const QString soundDirPath = entry.absoluteFilePath();
            if (flattenSoundFolderIntoBasicSkelAnim(soundDirPath, animDirPath)) {
                flattenedSoundRelPaths.append(
                    QDir(creatureConvertDirPath).relativeFilePath(soundDirPath));
            }
        }
    }

    return flattenedSoundRelPaths;
}

static bool syncConvertationFileAfterSoundFlatten(const QString &creatureConvertDirPath,
                                                  const QStringList &flattenedSoundRelPaths)
{
    if (flattenedSoundRelPaths.isEmpty()) {
        return true;
    }

    const QString creatureName = QFileInfo(creatureConvertDirPath).fileName();
    const QString filePath = creatureConvertDirPath + QLatin1Char('/')
                             + creatureName + C_FILE_CONVERTATION_SUFFIX;

    QFile inFile(filePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть convertation-файл:" << filePath;
        return false;
    }

    QStringList lines;
    {
        QTextStream in(&inFile);
        in.setEncoding(QStringConverter::Utf8);
        while (!in.atEnd()) {
            lines.append(in.readLine());
        }
    }
    inFile.close();

    static const QRegularExpression openTagRe(
        QStringLiteral("^<([^<>]+)>$"));
    static const QRegularExpression closeTagRe(
        QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression selfClosingTagRe(
        QStringLiteral("^<[^<>]+/>$"));
    static const QRegularExpression xmlDeclRe(
        QStringLiteral("^<\\?.*\\?>$"));

    QSet<QString> flattenedSet;
    for (const QString &relPath : flattenedSoundRelPaths) {
        flattenedSet.insert(QDir::fromNativeSeparators(relPath));
    }

    struct Scope {
        QString name;
        QString path;
        bool isFlattenedSound = false;
        QString indent;
        QString parentIndent;
    };

    QVector<Scope> scopeStack;
    QStringList resultLines;
    resultLines.reserve(lines.size());

    int removedTagCount = 0;
    int keptFileCount = 0;
    int editedSectionCount = 0;

    auto insideFlattenedSound = [&scopeStack]() {
        for (const Scope &scope : scopeStack) {
            if (scope.isFlattenedSound) {
                return true;
            }
        }
        return false;
    };
    auto innermostFlattenedSoundParentIndent = [&scopeStack]() -> QString {
        for (int i = scopeStack.size() - 1; i >= 0; --i) {
            if (scopeStack.at(i).isFlattenedSound) {
                return scopeStack.at(i).parentIndent;
            }
        }
        return {};
    };

    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const QString indent = line.left(line.length() - trimmed.length());
        const bool insideSound = insideFlattenedSound();

        if (trimmed.isEmpty() || xmlDeclRe.match(trimmed).hasMatch()) {
            if (!insideSound) {
                resultLines.append(line);
            }
            continue;
        }

        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            if (!scopeStack.isEmpty()
                && scopeStack.last().name == closeMatch.captured(1)) {
                const Scope scope = scopeStack.takeLast();
                if (scope.isFlattenedSound) {
                    ++removedTagCount;
                } else {
                    resultLines.append(line);
                }
            } else if (!insideSound) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        if (selfClosingTagRe.match(trimmed).hasMatch()) {
            if (!insideSound) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        const auto openMatch = openTagRe.match(trimmed);
        if (openMatch.hasMatch()) {
            const QString tagName = openMatch.captured(1);

            QStringList currentPath;
            for (const Scope &scope : scopeStack) {
                currentPath.append(scope.name);
            }
            currentPath.append(tagName);
            const QString sectionPath = currentPath.join(QLatin1Char('/'));

            Scope scope;
            scope.name = tagName;
            scope.path = sectionPath;
            scope.isFlattenedSound = isSoundFolderName(tagName)
                                     && flattenedSet.contains(sectionPath);
            if (scope.isFlattenedSound) {
                ++editedSectionCount;
            }
            scope.indent = indent;
            scope.parentIndent = scopeStack.isEmpty()
                                     ? QString()
                                     : scopeStack.last().indent;
            scopeStack.append(scope);

            if (!insideSound && !scope.isFlattenedSound) {
                resultLines.append(line);
            } else {
                ++removedTagCount;
            }
            continue;
        }

        if (insideSound) {
            resultLines.append(innermostFlattenedSoundParentIndent()
                               + QString(C_XML_INDENT_SPACES, QLatin1Char(' '))
                               + trimmed);
            ++keptFileCount;
        } else {
            resultLines.append(line);
        }
    }

    if (editedSectionCount == 0) {
        return true;
    }

    if (!scopeStack.isEmpty()) {
        qCritical() << "Предупреждение: незакрытые теги в convertation-файле:"
                    << filePath;
    }

    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось открыть convertation-файл на запись:" << filePath;
        return false;
    }
    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &outLine : resultLines) {
        outStream << outLine << '\n';
    }
    outStream.flush();
    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать convertation-файл:" << filePath;
        return false;
    }

    Q_UNUSED(removedTagCount);
    Q_UNUSED(keptFileCount);
    return true;
}

static bool processCreature(const QString &creaturePath)
{
    const XdbDocumentPtr doc = loadXdbDocument(creaturePath);
    if (!doc->ok) {
        qCritical() << "Пропуск (не удалось разобрать):" << creaturePath;
        return false;
    }

    const QString creatureName    = QFileInfo(creaturePath).completeBaseName();
    const QString creatureDirPath = g_outputRootDir + QLatin1Char('/') + creatureName;

    QDomDocument working = doc->document.cloneNode(true).toDocument();

    QStringList pathStack;
    inlineXdbReferencesRecursively(working.documentElement(), creaturePath,
                                   pathStack, 0);

    normalizeSrcNameElementsRecursively(working.documentElement());

    QSet<QString> copied;
    relocateFilesInElementRecursively(working.documentElement(), creatureDirPath, copied);

    const QString outFilePath = creatureDirPath + QLatin1Char('/')
                                + creatureName + C_FULL_FILE_SUFFIX + C_EXT_XDB_TXT;
    const QString outDirPath = QFileInfo(outFilePath).absolutePath();

    relativizePathsRecursively(working.documentElement(), outDirPath);

    normalizeUidElementsRecursively(working.documentElement());

    if (!writeXmlToFile(working, outFilePath)) {
        return false;
    }

    const QString clearFilePath = creatureDirPath + QLatin1Char('/')
                                  + creatureName + C_CLEAR_FILE_SUFFIX + C_EXT_XDB_TXT;
    const bool clearWritten = writeClearFileFromFull(outFilePath, clearFilePath);

    if (clearWritten) {
        buildInformationTxt(clearFilePath,
                            g_dataTreeRootDir + QLatin1Char('/') + creatureName
                                + QLatin1Char('/') + C_FILE_INFORMATION);
        copyDestNameIcons(clearFilePath, creatureName);
        const QString treeFilePath = g_dataTreeRootDir + QLatin1Char('/') + creatureName
                                     + QLatin1Char('/') + creatureName + C_FILE_TREE_SUFFIX;
        if (writeTreeFileFromClear(clearFilePath, treeFilePath)) {
            postProcessTreeFile(treeFilePath);
            assignObjectRecordIds(treeFilePath);
            QHash<QString, QString> destRelToSourceAbs;
            buildDataTreeFolders(creatureName, treeFilePath, destRelToSourceAbs);

            const QString convertSrcDir = g_dataTreeRootDir + QLatin1Char('/') + creatureName;
            const QString convertDstDir = g_dataConvertationRootDir + QLatin1Char('/') + creatureName;
            if (!copyDirRecursively(convertSrcDir, convertDstDir)) {
                qCritical() << "Ошибка: копирование data-tree в data-convertation не выполнено"
                            << "| существо:" << creatureName;
            } else {
                const QStringList flattenedModelPaths =
                    flattenTagFoldersInConvertation(convertDstDir, QStringLiteral("Model"));
                syncConvertationFileAfterFlatten(convertDstDir, flattenedModelPaths,
                                                 QStringLiteral("Model"));

                const QStringList flattenedParticleInstancePaths =
                    flattenTagFoldersInConvertation(convertDstDir,
                                                    QStringLiteral("ParticleInstance"));
                syncConvertationFileAfterFlatten(convertDstDir,
                                                 flattenedParticleInstancePaths,
                                                 QStringLiteral("ParticleInstance"));

                const QStringList flattenedSoundPaths =
                    flattenSoundFoldersInConvertation(convertDstDir);
                syncConvertationFileAfterSoundFlatten(convertDstDir, flattenedSoundPaths);
            }
        }
    }

    if (!clearWritten) {
        qCritical() << "Ошибка: clear-файл не записан:" << outFilePath;
    }

    return true;
}

static QString cleanFileNameFor(const QString &fileName)
{
    if (!fileName.endsWith(C_FILE_CONVERTATION_SUFFIX, Qt::CaseInsensitive)) {
        return fileName;
    }
    QString base = fileName;
    base.chop(C_FILE_CONVERTATION_SUFFIX.length());
    return base + C_FILE_CLEAN_SUFFIX;
}

static bool copyConvertationToClean(const QString &srcDirPath, const QString &dstDirPath)
{
    QDir srcDir(srcDirPath);
    if (!srcDir.exists()) {
        qCritical() << "Ошибка: исходная папка не найдена:" << srcDirPath;
        return false;
    }
    if (!QDir().mkpath(dstDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << dstDirPath;
        return false;
    }

    bool ok = true;
    const QFileInfoList entries = srcDir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo &entry : entries) {
        const QString dstPath = dstDirPath + QLatin1Char('/')
        + cleanFileNameFor(entry.fileName());
        if (entry.isDir()) {
            if (!copyConvertationToClean(entry.absoluteFilePath(), dstPath)) {
                ok = false;
            }
            continue;
        }
        if (QFileInfo::exists(dstPath) && !QFile::remove(dstPath)) {
            qCritical() << "Ошибка: не удалось перезаписать файл:" << dstPath;
            ok = false;
            continue;
        }
        if (!QFile::copy(entry.absoluteFilePath(), dstPath)) {
            qCritical() << "Ошибка: не удалось скопировать файл:"
                        << entry.absoluteFilePath() << "->" << dstPath;
            ok = false;
        }
    }
    return ok;
}

static int renameSoundsToWavRecursively(const QString &rootDirPath)
{
    QDirIterator it(rootDirPath, QDir::Files, QDirIterator::Subdirectories);
    QStringList files;
    while (it.hasNext()) {
        files.append(it.next());
    }

    int renamedCount = 0;
    for (const QString &filePath : files) {
        if (!filePath.endsWith(QStringLiteral(".Sounds"), Qt::CaseInsensitive)) {
            continue;
        }
        QString newPath = filePath;
        newPath.chop(QStringLiteral(".Sounds").length());
        newPath += QStringLiteral(".wav");

        if (QFileInfo::exists(newPath) && !QFile::remove(newPath)) {
            qCritical() << "Ошибка: не удалось перезаписать wav:" << newPath;
            continue;
        }
        if (!QFile::rename(filePath, newPath)) {
            qCritical() << "Ошибка: не удалось переименовать:" << filePath
                        << "->" << newPath;
            continue;
        }
        ++renamedCount;
    }
    return renamedCount;
}

struct TagShortening {
    QString longName;
    QString shortName;
};

static const QVector<TagShortening> C_TAG_SHORTENINGS = {
    { QStringLiteral("Creature"),            QStringLiteral("Crt") },
    { QStringLiteral("AdvMapMonsterShared"), QStringLiteral("AMMS") },
    { QStringLiteral("CreatureVisual"),      QStringLiteral("CViz") },
    { QStringLiteral("CreatureDamage"),      QStringLiteral("CDmg") },
    { QStringLiteral("ParticleInstance"),    QStringLiteral("PInst") },
    { QStringLiteral("ModelInstance"),       QStringLiteral("MInst") },
    { QStringLiteral("LightInstance"),       QStringLiteral("LInst") },
    { QStringLiteral("SpeedLineMaterial"),   QStringLiteral("SLMat") },
    { QStringLiteral("DamageEffect"),        QStringLiteral("DEff") },
    { QStringLiteral("BasicSkelAnim"),       QStringLiteral("BSA") },
    { QStringLiteral("SpellVisual"),         QStringLiteral("SpViz") },
    { QStringLiteral("TeleportingMove"),     QStringLiteral("TPMv") },
    { QStringLiteral("MissileShot"),         QStringLiteral("MSht") },
    { QStringLiteral("LineShot"),            QStringLiteral("LSht") },
    { QStringLiteral("Win3DView"),           QStringLiteral("W3DV") },
    { QStringLiteral("Win3DObj"),            QStringLiteral("W3DO") },
    { QStringLiteral("AnimLight"),           QStringLiteral("ALt") },
    { QStringLiteral("AIGeometry"),          QStringLiteral("AIGeo") },
    { QStringLiteral("Textures"),            QStringLiteral("Txrs") },
    { QStringLiteral("Materials"),           QStringLiteral("Mats") },
    { QStringLiteral("Effects"),             QStringLiteral("Effs") },
    { QStringLiteral("Instances"),           QStringLiteral("Insts") },
    { QStringLiteral("Models"),              QStringLiteral("Mods") },
    { QStringLiteral("Lights"),              QStringLiteral("Lts") },
    { QStringLiteral("animations"),          QStringLiteral("Anims") },
    { QStringLiteral("Texture"),             QStringLiteral("Tex") },
    { QStringLiteral("Character"),           QStringLiteral("Char") },
    { QStringLiteral("Material"),            QStringLiteral("Mat") },
    { QStringLiteral("Effect"),              QStringLiteral("Eff") },
    { QStringLiteral("Particle"),            QStringLiteral("Part") },
    { QStringLiteral("Skeleton"),            QStringLiteral("Skel") },
    { QStringLiteral("Geometry"),            QStringLiteral("Geo") },
    { QStringLiteral("AnimSet"),             QStringLiteral("ASet") },
    { QStringLiteral("Sound"),               QStringLiteral("Snd") },
    { QStringLiteral("Item"),                QStringLiteral("Itm") },
    { QStringLiteral("Shot"),                QStringLiteral("Sho") },
    { QStringLiteral("Light"),               QStringLiteral("Lt") },
    { QStringLiteral("Model"),               QStringLiteral("Mod") },
    };

static const QHash<QString, QString> &tagShorteningMap()
{
    static const QHash<QString, QString> map = [] {
        QHash<QString, QString> result;
        for (const TagShortening &item : C_TAG_SHORTENINGS) {
            result.insert(item.longName, item.shortName);
        }
        return result;
    }();
    return map;
}

static const QRegularExpression &tagShorteningRegex()
{
    static const QRegularExpression regex = [] {
        QStringList names;
        names.reserve(C_TAG_SHORTENINGS.size());
        for (const TagShortening &item : C_TAG_SHORTENINGS) {
            names.append(item.longName);
        }

        std::sort(names.begin(), names.end(),
                  [](const QString &a, const QString &b) {
                      return a.length() > b.length();
                  });

        QStringList alternatives;
        alternatives.reserve(names.size());
        for (const QString &name : names) {
            alternatives.append(QRegularExpression::escape(name));
        }

        const QString pattern = QStringLiteral("(?<![.\\w])(%1)(?![\\w])")
                                    .arg(alternatives.join(QLatin1Char('|')));
        return QRegularExpression(pattern);
    }();
    return regex;
}

static QString shortenTagWords(const QString &text, int *replacedCount = nullptr)
{
    QString result;
    result.reserve(text.size());
    qsizetype copyFrom = 0;

    QRegularExpressionMatchIterator it = tagShorteningRegex().globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        result += text.mid(copyFrom, match.capturedStart(1) - copyFrom);
        result += tagShorteningMap().value(match.captured(1), match.captured(1));
        copyFrom = match.capturedEnd(1);
        if (replacedCount) ++*replacedCount;
    }
    result += text.mid(copyFrom);
    return result;
}

static bool shortenCleanFileContent(const QString &filePath)
{
    QFile inFile(filePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть clean-файл:" << filePath;
        return false;
    }

    QStringList lines;
    {
        QTextStream stream(&inFile);
        stream.setEncoding(QStringConverter::Utf8);
        while (!stream.atEnd()) {
            lines.append(stream.readLine());
        }
    }
    inFile.close();

    bool changed     = false;
    int  replacedCount = 0;
    for (QString &line : lines) {
        const QString shortened = shortenTagWords(line, &replacedCount);
        if (shortened != line) {
            line = shortened;
            changed = true;
        }
    }
    if (!changed) {
        return true;
    }

    QSaveFile outFile(filePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось открыть clean-файл на запись:" << filePath;
        return false;
    }
    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &line : lines) {
        outStream << line << '\n';
    }
    outStream.flush();
    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать clean-файл:" << filePath;
        return false;
    }
    return true;
}

static bool renameEntryWithRetry(const QString &oldAbsPath,
                                 const QString &newAbsPath,
                                 int attempts = 5,
                                 int delayMs = 100)
{
    for (int attempt = 1; attempt <= attempts; ++attempt) {
        if (QFile::rename(oldAbsPath, newAbsPath)) {
            return true;
        }
        if (attempt < attempts) {
            QThread::msleep(delayMs);
        }
    }

    const DWORD lastError = GetLastError();
    qCritical() << "Ошибка: не удалось переименовать:" << oldAbsPath
                << "->" << newAbsPath
                << "| GetLastError:" << lastError;

    return false;
}

static bool shortenNamesOnDiskRecursively(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return true;
    }

    bool ok = true;

    const QFileInfoList subDirs =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &subDir : subDirs) {
        if (!shortenNamesOnDiskRecursively(subDir.absoluteFilePath())) {
            ok = false;
        }

        const QString newName = shortenTagWords(subDir.fileName());
        if (newName == subDir.fileName()) {
            continue;
        }
        const QString newPath = dir.absolutePath() + QLatin1Char('/') + newName;
        if (QFileInfo::exists(newPath)) {
            qCritical() << "Предупреждение: сокращённое имя занято, папка оставлена:"
                        << subDir.absoluteFilePath() << "->" << newPath;
            ok = false;
            continue;
        }
        if (!renameEntryWithRetry(subDir.absoluteFilePath(), newPath)) {
            ok = false;
        }
    }

    const QFileInfoList files =
        dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &file : files) {
        const QString newName = shortenTagWords(file.fileName());
        if (newName == file.fileName()) {
            continue;
        }
        const QString newPath = dir.absolutePath() + QLatin1Char('/') + newName;
        if (QFileInfo::exists(newPath)) {
            qCritical() << "Предупреждение: сокращённое имя занято, файл оставлен:"
                        << file.absoluteFilePath() << "->" << newPath;
            ok = false;
            continue;
        }
        if (!renameEntryWithRetry(file.absoluteFilePath(), newPath)) {
            ok = false;
        }
    }

    return ok;
}

static bool shortenCleanContentsRecursively(const QString &dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return true;
    }

    bool ok = true;

    const QFileInfoList subDirs =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &subDir : subDirs) {
        if (!shortenCleanContentsRecursively(subDir.absoluteFilePath())) {
            ok = false;
        }
    }

    const QFileInfoList files =
        dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &file : files) {
        if (file.fileName().endsWith(C_FILE_CLEAN_SUFFIX, Qt::CaseInsensitive)) {
            if (!shortenCleanFileContent(file.absoluteFilePath())) {
                ok = false;
            }
        }
    }

    return ok;
}

static QString normalizeFolderNameByPlus(const QString &folderName)
{
    if (!folderName.contains(C_SECTION_NUMBER_SUFFIX)) {
        return folderName;
    }

    const QStringList segments = folderName.split(QLatin1Char('+'));
    if (segments.size() < 2) {
        return folderName;
    }

    QStringList kept;
    kept.append(segments.first());
    for (int i = 1; i < segments.size(); ++i) {
        const QString segment = segments.at(i);
        bool hasLetter = false;
        for (const QChar &ch : segment) {
            if (ch.isLetter()) {
                hasLetter = true;
                break;
            }
        }
        if (hasLetter) {
            kept.append(segment);
        }
    }

    return kept.join(QLatin1Char('+'));
}

static bool normalizeFolderNamesOnDiskRecursively(const QString &dirPath,
                                                  QHash<QString, QString> &renamedFolders)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return true;
    }

    bool ok = true;

    const QFileInfoList subDirs =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &subDir : subDirs) {
        if (!normalizeFolderNamesOnDiskRecursively(subDir.absoluteFilePath(),
                                                   renamedFolders)) {
            ok = false;
        }

        const QString oldName = subDir.fileName();
        const QString newName = normalizeFolderNameByPlus(oldName);
        if (newName == oldName) {
            continue;
        }

        const QString newPath = dir.absolutePath() + QLatin1Char('/') + newName;
        if (QFileInfo::exists(newPath)) {
            qCritical() << "Предупреждение: нормализованное имя занято, папка оставлена:"
                        << subDir.absoluteFilePath() << "->" << newPath;
            ok = false;
            continue;
        }
        if (!renameEntryWithRetry(subDir.absoluteFilePath(), newPath)) {
            ok = false;
            continue;
        }
        renamedFolders.insert(oldName, newName);
    }

    return ok;
}

static QString replaceRenamedFolderNamesInText(const QString &text,
                                               const QHash<QString, QString> &renamedFolders,
                                               int &replacedCount)
{
    if (renamedFolders.isEmpty() || text.isEmpty()) {
        return text;
    }

    QString result = text;
    for (auto it = renamedFolders.constBegin();
         it != renamedFolders.constEnd(); ++it) {
        const QString &oldName = it.key();
        const QString &newName = it.value();

        int searchPos = 0;
        while (true) {
            const int foundPos = result.indexOf(oldName, searchPos);
            if (foundPos < 0) {
                break;
            }

            const int endPos = foundPos + oldName.length();
            const auto isNameChar = [](const QChar &ch) {
                return ch.isLetterOrNumber()
                || ch == QLatin1Char('_')
                    || ch == QLatin1Char('+');
            };

            const bool leftOk = foundPos == 0
                                || !isNameChar(result.at(foundPos - 1));
            const bool rightOk = endPos == result.length()
                                 || !isNameChar(result.at(endPos));

            if (leftOk && rightOk) {
                result.replace(foundPos, oldName.length(), newName);
                searchPos = foundPos + newName.length();
                ++replacedCount;
            } else {
                searchPos = foundPos + 1;
            }
        }
    }
    return result;
}

static bool applyFolderRenamesToCleanContents(const QString &dirPath,
                                              const QHash<QString, QString> &renamedFolders)
{
    if (renamedFolders.isEmpty()) {
        return true;
    }

    QDir dir(dirPath);
    if (!dir.exists()) {
        return true;
    }

    bool ok = true;

    const QFileInfoList subDirs =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &subDir : subDirs) {
        if (!applyFolderRenamesToCleanContents(subDir.absoluteFilePath(),
                                               renamedFolders)) {
            ok = false;
        }
    }

    const QFileInfoList files =
        dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &file : files) {
        if (!file.fileName().endsWith(C_FILE_CLEAN_SUFFIX, Qt::CaseInsensitive)) {
            continue;
        }

        const QString filePath = file.absoluteFilePath();
        QFile inFile(filePath);
        if (!inFile.open(QIODevice::ReadOnly)) {
            qCritical() << "Ошибка: не удалось открыть clean-файл:" << filePath;
            ok = false;
            continue;
        }

        QStringList lines;
        {
            QTextStream stream(&inFile);
            stream.setEncoding(QStringConverter::Utf8);
            while (!stream.atEnd()) {
                lines.append(stream.readLine());
            }
        }
        inFile.close();

        int replacedCount = 0;
        for (QString &line : lines) {
            line = replaceRenamedFolderNamesInText(line, renamedFolders, replacedCount);
        }

        if (replacedCount == 0) {
            continue;
        }

        QSaveFile outFile(filePath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            qCritical() << "Ошибка: не удалось открыть clean-файл на запись:" << filePath;
            ok = false;
            continue;
        }
        QTextStream outStream(&outFile);
        outStream.setEncoding(QStringConverter::Utf8);
        for (const QString &line : lines) {
            outStream << line << '\n';
        }
        outStream.flush();
        if (!outFile.commit()) {
            qCritical() << "Ошибка: не удалось зафиксировать clean-файл:" << filePath;
            ok = false;
            continue;
        }

    }

    return ok;
}

static bool shortenNamesInClean(const QString &rootDirPath)
{
    QHash<QString, QString> folderRenames;
    const bool normalizedOk =
        normalizeFolderNamesOnDiskRecursively(rootDirPath, folderRenames);
    const bool reflectedOk =
        applyFolderRenamesToCleanContents(rootDirPath, folderRenames);

    const bool renamedOk = shortenNamesOnDiskRecursively(rootDirPath);
    const bool contentOk = shortenCleanContentsRecursively(rootDirPath);
    return normalizedOk && reflectedOk && renamedOk && contentOk;
}

static bool filterCleanFileToExisting(const QString &cleanFilePath)
{
    QFile inFile(cleanFilePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть clean-файл:" << cleanFilePath;
        return false;
    }

    QStringList lines;
    {
        QTextStream in(&inFile);
        in.setEncoding(QStringConverter::Utf8);
        while (!in.atEnd()) {
            lines.append(in.readLine());
        }
    }
    inFile.close();

    const QString baseDirPath = QFileInfo(cleanFilePath).absolutePath();

    static const QRegularExpression openTagRe(QStringLiteral("^<([^<>]+)>$"));
    static const QRegularExpression closeTagRe(QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression selfClosingTagRe(QStringLiteral("^<[^<>]+/>$"));
    static const QRegularExpression xmlDeclRe(QStringLiteral("^<\\?.*\\?>$"));

    QStringList scopeStack;
    QStringList resultLines;
    QSet<QString> seenEntries;
    int keptCount        = 0;
    int removedCount     = 0;
    int duplicatesRemoved = 0;
    int updatedSoundCount = 0;

    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const QString indent  = line.left(line.length() - trimmed.length());

        if (trimmed.isEmpty() || xmlDeclRe.match(trimmed).hasMatch()) {
            resultLines.append(line);
            continue;
        }

        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            if (!scopeStack.isEmpty() && scopeStack.last() == closeMatch.captured(1)) {
                scopeStack.pop_back();
            }
            resultLines.append(line);
            continue;
        }

        const auto openMatch = openTagRe.match(trimmed);
        if (openMatch.hasMatch()) {
            scopeStack.append(openMatch.captured(1));
            resultLines.append(line);
            continue;
        }

        if (selfClosingTagRe.match(trimmed).hasMatch()) {
            resultLines.append(line);
            continue;
        }

        QString fileRef = trimmed;
        QString xpointerTail;
        const int xpointerPos = fileRef.indexOf(C_XPOINTER_MARK);
        if (xpointerPos >= 0) {
            xpointerTail = fileRef.mid(xpointerPos);
            fileRef = fileRef.left(xpointerPos).trimmed();
        }

        const int sepPos = fileRef.indexOf(C_TREE_MERGE_SEPARATOR);
        if (sepPos >= 0) {
            fileRef = fileRef.mid(sepPos + C_TREE_MERGE_SEPARATOR.length()).trimmed();
        }

        QString scopePath = baseDirPath;
        for (const QString &scope : scopeStack) {
            scopePath += QLatin1Char('/') + scope;
        }

        auto resolveFile = [&](const QString &ref) -> QString {
            if (isDriveLetterPath(ref) || ref.startsWith(QLatin1Char('/'))) {
                return QDir::cleanPath(ref);
            }
            return QDir::cleanPath(scopePath + QLatin1Char('/') + ref);
        };

        if (fileRef.endsWith(QStringLiteral(".Sounds"), Qt::CaseInsensitive)) {
            QString wavRef = fileRef;
            wavRef.chop(QStringLiteral(".Sounds").length());
            wavRef += QStringLiteral(".wav");
            if (QFileInfo::exists(resolveFile(wavRef))) {
                fileRef = wavRef;
                ++updatedSoundCount;
            }
        }

        if (QFileInfo::exists(resolveFile(fileRef))) {
            const QString canonicalPath = resolveFile(fileRef);
            if (seenEntries.contains(canonicalPath)) {
                ++duplicatesRemoved;
                continue;
            }
            seenEntries.insert(canonicalPath);
            resultLines.append(indent + fileRef + xpointerTail);
            ++keptCount;
        } else {
            ++removedCount;
        }
    }

    QSaveFile outFile(cleanFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось открыть clean-файл на запись:" << cleanFilePath;
        return false;
    }
    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &line : resultLines) {
        outStream << line << '\n';
    }
    outStream.flush();
    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать clean-файл:" << cleanFilePath;
        return false;
    }

    Q_UNUSED(keptCount);
    Q_UNUSED(removedCount);
    Q_UNUSED(duplicatesRemoved);
    Q_UNUSED(updatedSoundCount);
    return true;
}

static bool postProcessClean()
{
    const QString dataConvertRoot = g_dataConvertationRootDir;
    const QString dataCleanRoot   = g_rootDir + QLatin1Char('/') + C_DIR_CLEAN_OUT;

    if (QDir(dataCleanRoot).exists()) {
        if (!QDir(dataCleanRoot).removeRecursively()) {
            qCritical() << "Ошибка: не удалось удалить существующую data-clean:"
                        << dataCleanRoot;
            return false;
        }
    }
    if (!copyConvertationToClean(dataConvertRoot, dataCleanRoot)) {
        qCritical() << "Ошибка: копирование data-convertation в data-clean не удалось";
        return false;
    }

    if (!shortenNamesInClean(dataCleanRoot)) {
        qCritical() << "Предупреждение: сокращение имён в data-clean прошло с ошибками";
    }

    renameSoundsToWavRecursively(dataCleanRoot);

    QDirIterator cleanIt(dataCleanRoot,
                         QStringList{ QStringLiteral("*_clean.xdb.txt") },
                         QDir::Files, QDirIterator::Subdirectories);
    QStringList cleanFiles;
    while (cleanIt.hasNext()) {
        cleanFiles.append(cleanIt.next());
    }
    for (const QString &cleanFile : cleanFiles) {
        filterCleanFileToExisting(cleanFile);
    }
    return true;
}

static QString blendFileNameFor(const QString &fileName)
{
    if (!fileName.endsWith(C_FILE_CLEAN_SUFFIX, Qt::CaseInsensitive)) {
        return fileName;
    }
    QString base = fileName;
    base.chop(C_FILE_CLEAN_SUFFIX.length());
    return base + C_FILE_BLEND_SUFFIX;
}

static bool folderContainsEffects(const QDir &dir)
{
    return !dir.entryList({ QStringLiteral("*") + C_EXT_EFFECTS }, QDir::Files).isEmpty();
}

static bool isEffectFileName(const QString &fileName)
{
    return fileName.endsWith(C_EXT_EFFECTS, Qt::CaseInsensitive);
}

static bool isEffectTagName(const QString &tagName)
{
    const int plusPos = tagName.lastIndexOf(QLatin1Char('+'));
    const QString tag = (plusPos >= 0) ? tagName.mid(plusPos + 1) : tagName;

    return tag.compare(QStringLiteral("Eff"), Qt::CaseInsensitive) == 0
           || tag.compare(QStringLiteral("Effs"), Qt::CaseInsensitive) == 0
           || tag.compare(QStringLiteral("Effect"), Qt::CaseInsensitive) == 0
           || tag.compare(QStringLiteral("Effects"), Qt::CaseInsensitive) == 0;
}

static bool isEffectFolderName(const QString &dirName)
{
    return isEffectTagName(dirName);
}

static bool isDdsFileName(const QString &fileName)
{
    return fileName.endsWith(C_EXT_DDS, Qt::CaseInsensitive);
}

enum class BlendCopyMode
{
    Free,
    InCrt,
    InCrtCviz,
    InCrtChar
};

static const QString C_DIR_CREATURE_SUFFIX = QStringLiteral("Crt");
static const QString C_DIR_VISUAL_SUFFIX   = QStringLiteral("CViz");
static const QString C_DIR_CHAR_SUFFIX     = QStringLiteral("Char");

static BlendCopyMode blendChildCopyMode(BlendCopyMode mode, const QString &dirName)
{
    const bool isCrtDir  = dirName.endsWith(C_DIR_CREATURE_SUFFIX, Qt::CaseInsensitive);
    const bool isCvizDir = dirName.endsWith(C_DIR_VISUAL_SUFFIX, Qt::CaseInsensitive);
    const bool isCharDir = dirName.endsWith(C_DIR_CHAR_SUFFIX, Qt::CaseInsensitive);

    switch (mode) {
    case BlendCopyMode::Free:
        if (isCrtDir) {
            return BlendCopyMode::InCrt;
        }
        return BlendCopyMode::Free;
    case BlendCopyMode::InCrt:
        if (isCvizDir) {
            return BlendCopyMode::InCrtCviz;
        }
        return BlendCopyMode::InCrt;
    case BlendCopyMode::InCrtCviz:
        if (isCharDir) {
            return BlendCopyMode::InCrtChar;
        }
        return BlendCopyMode::InCrtCviz;
    case BlendCopyMode::InCrtChar:
        if (isCrtDir) {
            return BlendCopyMode::InCrt;
        }
        return BlendCopyMode::Free;
    }
    return mode;
}

static bool copyCleanToBlend(const QString &srcDirPath,
                             const QString &dstDirPath,
                             BlendCopyMode mode = BlendCopyMode::Free)
{
    QDir srcDir(srcDirPath);
    if (!srcDir.exists()) {
        qCritical() << "Ошибка: исходная папка не найдена:" << srcDirPath;
        return false;
    }
    if (!QDir().mkpath(dstDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << dstDirPath;
        return false;
    }

    const bool effectsInThisDir = folderContainsEffects(srcDir);

    bool ok = true;
    const QFileInfoList entries = srcDir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo &entry : entries) {
        if (entry.isDir()) {
            if (isEffectFolderName(entry.fileName())) {
                continue;
            }
            const BlendCopyMode childMode =
                blendChildCopyMode(mode, entry.fileName());

            if (childMode == mode
                && (mode == BlendCopyMode::InCrt
                    || mode == BlendCopyMode::InCrtCviz)) {
                continue;
            }
            const QString dstPath = dstDirPath + QLatin1Char('/')
                                    + blendFileNameFor(entry.fileName());
            if (!copyCleanToBlend(entry.absoluteFilePath(), dstPath, childMode)) {
                ok = false;
            }
            continue;
        }

        if (mode == BlendCopyMode::InCrt || mode == BlendCopyMode::InCrtCviz) {
            continue;
        }

        const QString name = entry.fileName();
        if (name.endsWith(C_EXT_AI_GEOMETRIES, Qt::CaseInsensitive)) {
            continue;
        }
        if (isEffectFileName(name)) {
            continue;
        }
        if (effectsInThisDir && isDdsFileName(name)) {
            continue;
        }

        const QString dstPath = dstDirPath + QLatin1Char('/')
                                + blendFileNameFor(entry.fileName());
        if (QFileInfo::exists(dstPath) && !QFile::remove(dstPath)) {
            qCritical() << "Ошибка: не удалось перезаписать файл:" << dstPath;
            ok = false;
            continue;
        }
        if (!QFile::copy(entry.absoluteFilePath(), dstPath)) {
            qCritical() << "Ошибка: не удалось скопировать файл:"
                        << entry.absoluteFilePath() << "->" << dstPath;
            ok = false;
        }
    }
    return ok;
}

static const QStringList C_BLEND_REMOVED_REF_EXTENSIONS = {
    C_EXT_AI_GEOMETRIES,
    C_EXT_EFFECTS,
};

static bool lineContainsRemovedRefExtension(const QString &line)
{
    for (const QString &extension : C_BLEND_REMOVED_REF_EXTENSIONS) {
        if (line.contains(extension, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

static bool removeUnneededRefsFromBlendFiles(const QString &blendRoot)
{
    int totalRemoved = 0;
    int changedFiles = 0;

    QDirIterator blendIt(blendRoot,
                         QStringList{ QStringLiteral("*") + C_FILE_BLEND_SUFFIX },
                         QDir::Files, QDirIterator::Subdirectories);
    while (blendIt.hasNext()) {
        const QString blendFilePath = QDir::cleanPath(blendIt.next());

        QFile inFile(blendFilePath);
        if (!inFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qCritical() << "Ошибка: не удалось открыть blend-файл:" << blendFilePath;
            return false;
        }

        QStringList lines;
        {
            QTextStream in(&inFile);
            in.setEncoding(QStringConverter::Utf8);
            while (!in.atEnd()) {
                lines.append(in.readLine());
            }
        }
        inFile.close();

        QStringList resultLines;
        resultLines.reserve(lines.size());
        int removedCount = 0;

        static const QRegularExpression openTagRe(
            QStringLiteral("^<([^<>\\s/!?]+)(?:\\s[^>]*)?>$"));
        static const QRegularExpression closeTagRe(
            QStringLiteral("^</([^<>\\s]+)>$"));

        int effectDepth = 0;
        QString effectTagName;

        for (const QString &line : lines) {
            const QString trimmed = line.trimmed();

            if (effectDepth > 0) {
                ++removedCount;

                const auto closeMatch = closeTagRe.match(trimmed);
                if (closeMatch.hasMatch()
                    && closeMatch.captured(1) == effectTagName) {
                    --effectDepth;
                } else {
                    const auto openMatch = openTagRe.match(trimmed);
                    if (openMatch.hasMatch()
                        && openMatch.captured(1) == effectTagName) {
                        ++effectDepth;
                    }
                }
                continue;
            }

            if (lineContainsRemovedRefExtension(line)) {
                ++removedCount;
                continue;
            }

            const auto openMatch = openTagRe.match(trimmed);
            if (openMatch.hasMatch()
                && isEffectTagName(openMatch.captured(1))) {
                effectTagName = openMatch.captured(1);
                effectDepth = 1;
                ++removedCount;
                continue;
            }

            resultLines.append(line);
        }

        if (removedCount == 0) {
            continue;
        }

        int emptyPairCount = 0;
        resultLines = removeEmptyPairLines(resultLines, emptyPairCount);

        QSaveFile outFile(blendFilePath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            qCritical() << "Ошибка: не удалось открыть blend-файл на запись:"
                        << blendFilePath;
            return false;
        }
        QTextStream outStream(&outFile);
        outStream.setEncoding(QStringConverter::Utf8);
        for (const QString &resultLine : resultLines) {
            outStream << resultLine << '\n';
        }
        outStream.flush();
        if (!outFile.commit()) {
            qCritical() << "Ошибка: не удалось зафиксировать blend-файл:"
                        << blendFilePath;
            return false;
        }

        ++changedFiles;
        totalRemoved += removedCount;
    }

    return true;
}

static bool updateBlendFileForConvertedAssets(
    const QString &blendFilePath,
    const QSet<QString> &removedFiles,
    const QHash<QString, QString> &pairing);

static bool actualizeBlendFiles(const QString &blendRoot)
{
    QDirIterator blendIt(blendRoot,
                         QStringList{ QStringLiteral("*") + C_FILE_BLEND_SUFFIX },
                         QDir::Files, QDirIterator::Subdirectories);
    bool ok = true;
    while (blendIt.hasNext()) {
        const QString blendXdbPath = QDir::cleanPath(blendIt.next());
        if (updateBlendFileForConvertedAssets(blendXdbPath,
                                              QSet<QString>(),
                                              QHash<QString, QString>()))
            continue;
        qCritical() << "Ошибка: не удалось актуализировать blend-файл:" << blendXdbPath;
        ok = false;
    }
    return ok;
}

static bool stageCopyToBlend()
{
    const QString dataCleanRoot = g_rootDir + QLatin1Char('/') + C_DIR_CLEAN_OUT;
    const QString dataBlendRoot = g_rootDir + QLatin1Char('/') + C_DIR_BLEND_OUT;

    if (!QDir(dataCleanRoot).exists()) {
        qCritical() << "Ошибка: папка не найдена:" << dataCleanRoot;
        return false;
    }

    if (QDir(dataBlendRoot).exists()) {
        if (!QDir(dataBlendRoot).removeRecursively()) {
            qCritical() << "Ошибка: не удалось удалить существующую data-blend:"
                        << dataBlendRoot;
            return false;
        }
    }

    if (!copyCleanToBlend(dataCleanRoot, dataBlendRoot)) {
        qCritical() << "Ошибка: копирование data-clean в data-blend не удалось";
        return false;
    }
    if (!removeUnneededRefsFromBlendFiles(dataBlendRoot)) {
        qCritical() << "Ошибка: очистка ссылок на эффекты и AIGeometries в data-blend не удалась";
        return false;
    }
    if (!actualizeBlendFiles(dataBlendRoot)) {
        qCritical() << "Ошибка: актуализация _blend.xdb.txt не удалась";
        return false;
    }
    return true;
}

struct AnimationRefInsert
{
    QStringList parts;
    QString     fileName;
};

static int insertAnimationBlendRefs(QStringList &resultLines,
                                    const QVector<AnimationRefInsert> &pending)
{
    if (pending.isEmpty()) {
        return 0;
    }

    QVector<AnimationRefInsert> items = pending;
    std::sort(items.begin(), items.end(),
              [](const AnimationRefInsert &a, const AnimationRefInsert &b) {
                  if (a.parts != b.parts) {
                      return a.parts < b.parts;
                  }
                  return a.fileName.compare(b.fileName, Qt::CaseInsensitive) < 0;
              });

    QVector<AnimationRefInsert> unique;
    QSet<QString> seenKeys;
    for (const AnimationRefInsert &item : items) {
        const QString key = item.parts.join(QLatin1Char('/'))
        + QLatin1Char('/') + item.fileName;
        if (seenKeys.contains(key)) {
            continue;
        }
        seenKeys.insert(key);
        unique.append(item);
    }

    static const QRegularExpression openTagRe(QStringLiteral("^<([^<>]+)>$"));
    static const QRegularExpression closeTagRe(QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression selfClosingTagRe(QStringLiteral("^<[^<>]+/>$"));
    static const QRegularExpression xmlDeclRe(QStringLiteral("^<\\?.*\\?>$"));

    int insertAt = resultLines.size();
    for (int i = resultLines.size() - 1; i >= 0; --i) {
        const QString trimmed = resultLines.at(i).trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (closeTagRe.match(trimmed).hasMatch()) {
            insertAt = i;
        }
        break;
    }

    QStringList docOpenTags;
    for (int i = 0; i < insertAt; ++i) {
        const QString trimmed = resultLines.at(i).trimmed();
        if (trimmed.isEmpty() || xmlDeclRe.match(trimmed).hasMatch()) {
            continue;
        }
        if (selfClosingTagRe.match(trimmed).hasMatch()) {
            continue;
        }
        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            if (!docOpenTags.isEmpty()
                && docOpenTags.last() == closeMatch.captured(1)) {
                docOpenTags.removeLast();
            }
            continue;
        }
        const auto openMatch = openTagRe.match(trimmed);
        if (openMatch.hasMatch()) {
            const QString tagName = openMatch.captured(1);
            const int spacePos = tagName.indexOf(QLatin1Char(' '));
            docOpenTags.append((spacePos >= 0) ? tagName.left(spacePos) : tagName);
        }
    }

    auto alreadyReferenced = [&](const AnimationRefInsert &item) {
        const QString tail = QDir::fromNativeSeparators(
            item.parts.join(QLatin1Char('/')) + QLatin1Char('/') + item.fileName);
        const QString fileNameOnly = item.fileName;
        for (const QString &line : resultLines) {
            if (line.contains(tail, Qt::CaseInsensitive)
                || line.contains(fileNameOnly, Qt::CaseInsensitive)) {
                return true;
            }
        }
        return false;
    };

    auto isXmlSafeName = [](const QString &name) {
        if (name.isEmpty()) {
            return false;
        }
        for (const QChar &ch : name) {
            if (!ch.isLetterOrNumber()
                && ch != QLatin1Char('_')
                && ch != QLatin1Char('-')
                && ch != QLatin1Char('.')) {
                return false;
            }
        }
        return true;
    };

    auto indentFor = [](int depth) {
        return QString(qsizetype(C_XML_INDENT_SPACES) * qMax(0, depth),
                       QLatin1Char(' '));
    };

    QStringList blockLines;
    QStringList blockOpenTags;
    int insertedCount = 0;

    for (const AnimationRefInsert &item : unique) {
        if (alreadyReferenced(item)) {
            continue;
        }

        const QStringList fullChain = docOpenTags + blockOpenTags;

        int matched = 0;
        while (matched < fullChain.size() && matched < item.parts.size()
               && fullChain.at(matched) == item.parts.at(matched)) {
            ++matched;
        }

        while (!blockOpenTags.isEmpty()
               && docOpenTags.size() + blockOpenTags.size() > matched) {
            blockLines.append(indentFor(docOpenTags.size() + blockOpenTags.size() - 1)
                              + QStringLiteral("</")
                              + blockOpenTags.last()
                              + QLatin1Char('>'));
            blockOpenTags.removeLast();
        }

        const int junkDepth = qMax(0, docOpenTags.size() - matched);

        int opened = 0;
        if (junkDepth == 0) {
            for (int i = matched; i < item.parts.size(); ++i) {
                const QString &part = item.parts.at(i);
                if (!isXmlSafeName(part)) {
                    break;
                }
                blockLines.append(indentFor(docOpenTags.size() + blockOpenTags.size())
                                  + QLatin1Char('<') + part + QLatin1Char('>'));
                blockOpenTags.append(part);
                ++opened;
            }
        }

        QStringList tail;
        for (int i = matched + opened; i < item.parts.size(); ++i) {
            tail.append(item.parts.at(i));
        }
        tail.append(item.fileName);

        QString refLine = indentFor(docOpenTags.size() + blockOpenTags.size());
        for (int i = 0; i < junkDepth; ++i) {
            refLine += QStringLiteral("../");
        }
        refLine += QDir::fromNativeSeparators(tail.join(QLatin1Char('/')));

        blockLines.append(refLine);
        ++insertedCount;
    }

    while (!blockOpenTags.isEmpty()) {
        blockLines.append(indentFor(docOpenTags.size() + blockOpenTags.size() - 1)
                          + QStringLiteral("</")
                          + blockOpenTags.last()
                          + QLatin1Char('>'));
        blockOpenTags.removeLast();
    }

    for (const QString &line : blockLines) {
        resultLines.insert(insertAt, line);
        ++insertAt;
    }

    return insertedCount;
}

static bool updateBlendFileForConvertedAssets(
    const QString &blendFilePath,
    const QSet<QString> &removedFiles,
    const QHash<QString, QString> &pairing)
{
    QFile inFile(blendFilePath);
    if (!inFile.open(QIODevice::ReadOnly)) {
        qCritical() << "Ошибка: не удалось открыть blend-файл:" << blendFilePath;
        return false;
    }

    QStringList lines;
    {
        QTextStream in(&inFile);
        in.setEncoding(QStringConverter::Utf8);
        while (!in.atEnd()) lines.append(in.readLine());
    }
    inFile.close();

    const QString baseDirPath = QFileInfo(blendFilePath).absolutePath();

    static const QRegularExpression openTagRe(QStringLiteral("^<([^<>]+)>$"));
    static const QRegularExpression closeTagRe(QStringLiteral("^</([^<>]+)>$"));
    static const QRegularExpression selfClosingTagRe(QStringLiteral("^<[^<>]+/>$"));
    static const QRegularExpression xmlDeclRe(QStringLiteral("^<\\?.*\\?>$"));

    QHash<QString, QString> animationPairing;
    for (auto it = pairing.constBegin(); it != pairing.constEnd(); ++it) {
        if (it.key().endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive))
            animationPairing.insert(it.key(), it.value());
    }

    QStringList scopeStack;
    QStringList resultLines;
    QSet<QString> referencedPaths;
    int updatedCount = 0;
    int removedCount = 0;

    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        const QString indent  = line.left(line.length() - trimmed.length());

        if (trimmed.isEmpty() || xmlDeclRe.match(trimmed).hasMatch()) {
            resultLines.append(line); continue;
        }

        const auto closeMatch = closeTagRe.match(trimmed);
        if (closeMatch.hasMatch()) {
            if (!scopeStack.isEmpty() && scopeStack.last() == closeMatch.captured(1))
                scopeStack.pop_back();
            resultLines.append(line); continue;
        }

        const auto openMatch = openTagRe.match(trimmed);
        if (openMatch.hasMatch()) {
            scopeStack.append(openMatch.captured(1));
            resultLines.append(line); continue;
        }

        if (selfClosingTagRe.match(trimmed).hasMatch()) {
            resultLines.append(line); continue;
        }

        QString lineBody = trimmed;
        QString xpointerTail;
        const int xpointerPos = lineBody.indexOf(C_XPOINTER_MARK);
        if (xpointerPos >= 0) {
            xpointerTail = lineBody.mid(xpointerPos);
            lineBody = lineBody.left(xpointerPos).trimmed();
        }

        QString headPart;
        const int sepPos = lineBody.indexOf(C_TREE_MERGE_SEPARATOR);
        if (sepPos >= 0) {
            headPart = lineBody.left(sepPos + C_TREE_MERGE_SEPARATOR.length());
            lineBody = lineBody.mid(sepPos + C_TREE_MERGE_SEPARATOR.length()).trimmed();
        }

        QString scopePath = baseDirPath;
        for (const QString &scope : scopeStack)
            scopePath += QLatin1Char('/') + scope;

        auto resolveFile = [&](const QString &ref) -> QString {
            if (isDriveLetterPath(ref) || ref.startsWith(QLatin1Char('/')))
                return QDir::cleanPath(ref);
            return QDir::cleanPath(scopePath + QLatin1Char('/') + ref);
        };
        auto resolveRoot = [&](const QString &ref) -> QString {
            if (isDriveLetterPath(ref) || ref.startsWith(QLatin1Char('/')))
                return QDir::cleanPath(ref);
            return QDir::cleanPath(baseDirPath + QLatin1Char('/') + ref);
        };
        auto buildConvertedRef = [&](const QString &origBody,
                                     const QString &convertedAbsPath) -> QString {
            const QString origClean = QDir::fromNativeSeparators(origBody);
            const bool wasAbsolute = isDriveLetterPath(origClean)
                                     || origClean.startsWith(QLatin1Char('/'));
            if (wasAbsolute)
                return QDir::fromNativeSeparators(convertedAbsPath);
            return QDir::fromNativeSeparators(
                QDir(scopePath).relativeFilePath(convertedAbsPath));
        };

        const QString resolved     = resolveFile(lineBody);
        const QString resolvedRoot = resolveRoot(lineBody);
        referencedPaths.insert(resolved);
        referencedPaths.insert(resolvedRoot);

        auto pairIt = pairing.constFind(resolved);
        if (pairIt == pairing.constEnd()) pairIt = pairing.constFind(resolvedRoot);
        if (pairIt != pairing.constEnd()) {
            const QString newRef = buildConvertedRef(lineBody, pairIt.value());
            resultLines.append(indent + headPart + newRef + xpointerTail);
            referencedPaths.insert(pairIt.value());
            ++updatedCount;
            continue;
        }

        if (removedFiles.contains(resolved) || removedFiles.contains(resolvedRoot)) {
            qInfo() << "Удалена ссылка:" << resolved;
            ++removedCount;
            continue;
        }

        if (QFileInfo::exists(resolved) || QFileInfo::exists(resolvedRoot)) {
            resultLines.append(line);
            continue;
        }

        qInfo() << "Удалена ссылка на отсутствующий файл:" << resolved;
        ++removedCount;
    }

    QVector<AnimationRefInsert> pendingAnimRefs;
    for (auto it = animationPairing.constBegin(); it != animationPairing.constEnd(); ++it) {
        if (referencedPaths.contains(it.value())) continue;

        const QString folder = QFileInfo(it.value()).absolutePath();
        const QString prefix = QDir::cleanPath(QDir::fromNativeSeparators(baseDirPath)) + QLatin1Char('/');
        const QString folderClean = QDir::cleanPath(QDir::fromNativeSeparators(folder));
        if (!folderClean.startsWith(prefix, Qt::CaseInsensitive)) continue;

        AnimationRefInsert insert;
        insert.parts = folderClean.mid(prefix.length())
                           .split(QLatin1Char('/'), Qt::SkipEmptyParts);
        insert.fileName = QFileInfo(it.value()).fileName();
        if (insert.parts.isEmpty()) continue;
        pendingAnimRefs.append(insert);
    }

    int removedPairCount = 0;
    resultLines = removeEmptyPairLines(resultLines, removedPairCount);

    if (updatedCount == 0 && removedCount == 0
        && pendingAnimRefs.isEmpty() && removedPairCount == 0)
        return true;

    int insertedCount = 0;
    if (!pendingAnimRefs.isEmpty())
        insertedCount = insertAnimationBlendRefs(resultLines, pendingAnimRefs);

    QSaveFile outFile(blendFilePath);
    if (!outFile.open(QIODevice::WriteOnly)) {
        qCritical() << "Ошибка: не удалось открыть blend-файл на запись:" << blendFilePath;
        return false;
    }
    QTextStream outStream(&outFile);
    outStream.setEncoding(QStringConverter::Utf8);
    for (const QString &resultLine : resultLines)
        outStream << resultLine << '\n';
    outStream.flush();
    if (!outFile.commit()) {
        qCritical() << "Ошибка: не удалось зафиксировать blend-файл:" << blendFilePath;
        return false;
    }

    qInfo() << "Обновлён blend-файл:" << blendFilePath
            << "| переписано на .blend:" << updatedCount
            << "| удалено ссылок:" << removedCount
            << "| удалено пустых тегов:" << removedPairCount
            << "| вставлено ссылок на анимации:" << insertedCount;
    return true;
}

static const QString C_DIR_DATA_FINAL     = QStringLiteral("data-final");
static const QString C_MODEL_FILE_PREFIX  = QStringLiteral("Model");
static const QString C_GROUP_SEPARATOR    = QStringLiteral("+++");

static const QString C_GROUP_PREFIX_TEXTURE   = QStringLiteral("TEXTURE");
static const QString C_GROUP_PREFIX_SKELETON  = QStringLiteral("SKELETON");
static const QString C_GROUP_PREFIX_GEOMETRY  = QStringLiteral("GEOMETRY");
static const QString C_GROUP_PREFIX_ANIMATION = QStringLiteral("ANIMATION");

static const QString C_FILE_MATERIAL_MAP = QStringLiteral("_materials.txt");

static const QString C_GROUP_PREFIX_SOUND = QStringLiteral("SOUND");
static const QString C_FILE_SOUND_MAP     = QStringLiteral("_sounds.txt");
static const QString C_FILE_ANIM_FRAMES   = QStringLiteral("_animframes.txt");

static const QString C_EXT_GR2 = QStringLiteral(".gr2");
static const QString C_EXT_SMD = QStringLiteral(".smd");
static const QString C_EXT_WAV = QStringLiteral(".wav");
static const QString C_EXT_TXT = QStringLiteral(".txt");
static const QString C_EXT_TGA = QStringLiteral(".tga");

static const QString C_TAG_MODEL           = QStringLiteral("Mod");
static const QString C_TAG_MODEL_INSTANCE  = QStringLiteral("MInst");
static const QString C_TAG_ANIMSET         = QStringLiteral("ASet");
static const QString C_TAG_BASIC_SKEL_ANIM = QStringLiteral("BSA");
static const QString C_TAG_MATERIAL        = QStringLiteral("Mat");
static const QString C_TAG_TEXTURE         = QStringLiteral("Tex");
static const QString C_TAG_TEXTURES        = QStringLiteral("Txrs");
static const QString C_TAG_SKELETON        = QStringLiteral("Skel");
static const QString C_TAG_GEOMETRY        = QStringLiteral("Geo");
static const QString C_TAG_AI_GEOMETRY     = QStringLiteral("AIGeo");

static const QString C_TREE_NAME_SEPARATOR = QStringLiteral("+");

static const QStringList C_FINAL_FOLDER_TAGS = {
    QStringLiteral("Crt"),
    QStringLiteral("Creature"),
    QStringLiteral("AMMS"),
    QStringLiteral("AdvMapMonsterShared"),
    QStringLiteral("CViz"),
    QStringLiteral("CreatureVisual"),
    QStringLiteral("CDmg"),
    QStringLiteral("CreatureDamage"),
    QStringLiteral("PInst"),
    QStringLiteral("ParticleInstance"),
    QStringLiteral("Part"),
    QStringLiteral("Particle"),
    QStringLiteral("MInst"),
    QStringLiteral("ModelInstance"),
    QStringLiteral("Mod"),
    QStringLiteral("Model"),
    QStringLiteral("LInst"),
    QStringLiteral("LightInstance"),
    QStringLiteral("SLMat"),
    QStringLiteral("SpeedLineMaterial"),
    QStringLiteral("DEff"),
    QStringLiteral("DamageEffect"),
    QStringLiteral("BSA"),
    QStringLiteral("BasicSkelAnim"),
    QStringLiteral("SpViz"),
    QStringLiteral("SpellVisual"),
    QStringLiteral("TPMv"),
    QStringLiteral("TeleportingMove"),
    QStringLiteral("MSht"),
    QStringLiteral("MissileShot"),
    QStringLiteral("LSht"),
    QStringLiteral("LineShot"),
    QStringLiteral("W3DV"),
    QStringLiteral("Win3DView"),
    QStringLiteral("W3DO"),
    QStringLiteral("Win3DObj"),
    QStringLiteral("ALt"),
    QStringLiteral("AnimLight"),
    QStringLiteral("AIGeo"),
    QStringLiteral("AIGeometry"),
    QStringLiteral("Txrs"),
    QStringLiteral("Textures"),
    QStringLiteral("Mats"),
    QStringLiteral("Materials"),
    QStringLiteral("Effs"),
    QStringLiteral("Effects"),
    QStringLiteral("Insts"),
    QStringLiteral("Instances"),
    QStringLiteral("Lts"),
    QStringLiteral("Lights"),
    QStringLiteral("Anims"),
    QStringLiteral("animations"),
    QStringLiteral("Tex"),
    QStringLiteral("Texture"),
    QStringLiteral("Char"),
    QStringLiteral("Character"),
    QStringLiteral("Mat"),
    QStringLiteral("Material"),
    QStringLiteral("Eff"),
    QStringLiteral("Effect"),
    QStringLiteral("Skel"),
    QStringLiteral("Skeleton"),
    QStringLiteral("Geo"),
    QStringLiteral("Geometry"),
    QStringLiteral("ASet"),
    QStringLiteral("AnimSet"),
    QStringLiteral("Snd"),
    QStringLiteral("Sound"),
    QStringLiteral("Itm"),
    QStringLiteral("Item"),
    QStringLiteral("Sho"),
    QStringLiteral("Shot"),
    QStringLiteral("Lt"),
    QStringLiteral("Light"),
};

static bool isFinalFolderTag(const QString &tagName)
{
    for (const QString &tag : C_FINAL_FOLDER_TAGS) {
        if (tagName.compare(tag, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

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

static const QString C_BLENDER_PATH     = QStringLiteral("D:/programms/Blender Foundation/Blender 4.5/blender.exe");
static const QString C_ENV_BLENDER_PATH = QStringLiteral("BLENDER_PATH");
static const QString C_EXT_BLEND        = QStringLiteral(".blend");

static const QString C_FILE_BLEND_SCRIPT = QStringLiteral("_final_build.py");

static const QString C_PREFIX_MODEL_SMD     = QStringLiteral("MODEL");
static const QString C_PREFIX_ANIMATION_SMD = QStringLiteral("ANIMATION");
static const QString C_FILE_ANIMATION_MERGED = QStringLiteral("ANIMATION.smd");

static const bool C_GEOMETRY_SMD_FLIP_U = false;

static int g_noesisFailures      = 0;
static int g_geometrySmdFailures = 0;
static int g_blendFailures       = 0;

static QString fileRefFromTreeLine(const QString &line)
{
    QString content = line;
    const int xpointerPos = content.indexOf(C_XPOINTER_MARK);
    if (xpointerPos >= 0) {
        content = content.left(xpointerPos);
    }
    content = content.trimmed();
    const int sepPos = content.lastIndexOf(C_TREE_MERGE_SEPARATOR);
    if (sepPos >= 0) {
        content = content.mid(sepPos + C_TREE_MERGE_SEPARATOR.length());
    }
    return content.trimmed();
}

struct ParsedTreeNode {
    int level = 0;
    QString number;
    QString label;
    QString line;
    QString treePath;
    bool isFolder = false;
    ParsedTreeNode *parent = nullptr;
    QVector<ParsedTreeNode *> children;
};

static ParsedTreeNode *parseTreeFileToNodes(const QString &treeFilePath,
                                            const QString &creatureDirPath)
{
    QFile file(treeFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Ошибка: не удалось открыть tree для разбора:" << treeFilePath;
        return nullptr;
    }

    ParsedTreeNode *top = new ParsedTreeNode();
    top->isFolder = true;
    top->treePath = creatureDirPath;

    QVector<ParsedTreeNode *> stack;

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    while (!stream.atEnd()) {
        const QString rawLine = stream.readLine();
        if (rawLine.trimmed().isEmpty()) {
            continue;
        }

        int spaces = 0;
        int tabs = 0;
        while (spaces < rawLine.size()
               && (rawLine.at(spaces) == QLatin1Char(' ')
                   || rawLine.at(spaces) == QLatin1Char('\t'))) {
            if (rawLine.at(spaces) == QLatin1Char(' ')) {
                ++spaces;
            } else {
                ++tabs;
            }
        }
        const int level = spaces / C_XML_INDENT_SPACES + tabs;

        ParsedTreeNode *node = new ParsedTreeNode();
        node->level = level;
        node->line  = rawLine.mid(spaces + tabs);

        QString body = node->line;
        bool isTagLine = false;

        if (body.startsWith(QLatin1Char('<')) && body.endsWith(QLatin1Char('>'))) {
            isTagLine = true;
            if (body.startsWith(QLatin1String("</"))) {
                body = body.mid(2, body.length() - 3);
            } else {
                body = body.mid(1, body.length() - 2);
            }
        }
        body = body.trimmed();

        const QString pathText = isTagLine ? body : fileRefFromTreeLine(node->line);

        const int separatorPos = body.indexOf(C_TREE_NAME_SEPARATOR);
        if (separatorPos == C_OBJECT_RECORD_ID_DIGITS) {
            bool isNumber = true;
            for (int i = 0; i < C_OBJECT_RECORD_ID_DIGITS; ++i) {
                if (!body.at(i).isDigit()) {
                    isNumber = false;
                    break;
                }
            }
            if (isNumber) {
                node->number = body.left(C_OBJECT_RECORD_ID_DIGITS);
                node->label  = body.mid(C_OBJECT_RECORD_ID_DIGITS + C_TREE_NAME_SEPARATOR.length());
            }
        }
        if (node->label.isEmpty()) {
            node->label = body;
        }

        while (!stack.isEmpty() && stack.back()->level >= node->level) {
            stack.pop_back();
        }
        node->parent = stack.isEmpty() ? top : stack.back();
        node->treePath = QDir::cleanPath(node->parent->treePath
                                         + QLatin1Char('/') + pathText);
        node->parent->children.append(node);
        stack.append(node);
    }
    file.close();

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

static QString labelSegmentTagFinal(const QString &segment)
{
    const int eqPos = segment.indexOf(QLatin1Char('='));
    const QString candidate = eqPos < 0 ? segment : segment.left(eqPos);
    return isFinalFolderTag(candidate) ? candidate : QString();
}

static bool tagEqualsFinal(const QString &tag, const QString &name)
{
    return !tag.isEmpty() && tag.compare(name, Qt::CaseInsensitive) == 0;
}

static QString lastSegmentTag(const QString &label)
{
    const QStringList segments = label.split(C_TREE_NAME_SEPARATOR);
    for (int i = segments.size() - 1; i >= 0; --i) {
        const QString tag = labelSegmentTagFinal(segments.at(i));
        if (!tag.isEmpty()) {
            return tag;
        }
    }
    return QString();
}

struct ModelGroupEntry {
    QString content;
    QString treePath;
    QString materialKey;
};

struct ModelGroup {
    QVector<ModelGroupEntry> textures;
    QVector<ModelGroupEntry> skeletons;
    QVector<ModelGroupEntry> geometries;
    QVector<ModelGroupEntry> animations;
    QVector<ModelGroupEntry> sounds;

    bool isEmpty() const
    {
        return textures.isEmpty() && skeletons.isEmpty()
        && geometries.isEmpty() && animations.isEmpty()
        && sounds.isEmpty();
    }
};

static bool isTextureFileRef(const QString &fileRef)
{
    return fileRef.endsWith(C_EXT_DDS, Qt::CaseInsensitive)
           || fileRef.endsWith(C_EXT_TGA, Qt::CaseInsensitive)
           || fileRef.endsWith(QStringLiteral(".tga.dds"), Qt::CaseInsensitive);
}

static bool isAnimationFileRef(const QString &fileRef)
{
    return fileRef.endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive)
           || fileRef.endsWith(C_EXT_SMD, Qt::CaseInsensitive);
}

static bool isSkeletonFileRef(const QString &fileRef)
{
    return fileRef.endsWith(QStringLiteral(".Skeletons"), Qt::CaseInsensitive)
           || fileRef.endsWith(C_EXT_GR2, Qt::CaseInsensitive);
}

static bool isGeometryFileRef(const QString &fileRef)
{
    return fileRef.endsWith(QStringLiteral(".Geometries"), Qt::CaseInsensitive);
}

// Текстуры-зеркала (например, Archer_Miror.tga.dds) нужны только на этапе data-blend.
// На финальном этапе в blend они не собираются: их места занимают остальные
// текстуры группы по порядку — нумерация TEXTURE_00N идёт заново, без пропусков.
static bool isMirrorTextureFileRef(const QString &fileRef)
{
    const QString upper = fileRef.toUpper();
    return upper.contains(QStringLiteral("_MIROR"))
           || upper.contains(QStringLiteral("_MIRROR"));
}

static void collectTextureFolderLeaves(const ParsedTreeNode *folder,
                                       const QString &materialKey,
                                       ModelGroup &group)
{
    for (const ParsedTreeNode *child : folder->children) {
        if (child->isFolder) {
            const QString tag = lastSegmentTag(child->label);
            if (tagEqualsFinal(tag, C_TAG_TEXTURE) || tagEqualsFinal(tag, C_TAG_TEXTURES)) {
                collectTextureFolderLeaves(child, materialKey, group);
            }
            continue;
        }
        const QString fileRef = fileRefFromTreeLine(child->line);
        if (fileRef.isEmpty() || !isTextureFileRef(fileRef)) {
            continue;
        }
        if (isMirrorTextureFileRef(fileRef)) {
            qCritical() << "Финал: текстура-зеркало пропущена:" << fileRef;
            continue;
        }
        group.textures.append({child->line, child->treePath, materialKey});
    }
}

static void collectBoneFolderLeaves(const ParsedTreeNode *folder,
                                    bool geometry,
                                    ModelGroup &group)
{
    for (const ParsedTreeNode *child : folder->children) {
        if (child->isFolder) {
            const QString tag = lastSegmentTag(child->label);
            if (geometry && tagEqualsFinal(tag, C_TAG_GEOMETRY)) {
                collectBoneFolderLeaves(child, geometry, group);
            } else if (!geometry && tagEqualsFinal(tag, C_TAG_SKELETON)) {
                collectBoneFolderLeaves(child, geometry, group);
            }
            continue;
        }
        const QString fileRef = fileRefFromTreeLine(child->line);
        if (fileRef.isEmpty()) {
            continue;
        }
        if (fileRef.endsWith(QStringLiteral(".AIGeometries"), Qt::CaseInsensitive)
            || tagEqualsFinal(lastSegmentTag(child->line), C_TAG_AI_GEOMETRY)) {
            continue;
        }
        if (geometry) {
            group.geometries.append({child->line, child->treePath, {}});
        } else {
            group.skeletons.append({child->line, child->treePath, {}});
        }
    }
}

static void classifyModelChildren(const ParsedTreeNode *modelFolder, ModelGroup &group)
{
    for (const ParsedTreeNode *child : modelFolder->children) {
        if (!child->isFolder) {
            const QString fileRef = fileRefFromTreeLine(child->line);
            if (fileRef.isEmpty()) {
                continue;
            }
            if (fileRef.endsWith(QStringLiteral(".AIGeometries"), Qt::CaseInsensitive)) {
                continue;
            }
            if (isGeometryFileRef(fileRef)) {
                group.geometries.append({child->line, child->treePath, {}});
            } else if (isSkeletonFileRef(fileRef)) {
                group.skeletons.append({child->line, child->treePath, {}});
            } else if (isTextureFileRef(fileRef)) {
                if (isMirrorTextureFileRef(fileRef)) {
                    qCritical() << "Финал: текстура-зеркало пропущена:" << fileRef;
                } else {
                    group.textures.append({child->line, child->treePath, child->line});
                }
            } else if (isAnimationFileRef(fileRef)) {
                group.animations.append({child->line, child->treePath, {}});
            } else if (fileRef.endsWith(C_EXT_WAV, Qt::CaseInsensitive)) {
                group.sounds.append({child->line, child->treePath, {}});
            } else {
                qCritical() << "Модели: лист без известного расширения пропущен:" << fileRef;
            }
            continue;
        }

        const QString childTag = lastSegmentTag(child->label);

        if (tagEqualsFinal(childTag, C_TAG_MATERIAL)) {

            collectTextureFolderLeaves(child, child->label, group);
        } else if (tagEqualsFinal(childTag, C_TAG_TEXTURE)
                   || tagEqualsFinal(childTag, C_TAG_TEXTURES)) {
            collectTextureFolderLeaves(child, child->label, group);
        } else if (tagEqualsFinal(childTag, C_TAG_SKELETON)) {
            collectBoneFolderLeaves(child, false, group);
        } else if (tagEqualsFinal(childTag, C_TAG_GEOMETRY)) {
            collectBoneFolderLeaves(child, true, group);
        }
    }
}

static void collectAnimSetAnimations(const ParsedTreeNode *animSetFolder, ModelGroup &group)
{
    for (const ParsedTreeNode *entry : animSetFolder->children) {
        if (!entry->isFolder) {

            const QString leafRef = fileRefFromTreeLine(entry->line);
            if (leafRef.endsWith(C_EXT_WAV, Qt::CaseInsensitive)) {
                group.sounds.append({entry->line, entry->treePath, {}});
            }
            continue;
        }
        if (!tagEqualsFinal(lastSegmentTag(entry->label), C_TAG_BASIC_SKEL_ANIM)) {
            continue;
        }
        for (const ParsedTreeNode *leaf : entry->children) {
            if (leaf->isFolder) {
                continue;
            }
            const QString fileRef = fileRefFromTreeLine(leaf->line);
            if (isAnimationFileRef(fileRef)) {
                group.animations.append({leaf->line, leaf->treePath, {}});
            } else if (fileRef.endsWith(C_EXT_WAV, Qt::CaseInsensitive)) {
                group.sounds.append({leaf->line, leaf->treePath, {}});
            }
        }
    }
}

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
            if (tagEqualsFinal(lastSegmentTag(sibling->label), C_TAG_ANIMSET)) {
                collectAnimSetAnimations(sibling, group);
            }
        }
    }
    return group;
}

static ModelGroup buildGroupFromModelInstance(const ParsedTreeNode *instanceFolder)
{
    ModelGroup group;
    for (const ParsedTreeNode *child : instanceFolder->children) {
        if (child->isFolder) {
            if (tagEqualsFinal(lastSegmentTag(child->label), C_TAG_MODEL)) {
                classifyModelChildren(child, group);
            }
        } else {
            const QString fileRef = fileRefFromTreeLine(child->line);
            if (isAnimationFileRef(fileRef)) {
                group.animations.append({child->line, child->treePath, {}});
            } else if (fileRef.endsWith(C_EXT_WAV, Qt::CaseInsensitive)) {
                group.sounds.append({child->line, child->treePath, {}});
            }
        }
    }
    return group;
}

static void collectAllCreatureAnimations(const ParsedTreeNode *node,
                                         QVector<ModelGroupEntry> &outEntries)
{
    for (const ParsedTreeNode *child : node->children) {
        if (child->isFolder) {
            collectAllCreatureAnimations(child, outEntries);
            continue;
        }
        const QString fileRef = fileRefFromTreeLine(child->line);
        if (!fileRef.isEmpty() && isAnimationFileRef(fileRef)) {
            outEntries.append({child->line, child->treePath, {}});
        }
    }
}

static void dedupeAnimationEntries(QVector<ModelGroupEntry> &entries)
{
    QVector<ModelGroupEntry> unique;
    unique.reserve(entries.size());
    QSet<QString> seen;
    for (const ModelGroupEntry &entry : entries) {
        if (seen.contains(entry.content)) {
            continue;
        }
        seen.insert(entry.content);
        unique.append(entry);
    }
    entries = unique;
}

static void collectModelGroups(const ParsedTreeNode *node, QVector<ModelGroup> &outGroups)
{
    QVector<ModelGroupEntry> creatureAnimations;
    collectAllCreatureAnimations(node, creatureAnimations);
    dedupeAnimationEntries(creatureAnimations);

    for (const ParsedTreeNode *child : node->children) {
        if (!child->isFolder) {
            continue;
        }

        const QString tag = lastSegmentTag(child->label);
        const QString parentTag =
            child->parent != nullptr ? lastSegmentTag(child->parent->label) : QString();

        ModelGroup group;
        if (tagEqualsFinal(tag, C_TAG_MODEL) && !tagEqualsFinal(parentTag, C_TAG_MODEL_INSTANCE)) {
            group = buildGroupFromModel(child);
        } else if (tagEqualsFinal(tag, C_TAG_MODEL_INSTANCE)) {
            group = buildGroupFromModelInstance(child);
        }

        if (!group.isEmpty()) {
            if (group.animations.isEmpty()) {
                if (!creatureAnimations.isEmpty()) {
                    qCritical() << "Модели: в группе нет своих анимаций, добавлены все анимации существа ("
                                << creatureAnimations.size() << ")";
                }
                group.animations = creatureAnimations;
            }
            outGroups.append(group);
        }

        collectModelGroups(child, outGroups);
    }
}

struct ModelGroupFile {
    QString fileName;
    QString sourcePath;
    QString type;
};

static void appendGroupFiles(const ModelGroup &group, QVector<ModelGroupFile> &outFiles)
{
    const auto appendEntries = [&outFiles](const QVector<ModelGroupEntry> &entries,
                                           const QString &basePrefix,
                                           const QString &type) {
        if (entries.isEmpty()) {
            return;
        }
        const bool numbered = entries.size() > 1;
        int index = 1;
        for (const ModelGroupEntry &entry : entries) {
            QString prefix = basePrefix;
            if (numbered) {
                prefix += QLatin1Char('_')
                          + QStringLiteral("%1").arg(index, C_OBJECT_RECORD_ID_DIGITS,
                                                     10, QLatin1Char('0'));
            }

            QString content = entry.content;
            const int xpointerPos = content.indexOf(C_XPOINTER_MARK);
            if (xpointerPos >= 0) {
                content = content.left(xpointerPos).trimmed();
            }
            if (type == QStringLiteral("animation")) {

                if (content.endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive)) {
                    content.chop(QStringLiteral(".animations").length());
                    content += C_EXT_SMD;
                }
            }
            outFiles.append(ModelGroupFile{prefix + C_GROUP_SEPARATOR + content,
                                           entry.treePath, type});
            ++index;
        }
    };

    appendEntries(group.textures,    C_GROUP_PREFIX_TEXTURE,    QStringLiteral("texture"));
    appendEntries(group.skeletons,   C_GROUP_PREFIX_SKELETON,   QStringLiteral("skeleton"));
    appendEntries(group.geometries,  C_GROUP_PREFIX_GEOMETRY,   QStringLiteral("geometry"));
    appendEntries(group.animations,  C_GROUP_PREFIX_ANIMATION,  QStringLiteral("animation"));
}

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
        QStringLiteral(".Geometries"), QStringLiteral(".Skeletons"),
        QStringLiteral(".animations"), C_EXT_GR2, C_EXT_SMD, C_EXT_DDS,
        C_EXT_TGA, QStringLiteral(".tga.dds"), C_EXT_WAV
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

static QString resolveAnimationSmdPath(const ModelGroupFile &file,
                                       const QHash<QString, QString> &creatureFileIndex)
{
    const QFileInfo sourceInfo(file.sourcePath);
    if (sourceInfo.exists()
        && sourceInfo.fileName().endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive)) {
        const QString smdPath = sourceInfo.absolutePath() + QLatin1Char('/')
                                + sourceInfo.completeBaseName() + C_EXT_SMD;
        if (QFileInfo::exists(smdPath)) {
            return smdPath;
        }
    }
    if (!file.sourcePath.isEmpty() && file.sourcePath.endsWith(C_EXT_SMD, Qt::CaseInsensitive)
        && QFileInfo::exists(file.sourcePath)) {
        return file.sourcePath;
    }

    const int plusPos = file.fileName.lastIndexOf(C_TREE_NAME_SEPARATOR);
    const QString resourceName =
        plusPos < 0 ? file.fileName : file.fileName.mid(plusPos + 1);
    QString resource = resourceName;
    if (resource.endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive)) {
        resource.chop(QStringLiteral(".animations").length());
        resource += C_EXT_SMD;
    }
    return findResourceInCreatureDir(resource, creatureFileIndex);
}

static QString textureCopyPrefix(const QVector<ModelGroupEntry> &textures, int textureIndex)
{
    QString prefix = C_GROUP_PREFIX_TEXTURE;
    if (textures.size() > 1) {
        prefix += QLatin1Char('_')
                  + QStringLiteral("%1").arg(textureIndex + 1, C_OBJECT_RECORD_ID_DIGITS,
                                             10, QLatin1Char('0'));
    }
    return prefix;
}

static QString firstGroupResourceName(const QVector<ModelGroupEntry> &entries)
{
    for (const ModelGroupEntry &entry : entries) {
        if (!entry.content.trimmed().isEmpty()) {
            return entry.content;
        }
    }
    return QString();
}

// Короткое имя модели по её ресурсу: у Obsidian_Golem_Death+GUID.Geometries
// остаётся Obsidian_Golem_Death — используется в имени персонального .blend.
static QString sanitizedModelBlendSuffix(const QString &resourceName)
{
    QString resource = resourceName;
    const int xpointerPos = resource.indexOf(C_XPOINTER_MARK);
    if (xpointerPos >= 0) {
        resource = resource.left(xpointerPos).trimmed();
    }
    resource = QFileInfo(resource).completeBaseName();

    static const QRegularExpression guidTailRe(
        QStringLiteral("\\+[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}$"),
        QRegularExpression::CaseInsensitiveOption);
    resource.remove(guidTailRe);

    QString sanitized;
    for (const QChar &character : resource) {
        const char latin = character.toLatin1();
        if (character.isLetterOrNumber() || latin == '_' || latin == '-') {
            sanitized.append(character);
        } else {
            sanitized.append(QLatin1Char('_'));
        }
    }
    return sanitized;
}

static QHash<QString, QString> exportCreatureModelGroups(const QString &creatureDirPath,
                                      const QVector<ModelGroup> &allGroups)
{
    QHash<QString, QString> blendSuffixByModelDir;
    QVector<ModelGroup> filledGroups;
    filledGroups.reserve(allGroups.size());
    for (const ModelGroup &group : allGroups) {
        if (!group.isEmpty()) {
            filledGroups.append(group);
        }
    }

    if (filledGroups.isEmpty()) {
        qCritical() << "Модели: группы не найдены для"
                    << QFileInfo(creatureDirPath).fileName();
        return blendSuffixByModelDir;
    }

    const QHash<QString, QString> creatureFileIndex = buildCreatureFileIndex(creatureDirPath);

    int modelNumber = 1;
    for (const ModelGroup &group : filledGroups) {

        const QString modelDirPath = creatureDirPath + QLatin1Char('/')
                                     + C_MODEL_FILE_PREFIX
                                     + QStringLiteral("%1").arg(modelNumber,
                                                                C_OBJECT_RECORD_ID_DIGITS,
                                                                10, QLatin1Char('0'));
        // Имя модели для персонального .blend: по скелету группы, иначе по геометрии.
        const QString modelDirName = QFileInfo(modelDirPath).fileName();
        {
            const QString blendSuffix =
                sanitizedModelBlendSuffix(firstGroupResourceName(group.skeletons));
            if (!blendSuffix.isEmpty()) {
                blendSuffixByModelDir.insert(modelDirName, blendSuffix);
            } else {
                const QString geometrySuffix =
                    sanitizedModelBlendSuffix(firstGroupResourceName(group.geometries));
                if (!geometrySuffix.isEmpty()) {
                    blendSuffixByModelDir.insert(modelDirName, geometrySuffix);
                }
            }
        }

        QDir(modelDirPath).removeRecursively();
        if (!QDir().mkpath(modelDirPath)) {
            qCritical() << "Ошибка: не удалось создать каталог:" << modelDirPath;
            ++modelNumber;
            continue;
        }

        QVector<ModelGroupFile> files;
        appendGroupFiles(group, files);

        if (files.isEmpty()) {
            qCritical() << "Ошибка: в группе" << modelDirPath << "нет записей";
            ++modelNumber;
            continue;
        }

        {
            QVector<QString> materialKeys;
            QVector<QString> materialPrefixes;
            for (int textureIndex = 0; textureIndex < group.textures.size(); ++textureIndex) {
                const QString materialKey = group.textures.at(textureIndex).materialKey;
                if (materialKey.isEmpty()) {
                    continue;
                }
                if (!materialKeys.contains(materialKey)) {
                    materialKeys.append(materialKey);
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
            QString sourcePath;
            if (file.type == QStringLiteral("animation")) {
                sourcePath = resolveAnimationSmdPath(file, creatureFileIndex);
            } else {
                sourcePath = resolveModelResourceFile(file, creatureFileIndex);
            }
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

    qCritical() << "Модели:" << filledGroups.size()
                << "для" << QFileInfo(creatureDirPath).fileName();

    return blendSuffixByModelDir;
}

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
        outFrames.append(currentFrame);
    }
}

struct SmdNodesInfo
{
    QVector<QString> names;             // имя кости по индексу из секции nodes
    QHash<QString, int> indexByName;    // имя кости -> её индекс в файле
    bool valid = false;
};

static bool parseSmdNodesBlock(const QByteArray &block, SmdNodesInfo &out)
{
    const QList<QByteArray> lines = block.split('\n');
    bool inNodes = false;
    int maxIndex = -1;
    QHash<int, QString> nameById;
    for (const QByteArray &rawLine : lines) {
        const QByteArray trimmed = rawLine.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        if (trimmed == "nodes") {
            inNodes = true;
            continue;
        }
        if (trimmed == "end") {
            break;
        }
        if (!inNodes) {
            continue;
        }
        int pos = 0;
        while (pos < trimmed.size() && trimmed.at(pos) != ' ' && trimmed.at(pos) != '\t') {
            ++pos;
        }
        if (pos == 0) {
            continue;
        }
        bool indexOk = false;
        const int boneIndex = trimmed.left(pos).toInt(&indexOk);
        if (!indexOk || boneIndex < 0) {
            continue;
        }
        const int nameStart = trimmed.indexOf('"', pos);
        const int nameEnd = trimmed.lastIndexOf('"');
        if (nameStart < 0 || nameEnd <= nameStart) {
            continue;
        }
        const QString boneName = QString::fromUtf8(trimmed.mid(nameStart + 1, nameEnd - nameStart - 1));
        if (boneName.isEmpty()) {
            continue;
        }
        if (!nameById.contains(boneIndex)) {
            nameById.insert(boneIndex, boneName);
        }
        if (boneIndex > maxIndex) {
            maxIndex = boneIndex;
        }
    }
    if (maxIndex < 0) {
        return false;
    }
    out.names.resize(maxIndex + 1);
    for (int i = 0; i < out.names.size(); ++i) {
        out.names[i] = nameById.value(i, QString());
    }
    for (int i = 0; i < out.names.size(); ++i) {
        const QString &boneName = out.names.at(i);
        if (!boneName.isEmpty() && !out.indexByName.contains(boneName)) {
            out.indexByName.insert(boneName, i);
        }
    }
    out.valid = true;
    return true;
}

// Перепривязка одного кадра: индексы костей источника переводятся в индексы базового списка по именам
static void rewriteSmdFrameBones(const QByteArrayList &frameLines,
                                 const SmdNodesInfo &sourceNodes,
                                 const SmdNodesInfo &targetNodes,
                                 const QString &sourceLabel,
                                 QByteArrayList &outLines,
                                 QSet<int> &warnedBones)
{
    QVector<QPair<int, QByteArray>> mappedLines;
    for (const QByteArray &rawLine : frameLines) {
        const QByteArray trimmed = rawLine.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        int pos = 0;
        while (pos < trimmed.size() && trimmed.at(pos) != ' ' && trimmed.at(pos) != '\t') {
            ++pos;
        }
        if (pos == 0) {
            outLines.append(rawLine);
            continue;
        }
        bool indexOk = false;
        const int sourceIndex = trimmed.left(pos).toInt(&indexOk);
        if (!indexOk) {
            outLines.append(rawLine);
            continue;
        }
        const QString boneName = (sourceIndex >= 0 && sourceIndex < sourceNodes.names.size())
                                     ? sourceNodes.names.at(sourceIndex)
                                     : QString();
        int targetIndex = -1;
        if (!boneName.isEmpty()) {
            targetIndex = targetNodes.indexByName.value(boneName, -1);
        }
        if (targetIndex < 0) {
            if (!warnedBones.contains(sourceIndex)) {
                warnedBones.insert(sourceIndex);
                qCritical() << "Сшивка анимаций: кость" << sourceIndex
                            << (boneName.isEmpty() ? QStringLiteral("(имя неизвестно)")
                                                   : QStringLiteral("(%1)").arg(boneName))
                            << "из" << sourceLabel
                            << "отсутствует в базовом списке узлов — её кадры пропущены";
            }
            continue;
        }
        mappedLines.append(qMakePair(targetIndex,
                                     QByteArray::number(targetIndex) + trimmed.mid(pos)
                                         + QByteArrayLiteral("\n")));
    }
    std::sort(mappedLines.begin(), mappedLines.end(),
              [](const QPair<int, QByteArray> &left, const QPair<int, QByteArray> &right) {
                  return left.first < right.first;
              });
    for (const QPair<int, QByteArray> &entry : mappedLines) {
        outLines.append(entry.second);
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

    SmdNodesInfo baseNodes;
    if (!parseSmdNodesBlock(nodesBlock, baseNodes)) {
        qCritical() << "Сшивка анимаций: не удалось разобрать узлы базового файла"
                    << inputFilePaths.first() << "— перепривязка костей недоступна";
    }

    struct SmdAnimationSource
    {
        QString filePath;
        QVector<QByteArrayList> frames;
        SmdNodesInfo nodes;
        bool remap = false;
    };

    QVector<SmdAnimationSource> sources;
    sources.reserve(inputFilePaths.size());
    for (const QString &filePath : inputFilePaths) {
        SmdAnimationSource source;
        source.filePath = filePath;
        readSmdSkeletonFrames(filePath, source.frames);
        if (source.frames.isEmpty()) {
            continue;
        }
        if (baseNodes.valid) {
            QByteArray fileNodesBlock;
            SmdNodesInfo fileNodes;
            if (readSmdNodesSection(filePath, fileNodesBlock)
                && parseSmdNodesBlock(fileNodesBlock, fileNodes)
                && fileNodes.valid
                && fileNodes.names != baseNodes.names) {
                source.nodes = fileNodes;
                source.remap = true;
                qCritical() << "Сшивка анимаций: список узлов" << QFileInfo(filePath).fileName()
                            << "отличается от базового — кости перепривязаны по именам";
            }
        }
        sources.append(source);
    }

    QVector<QByteArrayList> allFrames;
    for (const SmdAnimationSource &source : sources) {
        if (!source.remap) {
            for (const QByteArrayList &frameLines : source.frames) {
                allFrames.append(frameLines);
            }
            continue;
        }
        // кости базового списка, которых нет в узлах этого файла
        QStringList missingNames;
        for (auto it = baseNodes.indexByName.constBegin(); it != baseNodes.indexByName.constEnd(); ++it) {
            if (!source.nodes.indexByName.contains(it.key())) {
                missingNames.append(it.key());
            }
        }
        if (!missingNames.isEmpty()) {
            qCritical() << "Сшивка анимаций:" << QFileInfo(source.filePath).fileName()
                        << "| костей нет в узлах файла:" << missingNames.join(QStringLiteral(", "))
                        << "— эти кости останутся в привязочной позе";
        }
        QSet<int> warnedBones;
        const QString sourceLabel = QFileInfo(source.filePath).fileName();
        for (const QByteArrayList &frameLines : source.frames) {
            QByteArrayList rewrittenLines;
            rewriteSmdFrameBones(frameLines, source.nodes, baseNodes,
                                 sourceLabel, rewrittenLines, warnedBones);
            allFrames.append(rewrittenLines);
        }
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

static void mergeAnimationsInModelDir(const QString &modelDirPath)
{
    QDir modelDir(modelDirPath);
    const QStringList candidates =
        modelDir.entryList(QStringList() << C_GROUP_PREFIX_ANIMATION + QStringLiteral("*") + C_EXT_SMD,
                           QDir::Files, QDir::Name);

    QStringList animationFilePaths;
    for (const QString &fileName : candidates) {

        if (fileName.compare(C_FILE_ANIMATION_MERGED, Qt::CaseInsensitive) == 0) {
            continue;
        }
        animationFilePaths.append(modelDir.filePath(fileName));
    }

    if (animationFilePaths.isEmpty()) {
        return;
    }

    {
        int frameOffset = 0;
        QString mapContent;
        for (const QString &path : animationFilePaths) {
            QVector<QByteArrayList> frames;
            readSmdSkeletonFrames(path, frames);
            mapContent += QFileInfo(path).fileName()
                          + QStringLiteral(" %1 %2").arg(frameOffset)
                                                     .arg(frames.size())
                          + QLatin1Char('\n');
            frameOffset += static_cast<int>(frames.size());
        }
        QFile mapFile(modelDir.filePath(C_FILE_ANIM_FRAMES));
        if (mapFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            mapFile.write(mapContent.toUtf8());
            mapFile.close();
        }
    }

    const QString mergedFilePath = modelDir.filePath(C_FILE_ANIMATION_MERGED);
    if (!mergeSmdAnimationFiles(animationFilePaths, mergedFilePath)) {
        return;
    }

    for (const QString &filePath : animationFilePaths) {
        QFile::remove(filePath);
    }
}

static void copySoundsInCreatureFinalDir(const QString &creatureDirPath,
                                         const QVector<ModelGroup> &allGroups)
{
    QVector<ModelGroup> filledGroups;
    filledGroups.reserve(allGroups.size());
    for (const ModelGroup &group : allGroups) {
        if (!group.isEmpty()) {
            filledGroups.append(group);
        }
    }
    if (filledGroups.isEmpty()) {
        return;
    }

    const QHash<QString, QString> creatureFileIndex = buildCreatureFileIndex(creatureDirPath);

    QDir creatureDir(creatureDirPath);
    const QStringList modelDirNames = creatureDir.entryList(
        QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"), QDir::Dirs, QDir::Name);

    int soundsTotal = 0;
    int soundFailures = 0;

    for (int g = 0; g < filledGroups.size() && g < modelDirNames.size(); ++g) {
        const ModelGroup &group = filledGroups.at(g);

        const QString modelDirPath = creatureDir.filePath(modelDirNames.at(g));

        const bool numberedAnims = group.animations.size() > 1;
        QVector<std::pair<QString, QString>> animNameByDir;
        animNameByDir.reserve(group.animations.size());
        for (int a = 0; a < group.animations.size(); ++a) {
            const ModelGroupEntry &entry = group.animations.at(a);
            QString content = entry.content;
            const int xpointerPos = content.indexOf(C_XPOINTER_MARK);
            if (xpointerPos >= 0) {
                content = content.left(xpointerPos).trimmed();
            }
            if (content.endsWith(QStringLiteral(".animations"), Qt::CaseInsensitive)) {
                content.chop(QStringLiteral(".animations").length());
                content += C_EXT_SMD;
            }
            QString prefix = C_GROUP_PREFIX_ANIMATION;
            if (numberedAnims) {
                prefix += QLatin1Char('_')
                          + QStringLiteral("%1").arg(a + 1, C_OBJECT_RECORD_ID_DIGITS,
                                                     10, QLatin1Char('0'));
            }
            animNameByDir.append({QFileInfo(entry.treePath).absolutePath(),
                                  prefix + C_GROUP_SEPARATOR + content});
        }

        QString mapContent;
        QSet<QString> seenSoundPaths;
        int soundIndex = 0;
        for (const ModelGroupEntry &snd : group.sounds) {

            ModelGroupFile soundFile;
            soundFile.fileName = C_GROUP_PREFIX_SOUND + C_GROUP_SEPARATOR + snd.content;
            soundFile.sourcePath = snd.treePath;
            soundFile.type = QStringLiteral("sound");
            const QString sourcePath = resolveModelResourceFile(soundFile, creatureFileIndex);
            if (sourcePath.isEmpty() || !QFileInfo::exists(sourcePath)) {
                qCritical() << "Звуки: файл не найден для записи" << snd.content
                            << "(существо:" << creatureDirPath << ")";
                ++soundFailures;
                continue;
            }
            const QString canonicalPath = QFileInfo(sourcePath).canonicalFilePath();
            if (seenSoundPaths.contains(canonicalPath)) {
                continue;
            }
            seenSoundPaths.insert(canonicalPath);

            const QString sndDir = QFileInfo(snd.treePath).absolutePath();
            QString animName;
            for (const auto &pair : animNameByDir) {
                if (pair.first == sndDir) {
                    animName = pair.second;
                    break;
                }
            }
            if (animName.isEmpty() && !animNameByDir.isEmpty()) {
                animName = animNameByDir.front().second;
            }

            ++soundIndex;
            ++soundsTotal;
            const QString soundName = QStringLiteral("SOUND_%1_%2.wav")
                                          .arg(soundIndex, 3, 10, QLatin1Char('0'))
                                          .arg(QFileInfo(sourcePath).completeBaseName());

            const QString destPath = modelDirPath + QLatin1Char('/') + soundName;
            QFile::remove(destPath);
            if (!QFile::copy(sourcePath, destPath)) {
                qCritical() << "Звуки: не удалось скопировать" << sourcePath
                            << "->" << destPath;
                ++soundFailures;
                continue;
            }

            mapContent += soundName + QLatin1Char('\t') + animName + QLatin1Char('\n');
        }

        {
            int soundsFromDisk = 0;
            int scannedAnimDirs = 0;
            QString firstAnimDirPath;
            for (int a = 0; a < group.animations.size(); ++a) {
                const QString animDirPath =
                    QFileInfo(group.animations.at(a).treePath).absolutePath();
                if (animDirPath.isEmpty() || !QDir(animDirPath).exists()) {
                    continue;
                }
                if (scannedAnimDirs == 0) {
                    firstAnimDirPath = animDirPath;
                }
                ++scannedAnimDirs;
                const QStringList wavFiles = QDir(animDirPath).entryList(
                    QStringList() << QStringLiteral("*.wav"),
                    QDir::Files, QDir::Name);
                for (const QString &wavName : wavFiles) {
                    const QString sourcePath =
                        QDir::cleanPath(animDirPath + QLatin1Char('/') + wavName);
                    const QString canonicalPath =
                        QFileInfo(sourcePath).canonicalFilePath();
                    if (seenSoundPaths.contains(canonicalPath)) {
                        continue;
                    }
                    seenSoundPaths.insert(canonicalPath);

                    const QString animName = animNameByDir.at(a).second;

                    ++soundIndex;
                    ++soundsTotal;
                    ++soundsFromDisk;
                    const QString soundName = QStringLiteral("SOUND_%1_%2.wav")
                                                  .arg(soundIndex, 3, 10, QLatin1Char('0'))
                                                  .arg(QFileInfo(sourcePath).completeBaseName());
                    const QString destPath = modelDirPath + QLatin1Char('/') + soundName;
                    QFile::remove(destPath);
                    if (!QFile::copy(sourcePath, destPath)) {
                        qCritical() << "Звуки: не удалось скопировать" << sourcePath
                                    << "->" << destPath;
                        ++soundFailures;
                        --soundIndex;
                        --soundsTotal;
                        --soundsFromDisk;
                        continue;
                    }

                    mapContent += soundName + QLatin1Char('\t') + animName + QLatin1Char('\n');
                }
            }

            qCritical() << "Звуки (диск):" << modelDirNames.at(g)
                        << "| папок анимаций:" << scannedAnimDirs
                        << "| wav найдено:" << soundsFromDisk;
            if (soundsFromDisk == 0 && scannedAnimDirs > 0) {
                qCritical() << "Звуки (диск): wav не найдены, пример папки:"
                            << firstAnimDirPath;
            }
        }

        if (!mapContent.isEmpty()) {
            QFile mapFile(modelDirPath + QLatin1Char('/') + C_FILE_SOUND_MAP);
            if (mapFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                mapFile.write(mapContent.toUtf8());
                mapFile.close();
            }
            qCritical() << "Звуки:" << modelDirNames.at(g)
                        << "— скопировано звуковых файлов:" << soundIndex;
        }
    }

    if (soundsTotal == 0 && soundFailures == 0) {
        qCritical() << "Звуки: у существа нет звуковых записей:"
                    << QFileInfo(creatureDirPath).fileName();
    } else if (soundsTotal > 0) {
        qCritical() << "Звуки: всего скопировано:" << soundsTotal
                    << "| ошибок:" << soundFailures;
    }
}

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

static QString cleanedExportFileName(const QString &fileName)
{
    const int separatorIndex = fileName.indexOf(C_GROUP_SEPARATOR);
    if (separatorIndex < 0) {
        return QString();
    }

    const QString base = fileName.left(separatorIndex);
    const QString suffix = QFileInfo(fileName).suffix();

    if (QStringLiteral(".") + suffix == C_EXT_SMD) {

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

static void renameExportedFilesInModelDir(const QString &modelDirPath)
{
    QDir modelDir(modelDirPath);
    const QStringList fileNames = modelDir.entryList(QDir::Files, QDir::Name);

    for (const QString &fileName : fileNames) {
        if (fileName.compare(C_FILE_SOUND_MAP, Qt::CaseInsensitive) == 0
            || fileName.compare(C_FILE_ANIM_FRAMES, Qt::CaseInsensitive) == 0
            || (fileName.startsWith(C_GROUP_PREFIX_SOUND, Qt::CaseInsensitive)
                && fileName.endsWith(C_EXT_WAV, Qt::CaseInsensitive))) {
            continue;
        }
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
        if (!renameEntryWithRetry(oldPath, newPath)) {
            qCritical() << "Очистка имён: не удалось переименовать" << oldPath << "->" << newPath;
        }
    }
}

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
    memcpy(&value, p, sizeof(float));
    return value;
}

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

struct GeomArray {
    quint32 count = 0;
    QByteArray data;
};

static bool geomTakeArray(const QByteArray &payload, bool havePendingCount,
                          quint32 pendingCount, int itemSize, GeomArray &out)
{
    out.count = 0;
    out.data.clear();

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

    if (havePendingCount) {
        quint32 effective = pendingCount;
        if (effective > 0 && quint64(payload.size()) < quint64(effective) * quint64(itemSize)) {
            effective = (itemSize > 0) ? quint32(payload.size() / itemSize) : 0;
            qCritical() << "MODEL: счётчик массива не сходится с размером данных"
                        << "- использовано" << effective;
        }
        out.count = effective;
        out.data = payload;
        return true;
    }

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

struct GeomSkinBind {
    quint32 bone[4] = {0, 0, 0, 0};
    float weight[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    quint8 weightByte[4] = {0, 0, 0, 0};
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
    QVector<float> positions;
    QVector<float> positionNormals;
    quint32 positionCount = 0;
    QVector<GeomRenderVertex> renderVertices;
    QVector<GeomTriangle> triangles;
    QVector<GeomSkinBind> skin;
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
    QVector<QPair<int, QByteArray>> unknownArrays;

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
        case 2: {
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
        case 3: {
            if (!geomTakeArray(record.payload, havePendingCount, pendingCount, 20, array)) {
                qCritical() << "MODEL: не разобрать массив вершин группы";
                break;
            }
            havePendingCount = false;
            group.renderVertices.resize(int(array.count));
            for (quint32 i = 0; i < array.count; ++i) {
                const uchar *p = reinterpret_cast<const uchar *>(array.data.constData()) + int(i) * 20;
                GeomRenderVertex vertex;
                vertex.u = float(qint16(geomReadU16(p))) / 2048.0f;
                vertex.v = float(qint16(geomReadU16(p + 2))) / 2048.0f;
                vertex.nz = (float(p[8])  - 128.0f) / 127.0f;
                vertex.ny = (float(p[9])  - 128.0f) / 127.0f;
                vertex.nx = (float(p[10]) - 128.0f) / 127.0f;
                group.renderVertices[int(i)] = vertex;
            }
            haveVertices = true;
            break;
        }
        case 4: {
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
                if (weightSum <= 1e-4f) {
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
        case 5: {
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
        case 7: {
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
        default:
            unknownArrays.append(qMakePair(int(record.tag), record.payload));
            break;
        }
    }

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
            GeomMesh nested;
            if (geomParseMeshBlock(record.payload, nested)) {
                mesh.groups += nested.groups;
            }
        }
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
    }
    return !model.meshes.isEmpty();
}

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
        return QStringLiteral("0.0000000");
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

    float nx = vertex.nx;
    float ny = vertex.ny;
    float nz = vertex.nz;
    if (base + 2 < group.positionNormals.size()) {
        nx = group.positionNormals.at(base);
        ny = group.positionNormals.at(base + 1);
        nz = group.positionNormals.at(base + 2);
    }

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

    QString line = QStringLiteral("  %1 %2 %3 %4 %5 %6 %7 %8 %9")
                       .arg(parent)
                       .arg(geomNumber7(x), geomNumber7(y), geomNumber7(z),
                            geomNumber7(nx), geomNumber7(ny), geomNumber7(nz),
                            geomNumber7(u), geomNumber7(v));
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
        smd += trianglesBlock;
    }

    QFile outFile(outputFilePath);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCritical() << "MODEL: не удалось записать файл:" << outputFilePath;
        return false;
    }
    outFile.write(smd);
    outFile.close();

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

static bool geomConvertSkeletonGr2(const QString &skeletonPath, const QString &outSmdPath)
{
    const QString noesisExe = g_rootDir + QLatin1Char('/') + C_DIR_PROGRAMMS
                              + QLatin1Char('/') + C_DIR_NOESIS + QLatin1Char('/') + C_FILE_NOESIS;
    if (!QFileInfo::exists(noesisExe)) {
        qCritical() << "SKELETON: Noesis не найден:" << noesisExe;
        return false;
    }

    QString gr2Path = skeletonPath;
    QString gr2TempPath;
    if (skeletonPath.endsWith(QStringLiteral(".Skeletons"), Qt::CaseInsensitive)) {
        const QFileInfo skeletonInfo(skeletonPath);
        gr2TempPath = skeletonInfo.absolutePath() + QLatin1Char('/')
                      + skeletonInfo.completeBaseName() + QStringLiteral("_conv") + C_EXT_GR2;
        QFile::remove(gr2TempPath);
        if (!QFile::copy(skeletonPath, gr2TempPath)) {
            qCritical() << "SKELETON: не удалось скопировать во временный GR2:" << gr2TempPath;
            return false;
        }
        gr2Path = gr2TempPath;
    }

    const QDir dir = QFileInfo(skeletonPath).absoluteDir();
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
        if (!gr2TempPath.isEmpty()) {
            QFile::remove(gr2TempPath);
        }
        return false;
    }
    if (!gr2TempPath.isEmpty()) {
        QFile::remove(gr2TempPath);
    }
    return true;
}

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
            if (!ownOutputPattern.match(fileName).hasMatch()) {
                smdSourcePaths.append(modelDir.filePath(fileName));
            }
            continue;
        }
        binaryPaths.append(modelDir.filePath(fileName));
    }

    if (binaryPaths.isEmpty() && smdSourcePaths.isEmpty()) {
        return true;
    }

    const QStringList textureNames = modelDir.entryList(
        QStringList() << C_GROUP_PREFIX_TEXTURE + QStringLiteral("*"), QDir::Files, QDir::Name);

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
            if (!skelName.endsWith(C_EXT_GR2, Qt::CaseInsensitive)
                && !skelName.endsWith(QStringLiteral(".Skeletons"), Qt::CaseInsensitive)) {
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
            materialNames.append(materialNames.last());
        }
        if (materialCount != totalGroups) {
            qCritical() << "MODEL: материалов" << materialCount << "| групп" << totalGroups
                        << "— имена материалов взяты из" << C_FILE_MATERIAL_MAP;
        }
    }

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
            || fileName.startsWith(C_GROUP_PREFIX_TEXTURE, Qt::CaseInsensitive)
            || (fileName.startsWith(C_GROUP_PREFIX_SOUND, Qt::CaseInsensitive)
                && fileName.endsWith(C_EXT_WAV, Qt::CaseInsensitive))
            || fileName.compare(C_FILE_SOUND_MAP, Qt::CaseInsensitive) == 0
            || fileName.compare(C_FILE_ANIM_FRAMES, Qt::CaseInsensitive) == 0;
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

static int convertAnimationsInCreatureFolderFinal(const QString &creatureDirPath)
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

    int foundCount    = 0;
    int convertedCount = 0;
    int failedCount    = 0;

    QDirIterator animationsIterator(creatureDirPath,
                                    QStringList() << QStringLiteral("*") + QStringLiteral(".animations"),
                                    QDir::Files, QDirIterator::Subdirectories);

    while (animationsIterator.hasNext()) {
        const QString animationsFilePath = animationsIterator.next();
        ++foundCount;

        const QFileInfo animationsFileInfo(animationsFilePath);
        const QString smdFilePath = animationsFileInfo.absolutePath() + QLatin1Char('/')
                                    + animationsFileInfo.completeBaseName() + C_EXT_SMD;

        if (QFile::exists(smdFilePath)) {
            ++convertedCount;
            continue;
        }

        const QDir animationDir(animationsFileInfo.absolutePath());
        const QStringList staleSmdFiles =
            animationDir.entryList(QStringList() << C_FILTER_STALE_SMD, QDir::Files);
        for (const QString &staleSmdFileName : staleSmdFiles) {
            QFile::remove(animationDir.filePath(staleSmdFileName));
        }

        const QString tempGr2Path = animationsFileInfo.absolutePath() + QLatin1Char('/')
                                    + animationsFileInfo.completeBaseName() + QStringLiteral("_conv")
                                    + C_EXT_GR2;
        QFile::remove(tempGr2Path);
        if (!QFile::copy(animationsFilePath, tempGr2Path)) {
            qCritical() << "[ошибка] Не удалось скопировать в временный GR2:" << tempGr2Path;
            ++failedCount;
            continue;
        }

        qCritical() << "[конвертация]" << animationsFilePath;

        QProcess noesisProcess;
        noesisProcess.setProcessEnvironment(processEnvironment);
        noesisProcess.setProgram(noesisExecutablePath);
        noesisProcess.setArguments({C_ARG_NOESIS_CONVERT, tempGr2Path, smdFilePath});
        noesisProcess.start();

        if (!noesisProcess.waitForStarted(10000) || !noesisProcess.waitForFinished(-1)) {
            qCritical() << "[ошибка] Не удалось запустить Noesis для:" << animationsFilePath;
            QFile::remove(tempGr2Path);
            ++failedCount;
            continue;
        }

        const QString animSequenceSmdPath = animationDir.filePath(C_FILE_ANIM_SEQ);
        if (QFile::exists(animSequenceSmdPath)) {
            QFile::remove(smdFilePath);
            QFile::rename(animSequenceSmdPath, smdFilePath);
        }

        QFile::remove(tempGr2Path);

        if (QFile::exists(smdFilePath)) {
            ++convertedCount;
        } else {
            qCritical() << "[ошибка] Анимация не экспортирована:" << animationsFilePath;
            ++failedCount;
        }
    }

    qCritical() << "Конвертация анимаций | существо:" << QFileInfo(creatureDirPath).fileName()
                << "| найдено .animations:" << foundCount
                << "| конвертировано:" << convertedCount
                << "| с ошибкой:" << failedCount;

    return failedCount;
}

static const char *C_PY_BLEND_SCRIPT_FINAL = R"py(
import bpy, os, sys
import addon_utils

argv = sys.argv[sys.argv.index("--") + 1:]
out_blend = argv[0]
groups = argv[1:]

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

min_frame = None
max_frame = None
sound_channel = 0
sound_packed = 0
sound_unpacked = 0

for group_index, gdir in enumerate(groups):
    gname = os.path.basename(gdir)
    prefix = gname + "_"
    group_base_frame = None

    model_smds = sorted(
        f for f in os.listdir(gdir)
        if f.upper().startswith("MODEL") and f.lower().endswith(".smd"))
    if not model_smds:
        log("SKIP " + gname + ": нет MODEL*.smd")
        continue

    anim_smd = None
    for f in sorted(os.listdir(gdir)):
        if f.upper().startswith("ANIMATION") and f.lower().endswith(".smd"):
            anim_smd = f
            break

    prev_armatures = {o.name for o in bpy.data.objects if o.type == 'ARMATURE'}
    prev_materials = {m.name for m in bpy.data.materials}
    prev_actions = {a.name for a in bpy.data.actions}

    for smd in model_smds:
        bpy.ops.import_scene.smd(filepath=os.path.join(gdir, smd))
        log("MODEL импортирован: " + gname + "/" + smd)

    new_armatures = [o for o in bpy.data.objects
                     if o.type == 'ARMATURE' and o.name not in prev_armatures]
    if new_armatures:
        arm = new_armatures[0]
    else:
        arms = [o for o in bpy.data.objects if o.type == 'ARMATURE']
        if not arms:
            log("FATAL: арматура не найдена после импорта модели")
            sys.exit(1)
        arm = arms[-1]
        log("ВНИМАНИЕ: " + gname + ": арматура не создана заново, взята " + arm.name)

    if anim_smd:
        bpy.ops.object.select_all(action='DESELECT')
        arm.select_set(True)
        bpy.context.view_layer.objects.active = arm
        bpy.ops.import_scene.smd(filepath=os.path.join(gdir, anim_smd))
        log("ANIMATION импортирован: " + gname + "/" + anim_smd)
        if arm.animation_data is None:
            arm.animation_data_create()
        act = arm.animation_data.action
        if act is None:
            # BST не привязал действие к арматуре — находим новое действие
            # и назначаем сами, с явным слотом (иначе в 4.5 анимация не видна).
            new_acts = [a for a in bpy.data.actions if a.name not in prev_actions]
            if new_acts:
                act = new_acts[0]
                arm.animation_data.action = act
                try:
                    arm.animation_data.action_slot = act.slots[0]
                except Exception:
                    pass
                log("ACTION назначен вручную: " + act.name)
        if act is None:
            log("ВНИМАНИЕ: после импорта анимации действие не найдено: " + gname)
        else:
            if not act.name.startswith(prefix):
                act.name = prefix + act.name
            fr = act.frame_range
            if fr:
                group_base_frame = int(fr[0])
            if fr and fr[1] > fr[0]:
                min_frame = fr[0] if min_frame is None else min(min_frame, fr[0])
                max_frame = fr[1] if max_frame is None else max(max_frame, fr[1])
            log("ACTION " + gname + ": " + act.name + " | кадров: "
                + str(int(fr[1] - fr[0]) if fr else 0))
    else:
        log(gname + ": анимаций нет — сохраняем меш и скелет")

    # Звуки группы: _sounds.txt (звук -> анимация) + _animframes.txt
    # (анимация -> накопленное смещение кадра в сшитом ANIMATION.smd).
    sounds_map = {}
    frames_map = {}
    map_path = os.path.join(gdir, "_sounds.txt")
    if os.path.exists(map_path):
        with open(map_path, encoding="utf-8") as fh:
            for line in fh:
                parts = line.strip().split("\t")
                if parts and parts[0]:
                    sounds_map[parts[0].strip()] = parts[1].strip() if len(parts) > 1 else ""
    frames_path = os.path.join(gdir, "_animframes.txt")
    if os.path.exists(frames_path):
        with open(frames_path, encoding="utf-8") as fh:
            for line in fh:
                parts = line.split()
                if len(parts) >= 2:
                    try:
                        offset_val = int(parts[1])
                        count_val = int(parts[2]) if len(parts) >= 3 else None
                        frames_map[parts[0]] = (offset_val, count_val)
                    except ValueError:
                        pass

    if not sounds_map:
        log("SOUND: звуков у группы нет: " + gname)
    else:
        seq_ed = bpy.context.scene.sequence_editor_create()
        seqs = getattr(seq_ed, "strips", None)
        if seqs is None:
            seqs = seq_ed.sequences
        base_frame = group_base_frame
        if base_frame is None:
            base_frame = int(min_frame) if min_frame is not None else 1
        for sound_name, anim_name in sorted(sounds_map.items()):
            snd_path = os.path.join(gdir, sound_name)
            if not os.path.exists(snd_path):
                log("SOUND_FAIL нет файла: " + snd_path)
                continue
            entry_val = frames_map.get(anim_name, None)
            if isinstance(entry_val, tuple):
                offset, anim_frames = entry_val
            else:
                offset = entry_val if entry_val is not None else 0
                anim_frames = None
            if offset is None:
                log("SOUND_WARN анимация не найдена в _animframes.txt: "
                    + anim_name + " | звук ставится на начало анимации группы")
                offset = 0
            start = int(base_frame) + int(offset)
            # У каждого звука свой канал: полосы не перекрываются.
            # Все звуки одной группы — на общей дорожке (канал 1).
            # Наложений нет: обрезка гарантирует, что звук не выходит
            # за пределы своей анимации.
            strip_name = (gname + "_" + os.path.splitext(sound_name)[0]).replace("+++", "_")[:63]
            strip = None
            try:
                strip = seqs.new_sound(name=strip_name, filepath=snd_path,
                                       channel=sound_channel, frame_start=start)
            except Exception as e:
                log("SOUND_FAIL strip " + strip_name + " " + repr(e))
                continue
            if strip is None:
                log("SOUND_FAIL strip пуст: " + strip_name)
                continue
            # ВАЖНО: new_sound создаёт СВОЙ звуковой блок данных, а не тот,
            # что был загружен/упакован заранее. Упаковываем блок самой
            # полосы — иначе после удаления wav из папки в .blend
            # останется полоса без звука (предупреждение на таймлайне).
            packed_ok = False
            snd = getattr(strip, "sound", None)
            if snd is None:
                log("SOUND_FAIL у полосы нет звукового блока: " + strip_name)
            else:
                try:
                    if not snd.packed_file:
                        snd.pack()
                except Exception as e:
                    log("SOUND_WARN pack " + strip_name + " " + repr(e))
                packed_ok = bool(getattr(snd, "packed_file", None))
            if packed_ok:
                # Путь полосы указываем на сам .blend: файл существует,
                # звук играет из упакованных данных, и после удаления
                # wav из папки полоса не помечается предупреждением
                # (красная полоса на таймлайне).
                try:
                    snd.filepath = out_blend
                except Exception as e:
                    log("SOUND_WARN filepath " + strip_name + " " + repr(e))
            # Обрезка: только если звук длиннее своей анимации — тогда
            # конец полосы ставится ровно на конец анимации, и звук не
            # залезает на время следующей. Короткий звук не трогаем.
            trimmed = False
            snd_frames = None
            if anim_frames is not None:
                anim_end = int(start) + int(anim_frames)
                try:
                    snd_frames = int(round(strip.frame_duration))
                except Exception:
                    snd_frames = None
                if snd_frames is not None and snd_frames > int(anim_frames):
                    strip.frame_final_end = anim_end
                    trimmed = True
            log("SOUND " + strip_name
                + " | анимация " + (anim_name if anim_name else "?")
                + " | смещение " + str(offset)
                + " | кадр " + str(start)
                + " | канал " + str(sound_channel)
                + " | звук " + (str(snd_frames) if snd_frames is not None else "?")
                + " к., анимация "
                + (str(anim_frames) if anim_frames is not None else "?")
                + " к."
                + (" | ОБРЕЗАН ПО АНИМАЦИИ" if trimmed else " | без обрезки")
                + (" | упакован" if packed_ok else " | НЕ УПАКОВАН"))
            if packed_ok:
                sound_packed += 1
            else:
                sound_unpacked += 1

    # Материалы группы: уникальные имена с префиксом имени группы.
    new_materials = [m for m in bpy.data.materials if m.name not in prev_materials]
    for mat in new_materials:
        mat.name = prefix + mat.name

    # Загрузка DDS группы: альфа STRAIGHT, пакование, имена с префиксом.
    # АЛЬФА ПОДКЛЮЧАЕТСЯ У ВСЕХ ТЕКСТУР БЕЗ ИСКЛЮЧЕНИЙ.
    tex_by_name = {}
    for name in sorted(os.listdir(gdir)):
        if not name.lower().endswith(".dds"):
            continue
        try:
            img = bpy.data.images.load(os.path.join(gdir, name), check_existing=True)
            img.alpha_mode = 'STRAIGHT'
            if not img.packed_file:
                img.pack()
            img.name = prefix + os.path.splitext(name)[0]
            tex_by_name[img.name] = img
        except Exception as e:
            log("PACK_FAIL " + gname + "/" + name + " " + repr(e))

    def pick_image(mat_name):
        if mat_name in tex_by_name:
            return tex_by_name[mat_name]
        if mat_name.startswith(prefix) and mat_name[len(prefix):] == "TEXTURE_001" \
                and (prefix + "TEXTURE") in tex_by_name:
            return tex_by_name[prefix + "TEXTURE"]
        return None

    for mat in new_materials:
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

# Пакуем изображения, не попавшие в пакование при загрузке (в т.ч.
# текстуры, вставленные BST при импорте модели).
for img in bpy.data.images:
    if img.source == 'FILE' and not img.packed_file:
        try: img.pack()
        except Exception: pass

# Диагностика: список действий и мешей с материалами.
log("Действия в финале: " + (", ".join(a.name for a in bpy.data.actions) or "НЕТ"))
log("Меши модели:")
for o in bpy.data.objects:
    if o.type == 'MESH':
        mats = ", ".join(m.name for m in o.data.materials) or "нет"
        log("MESH %s | вершин %d | материалы: %s"
            % (o.name, len(o.data.vertices), mats))

sc = bpy.context.scene
if min_frame is not None and max_frame is not None and max_frame > min_frame:
    sc.frame_start, sc.frame_end = int(min_frame), int(max_frame)
    log("Диапазон кадров: " + str(sc.frame_start) + "-" + str(sc.frame_end))

# Сводка по звукам: сколько вшито в .blend, сколько осталось внешними.
if sound_packed + sound_unpacked > 0:
    log("SOUND: упаковано в .blend: " + str(sound_packed)
        + " | не упаковано: " + str(sound_unpacked))

# Страховочная упаковка: всё непакованное (звуки, картинки) вшивается.
try:
    bpy.ops.file.pack_all()
    log("PACK_ALL: выполнен — все данные вшиты в файл")
except Exception as e:
    log("PACK_ALL_FAIL " + repr(e))

bpy.ops.wm.save_as_mainfile(filepath=out_blend, compress=True)
print("BLEND_SAVED:" + out_blend, flush=True)
)py";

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

static bool runBlenderBuild(const QString &blenderExecutablePath,
                            const QString &scriptPath,
                            const QString &outBlendPath,
                            const QString &modelDirPath)
{
    qCritical() << "[blender]" << modelDirPath << "->" << outBlendPath;

    QStringList arguments;
    arguments << QStringLiteral("--background")
              << QStringLiteral("--python") << scriptPath
              << QStringLiteral("--")
              << outBlendPath
              << modelDirPath;

    QProcess blenderProcess;
    blenderProcess.setProcessChannelMode(QProcess::MergedChannels);
    blenderProcess.setProgram(blenderExecutablePath);
    blenderProcess.setArguments(arguments);
    blenderProcess.start();

    if (!blenderProcess.waitForStarted(10000)) {
        qCritical() << "Blend: не удалось запустить Blender для:" << modelDirPath;
        return false;
    }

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
        qCritical() << "Blend: .blend не создан:" << outBlendPath;
        return false;
    }

    qCritical() << "Blend:" << outBlendPath;
    return true;
}

// Каждая модель существа собирается в собственный .blend. Если модель одна —
// имя прежнее (ИмяСущества.blend); если несколько — у каждой своё имя
// ИмяМодели.blend, чтобы файлы не затирали друг друга.
static int buildModelBlendsForCreature(const QString &creatureDirPath,
                                       const QString &blenderExecutablePath,
                                       const QHash<QString, QString> &blendSuffixByModelDir)
{
    QDir creatureDir(creatureDirPath);
    const QString creatureName = creatureDir.dirName();

    QStringList groupDirs;
    const QStringList modelDirNames =
        creatureDir.entryList(QStringList() << C_MODEL_FILE_PREFIX + QStringLiteral("*"),
                              QDir::Dirs, QDir::Name);
    for (const QString &modelDirName : modelDirNames) {
        const QString modelDirPath = creatureDir.filePath(modelDirName);
        QDir modelDir(modelDirPath);
        const QStringList modelSmdNames =
            modelDir.entryList(QStringList() << C_PREFIX_MODEL_SMD + QStringLiteral("*") + C_EXT_SMD,
                               QDir::Files, QDir::Name);
        if (!modelSmdNames.isEmpty()) {
            groupDirs.append(modelDirPath);
        }
    }

    if (groupDirs.isEmpty()) {
        qCritical() << "Blend: ни в одной группе нет MODEL*.smd:" << creatureDirPath;
        return 1;
    }

    const QString scriptPath = creatureDirPath + QLatin1Char('/') + C_FILE_BLEND_SCRIPT;
    {
        QFile scriptFile(scriptPath);
        if (!scriptFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            qCritical() << "Ошибка: не удалось записать скрипт:" << scriptPath;
            return 1;
        }
        scriptFile.write(C_PY_BLEND_SCRIPT_FINAL);
    }

    const bool singleModel = groupDirs.size() == 1;
    QSet<QString> usedBlendNames;

    int failures = 0;
    for (const QString &modelDirPath : groupDirs) {
        const QString modelDirName = QDir(modelDirPath).dirName();

        QString blendFileName;
        if (singleModel) {
            blendFileName = creatureName + C_EXT_BLEND;
        } else {
            QString suffix = blendSuffixByModelDir.value(modelDirName);
            if (suffix.isEmpty()) {
                suffix = modelDirName;
            }
            blendFileName = suffix + C_EXT_BLEND;
            int copyIndex = 1;
            while (usedBlendNames.contains(blendFileName.toLower())) {
                ++copyIndex;
                blendFileName = suffix + QStringLiteral("_%1").arg(copyIndex) + C_EXT_BLEND;
            }
        }
        usedBlendNames.insert(blendFileName.toLower());

        const QString outBlendPath = creatureDir.filePath(blendFileName);
        QFile::remove(outBlendPath);
        if (!runBlenderBuild(blenderExecutablePath, scriptPath, outBlendPath, modelDirPath)) {
            ++failures;
        }
    }

    return failures;
}

static void cleanupCreatureFinalDir(const QString &creatureDirPath)
{
    QDir creatureDir(creatureDirPath);

    int removedCount = 0;
    const QFileInfoList entries =
        creatureDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        if (entry.isDir()) {
            if (entry.fileName().compare(C_DIR_ICONS, Qt::CaseInsensitive) == 0) {
                continue;
            }
            if (QDir(entry.absoluteFilePath()).removeRecursively()) {
                ++removedCount;
            } else {
                qCritical() << "Очистка существа: не удалось удалить каталог:"
                            << entry.absoluteFilePath();
            }
            continue;
        }
        if (entry.fileName().endsWith(C_EXT_BLEND, Qt::CaseInsensitive)) {
            continue;
        }
        if (entry.fileName().compare(C_FILE_INFORMATION, Qt::CaseInsensitive) == 0) {
            continue;
        }
        if (QFile::remove(entry.absoluteFilePath())) {
            ++removedCount;
        } else {
            qCritical() << "Очистка существа: не удалось удалить"
                        << entry.absoluteFilePath();
        }
    }
    qCritical() << "Очистка существа:" << creatureDirPath << "| удалено записей:" << removedCount;
}

static bool processCreatureFinal(const QString &creatureDirPath)
{
    const QString creatureName = QDir(creatureDirPath).dirName();
    g_currentCreaturePath = creatureDirPath;

    const QString treeFilePath = creatureDirPath + QLatin1Char('/')
                                 + creatureName + C_FILE_FINAL_SUFFIX;
    if (!QFileInfo::exists(treeFilePath)) {
        qCritical() << "Final: tree-файл не найден:" << treeFilePath;
        return false;
    }

    const int conversionFailures = convertAnimationsInCreatureFolderFinal(creatureDirPath);
    g_noesisFailures += conversionFailures;

    ParsedTreeNode *top = parseTreeFileToNodes(treeFilePath, creatureDirPath);
    if (top == nullptr) {
        return false;
    }
    QVector<ModelGroup> allGroups;
    collectModelGroups(top, allGroups);
    freeParsedTree(top);

    if (allGroups.isEmpty()) {
        qCritical() << "Final: группы моделей не найдены у" << creatureName;
        return false;
    }

    const QHash<QString, QString> blendSuffixByModelDir =
        exportCreatureModelGroups(creatureDirPath, allGroups);
    copySoundsInCreatureFinalDir(creatureDirPath, allGroups);

    mergeAnimationsInCreatureFinalDir(creatureDirPath);
    renameExportedFilesInCreatureFinalDir(creatureDirPath);

    const int geometryFailures = buildGeometrySmdInCreatureFinalDir(creatureDirPath);
    g_geometrySmdFailures += geometryFailures;

    cleanupModelDirs(creatureDirPath);

    const QString blenderExecutablePath = findBlenderExecutable();
    if (blenderExecutablePath.isEmpty()) {
        qCritical() << "Blend: Blender не найден. Проверь" << C_BLENDER_PATH
                    << "или переменную окружения" << C_ENV_BLENDER_PATH;
        g_blendFailures += 1;
        return false;
    }
    const int blendFailures =
        buildModelBlendsForCreature(creatureDirPath, blenderExecutablePath, blendSuffixByModelDir);
    g_blendFailures += blendFailures;
    if (blendFailures > 0) {
        return false;
    }

    cleanupCreatureFinalDir(creatureDirPath);
    return true;
}

static QString finalFileNameFor(const QString &fileName)
{
    if (!fileName.endsWith(C_FILE_BLEND_SUFFIX, Qt::CaseInsensitive)) {
        return fileName;
    }
    QString base = fileName;
    base.chop(C_FILE_BLEND_SUFFIX.length());
    return base + C_FILE_FINAL_SUFFIX;
}

static bool stageDataFinal()
{
    const QString dataBlendRootDirPath = g_rootDir + QLatin1Char('/') + C_DIR_BLEND_OUT;
    const QString dataFinalRootDirPath = g_rootDir + QLatin1Char('/') + C_DIR_DATA_FINAL;

    const QDir dataBlendRoot(dataBlendRootDirPath);
    if (!dataBlendRoot.exists()) {
        qCritical() << "Ошибка: исходная папка не найдена:" << dataBlendRootDirPath;
        return false;
    }

    QDir(dataFinalRootDirPath).removeRecursively();

    qCritical() << "[data-final] копирование" << dataBlendRootDirPath
                << "->" << dataFinalRootDirPath;
    if (!copyDirRecursively(dataBlendRootDirPath, dataFinalRootDirPath)) {
        qCritical() << "Ошибка: копирование data-blend в data-final не удалось";
        return false;
    }

    {
        QDirIterator renameIterator(dataFinalRootDirPath,
                                    QStringList() << (QStringLiteral("*") + C_FILE_BLEND_SUFFIX),
                                    QDir::Files, QDirIterator::Subdirectories);
        QStringList blendFiles;
        while (renameIterator.hasNext()) {
            blendFiles.append(renameIterator.next());
        }
        for (const QString &filePath : blendFiles) {
            const QFileInfo fileInfo(filePath);
            const QString targetPath =
                fileInfo.absolutePath() + QLatin1Char('/')
                + finalFileNameFor(fileInfo.fileName());
            if (targetPath == filePath) {
                continue;
            }
            QFile::remove(targetPath);
            if (!renameEntryWithRetry(filePath, targetPath)) {
                qCritical() << "Ошибка: не удалось переименовать файл:"
                            << filePath << "->" << targetPath;
            }
        }
    }

    int processedCount = 0;
    int failedCount = 0;
    const QFileInfoList creatureDirs = QDir(dataFinalRootDirPath).entryInfoList(
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &entry : creatureDirs) {
        const QString creatureName = entry.fileName();
        const QString treeFilePath = entry.absoluteFilePath() + QLatin1Char('/')
                                     + creatureName + C_FILE_FINAL_SUFFIX;
        if (!QFileInfo::exists(treeFilePath)) {
            continue;
        }

        qCritical() << "=== data-final: существо" << creatureName << "===";
        if (!processCreatureFinal(entry.absoluteFilePath())) {
            ++failedCount;
        }
        ++processedCount;
    }

    qCritical() << "=== stageDataFinal завершён | существ:" << processedCount
                << "| неудач:" << failedCount
                << "| конвертаций с ошибкой:" << g_noesisFailures
                << "| сборок MODEL с ошибкой:" << g_geometrySmdFailures
                << "| сборок .blend с ошибкой:" << g_blendFailures << "===";

    return failedCount == 0;
}

// ===== Этап data-models: раскладка итогов data-final по каталогам из Creatures.xdb =====
// Для существ относительный путь берётся из href в Creatures.xdb:
// /GameMechanics/Creature/Creatures/Orcs/3rd/WyvernPaokai.xdb -> data-models/Orcs/3rd/WyvernPaokai.

static QString creatureModelsSubDirPath(const QString &creatureXdbPath)
{
    const QString creaturesRootDirPath =
        QDir::cleanPath(g_unpackedRootDir + C_PATH_CREATURES_DIR);
    const QString relativeDirPath =
        QDir(creaturesRootDirPath).relativeFilePath(QFileInfo(creatureXdbPath).absolutePath());
    if (relativeDirPath.isEmpty()
        || relativeDirPath == QStringLiteral(".")
        || relativeDirPath.startsWith(C_RELATIVE_ESCAPE_PREFIX + QLatin1Char('/'))) {
        return {};
    }
    return QDir::fromNativeSeparators(relativeDirPath);
}

static bool stageDataModels()
{
    const QString dataFinalRootDirPath = g_rootDir + QLatin1Char('/') + C_DIR_DATA_FINAL;
    const QString dataModelsRootDirPath = g_modelsRootDir;

    const QDir dataFinalRoot(dataFinalRootDirPath);
    if (!dataFinalRoot.exists()) {
        qCritical() << "Ошибка: исходная папка не найдена:" << dataFinalRootDirPath;
        return false;
    }

    QDir(dataModelsRootDirPath).removeRecursively();

    // Отображение: имя итоговой папки существа -> каталог из Creatures.xdb.
    QHash<QString, QString> creatureModelDirs;
    const QStringList creaturePaths = collectCreatureXdbPaths();
    for (const QString &creaturePath : creaturePaths) {
        const QString dirName = QFileInfo(creaturePath).completeBaseName();
        const QString relativeDirPath = creatureModelsSubDirPath(creaturePath);
        if (relativeDirPath.isEmpty()) {
            qCritical() << "Предупреждение: не удалось определить каталог существа из"
                        << "Creatures.xdb, результат будет скопирован в корень:"
                        << creaturePath;
            continue;
        }
        if (creatureModelDirs.contains(dirName)
            && creatureModelDirs.value(dirName) != relativeDirPath) {
            qCritical() << "Предупреждение: существа с одинаковым именем в разных каталогах,"
                        << "используется первый путь:" << dirName
                        << "|" << creatureModelDirs.value(dirName)
                        << "| пропущен:" << relativeDirPath;
            continue;
        }
        creatureModelDirs.insert(dirName, relativeDirPath);
    }
    qCritical() << "Creatures.xdb: путей существ найдено:" << creaturePaths.size();

    int copiedCount = 0;
    int failedCount = 0;
    const QFileInfoList modelDirs = dataFinalRoot.entryInfoList(
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &entry : modelDirs) {
        const QString dirName = entry.fileName();
        // Существо может иметь несколько моделей — значит, и несколько .blend.
        const QDir creatureDir(entry.absoluteFilePath());
        const bool hasBlendFile = !creatureDir.entryList(
            QStringList() << QStringLiteral("*") + C_EXT_BLEND,
            QDir::Files, QDir::Name).isEmpty();
        const QString treeFilePath = entry.absoluteFilePath() + QLatin1Char('/')
                                     + dirName + C_FILE_FINAL_SUFFIX;
        if (!hasBlendFile
            && !QFileInfo::exists(treeFilePath)) {
            continue;
        }

        const QString relativeDirPath = creatureModelDirs.value(dirName);
        if (relativeDirPath.isEmpty()) {
            qCritical() << "Предупреждение: объект не найден в Creatures.xdb,"
                        << "скопирован в корень:" << dirName;
        }

        const QString targetBaseDirPath = relativeDirPath.isEmpty()
            ? dataModelsRootDirPath
            : dataModelsRootDirPath + QLatin1Char('/') + relativeDirPath;
        const QString targetDirPath = targetBaseDirPath + QLatin1Char('/') + dirName;

        qCritical() << "[data-models]" << dirName << "->" << targetDirPath;
        if (!copyDirRecursively(entry.absoluteFilePath(), targetDirPath)) {
            qCritical() << "Ошибка: копирование в data-models не удалось:" << dirName;
            ++failedCount;
            continue;
        }
        ++copiedCount;
    }

    qCritical() << "=== stageDataModels завершён | скопировано:" << copiedCount
                << "| ошибок:" << failedCount << "===";
    return failedCount == 0;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (!initGlobalPaths()) {
        return 1;
    }

    // buildUidIndex();

    // const QStringList creaturePaths = collectCreatureXdbPaths();
    // qCritical() << "Существ найдено:" << creaturePaths.size();

    // int okCount   = 0;
    // int failCount = 0;
    // for (const QString &creaturePath : creaturePaths) {
    //     g_currentCreaturePath = creaturePath;
    //     if (processCreature(creaturePath)) {
    //         ++okCount;
    //     } else {
    //         ++failCount;
    //     }
    // }
    // qCritical() << "Обработано существ:" << okCount << "| ошибок:" << failCount;

    // if (!postProcessClean()) {
    //     qCritical() << "Ошибка postProcessClean";
    //     return 1;
    // }
    // qCritical() << "=== postProcessClean завершён ===";

    // if (!stageCopyToBlend()) {
    //     qCritical() << "Ошибка stageCopyToBlend";
    //     return 1;
    // }
    // qCritical() << "=== stageCopyToBlend завершён ===";

    // if (!stageDataFinal()) {
    //     qCritical() << "Ошибка stageDataFinal";
    //     return 1;
    // }
    // qCritical() << "=== stageDataFinal завершён ===";

    if (!stageDataModels()) {
        qCritical() << "Ошибка stageDataModels";
        return 1;
    }
    qCritical() << "=== stageDataModels завершён ===";

    return 0;
}
