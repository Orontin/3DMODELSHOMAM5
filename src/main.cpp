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
#include <QByteArray>
#include <QDomDocument>
#include <QDomNode>
#include <QDomElement>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <memory>

static const QString C_DIR_ROOT_NAME = QStringLiteral("3DMODELSHOMAM5");
static const QString C_DIR_UNPACKED  = QStringLiteral("data-unpacked");
static const QString C_DIR_END_DATA  = QStringLiteral("data-struct");

static const QString C_PATH_CREATURES_XDB = QStringLiteral("/GameMechanics/RefTables/Creatures.xdb");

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


static const QString C_DIR_BLEND_OUT        = QStringLiteral("data-blend");
static const QString C_FILE_BLENDER         = QStringLiteral("D:/programms/Blender Foundation/Blender 4.5/blender.exe");

static const int C_MAX_INLINE_DEPTH = 64;
static const int C_XML_INDENT_SPACES = 4;


static const QString C_DIR_DATA_TREE    = QStringLiteral("data-tree");
static const QString C_DIR_ICONS        = QStringLiteral("icons");
static const QString C_FILE_INFORMATION = QStringLiteral("information.txt");

static const QString C_FILE_TREE_SUFFIX = QStringLiteral("_tree.xdb.txt");

static const QString C_TREE_MERGE_SEPARATOR = QStringLiteral("===");

static const QString C_SECTION_NUMBER_SUFFIX = QStringLiteral("+");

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

    qCritical() << "Корень" << C_DIR_ROOT_NAME << "найден:" << foundRootDir;

    g_rootDir         = foundRootDir;
    g_unpackedRootDir = g_rootDir + QLatin1Char('/') + C_DIR_UNPACKED;
    g_outputRootDir   = g_rootDir + QLatin1Char('/') + C_DIR_END_DATA;
    g_dataTreeRootDir = g_rootDir + QLatin1Char('/') + C_DIR_DATA_TREE;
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

    qCritical() << "Индекс uid собран:" << g_uidIndex.size() << "файлов в" << g_unpackedRootDir;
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

    int totalLines = 0;
    int hrefLines  = 0;
    int xdbLines   = 0;
    int missingFiles = 0;

    QTextStream stream(&file);
    while (!stream.atEnd()) {
        const QString line = stream.readLine();
        ++totalLines;

        if (line.contains(C_HREF_ATTR_PREFIX)) {
            ++hrefLines;
        }

        QString href;
        if (!extractHrefUpToExtension(line, C_EXT_XDB, href)) continue;
        ++xdbLines;

        const QString fullPath = resolveHrefToAbsolutePath(baseDirPath, href);
        if (!QFileInfo::exists(fullPath)) {
            ++missingFiles;
            qCritical() << "Предупреждение: файл существа не найден:" << fullPath;
        }
        if (!seenPaths.contains(fullPath)) {
            seenPaths.insert(fullPath);
            creaturePaths.push_back(fullPath);
        }
    }
    file.close();

    qCritical() << "Разбор Creatures.xdb |" << creaturesXdbPath
                << "| строк:" << totalLines
                << "| с href=\"...\":" << hrefLines
                << "| с .xdb:" << xdbLines
                << "| отсутствует на диске:" << missingFiles
                << "| уникальных путей:" << creaturePaths.size();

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

    // Любой самозакрывающийся тег не является парой — даже если внутри
    // атрибутов (например, hrefCycle с " -> ") затесались символы '>'.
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

    // qCritical() << "Записан clear-файл:" << clearFilePath
    //             << "| строк:" << clearLines.size() << "из" << totalLines
    //             << "| удалено правилами пар:" << removedByPairRules;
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

    // qCritical() << "Записан файл информации:" << outputFilePath;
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
                                         .arg(iconIndex, 3, 10, QLatin1Char('0'))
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

    // qCritical() << "Копирование иконок | существо:" << creatureDirName
    //             << "| DestName-строк подошло:" << matchCount
    //             << "| скопировано:" << copiedCount;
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
        QStringLiteral("^<(\\w+)(?:\\s[^>]*)?>$"));
    static const QRegularExpression closeRe(
        QStringLiteral("^</(\\w+)>$"));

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

    // qCritical() << "Записан tree-файл:" << treeFilePath
    //             << "| строк:" << filteredLines.size() << "из" << lines.size()
    //             << "| удалено записей иконок:" << removedIconCount
    //             << "| удалено ref-строк:" << removedRefCount
    //             << "| удалено строк пустых пар:" << removedPairCount
    //             << "| удалено строк с hrefCycle:" << removedCycleCount
    //             << "| удалено осиротевших SrcName:" << removedSrcNameCount
    //             << "| пропущено деклараций xml:" << removedDeclCount;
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
                                           .arg(sectionIndexCounter, 3, 10, QLatin1Char('0'))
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

    // qCritical() << "Доработан tree-файл:" << treeFilePath
    //             << "| склеено SrcName+DestName/uid:" << mergedHrefCount
    //             << "| удалено SrcName:" << consumedSrcNameCount
    //             << "| склеено Kind+ObjectRecordID:" << mergedKindCount
    //             << "| удалено деклараций xml:" << removedDeclCount
    //             << "| разобрано DestName в секциях:" << strippedSectionDestNameCount
    //             << "| разобрано uid/DestName в Model:" << strippedModelUidCount
    //             << "| разобрано uid/DestName в финале:" << strippedUidDestNameCount;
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

// ---------------------------------------------------------------------------
// Финальный этап обработки tree-файла: каждому тегу присваивается
// ObjectRecordID. Счётчик свой на каждом уровне вложенности: при спуске
// на более глубокий уровень счётчики глубже обнуляются. В самом теге
// остаётся только имя тега и ObjectRecordID, остальные атрибуты удаляются.
// Если у тега уже был ObjectRecordID, новое значение записывается
// в виде "00000N+<старое значение>".
// ---------------------------------------------------------------------------

static const int C_OBJECT_RECORD_ID_DIGITS = 5;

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
        if (closeTagRe.match(trimmed).hasMatch()) continue;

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

        lines[i] = indent
                   + QStringLiteral("<%1 ObjectRecordID=\"%2\"%3>")
                         .arg(tagName,
                              recordId,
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

    // qCritical() << "Проставлены ObjectRecordID:" << treeFilePath
    //             << "| тегов обработано:" << assignedCount
    //             << "| со старым значением:" << keptOldIdCount;
    return true;
}

static bool buildDataTreeFolders(const QString &creatureName,
                                 const QString &treeFilePath,
                                 QHash<QString, QString> &destRelToSourceAbs)
{
    bool linesOk = false;
    const QStringList lines = readClearFileLines(treeFilePath, linesOk);
    if (!linesOk) return false;

    const QString sourceDirPath       = g_outputRootDir + QLatin1Char('/') + creatureName;
    const QString creatureTreeDirPath = g_dataTreeRootDir + QLatin1Char('/') + creatureName;
    const QDir treeDir(creatureTreeDirPath);

    static const QRegularExpression openTagRe(
        QStringLiteral("^<([A-Za-z_][\\w.]*)(\\s[^>]*)?(/?)>$"));
    static const QRegularExpression closeTagRe(
        QStringLiteral("^</[A-Za-z_][\\w.]*>$"));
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
                          const QString &destFileName) {
        if (sourceRelativePath.isEmpty() || destFileName.isEmpty()) {
            return;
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
            return;
        }

        const QString destAbsPath = buildCurrentDirPath() + QLatin1Char('/')
                                    + destFileName;
        if (copiedDestPaths.contains(destAbsPath)) {
            return;
        }

        if (QFileInfo::exists(destAbsPath)) {
            registerCopiedPath(destAbsPath);
            destRelToSourceAbs.insert(
                QDir::fromNativeSeparators(treeDir.relativeFilePath(destAbsPath)),
                sourceAbsPath);
            return;
        }

        const QString destDirPath = QFileInfo(destAbsPath).absolutePath();
        if (!QDir().mkpath(destDirPath)) {
            qCritical() << "Ошибка: не удалось создать каталог:" << destDirPath;
            return;
        }

        if (!QFile::copy(sourceAbsPath, destAbsPath)) {
            qCritical() << "Ошибка: не удалось скопировать файл:"
                        << sourceAbsPath << "->" << destAbsPath;
            return;
        }
        registerCopiedPath(destAbsPath);
        destRelToSourceAbs.insert(
            QDir::fromNativeSeparators(treeDir.relativeFilePath(destAbsPath)),
            sourceAbsPath);
        ++copiedCount;
    };

    for (const QString &rawLine : lines) {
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
            const QString tagName = openMatch.captured(1);
            QString folderName;

            const auto idMatch = recordIdRe.match(line);
            if (idMatch.hasMatch()) {
                folderName = idMatch.captured(1) + QLatin1Char('+') + tagName;
            } else {
                folderName = tagName;
                qCritical() << "Предупреждение: тег без ObjectRecordID:"
                            << line << "| существо:" << creatureName;
            }

            folderStack.append(folderName);
            const QString dirPath = buildCurrentDirPath();
            if (!QDir().mkpath(dirPath)) {
                qCritical() << "Ошибка: не удалось создать каталог:" << dirPath;
            }
            if (!openMatch.captured(3).isEmpty()) {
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
            copyRecord(sourceRelativePath, destFileName);
            continue;
        }

        if (content.contains(QLatin1Char('/'))) {
            const QString destFileName = QFileInfo(content).fileName();
            copyRecord(content, destFileName);
        }
    }

    for (const QString &missingPath : missingSourcePaths) {
        qCritical() << "Предупреждение: файл записи не найден в data-struct:"
                    << missingPath;
    }

    if (!QDir().mkpath(creatureTreeDirPath)) {
        qCritical() << "Ошибка: не удалось создать каталог:" << creatureTreeDirPath;
    }

    // qCritical() << "Построена папковая структура:" << creatureTreeDirPath
    //             << "| файлов скопировано:" << copiedCount
    //             << "| не найдено источников:" << missingSourcePaths.size()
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
        }
    }

    qCritical() << "Записано:" << outFilePath
                << "| файлов скопировано:" << copied.size()
                << "| clear-файл:" << (clearWritten ? QStringLiteral("записан")
                                                    : QStringLiteral("НЕ записан"));

    return true;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (!initGlobalPaths()) {
        return 1;
    }

    buildUidIndex();

    const QStringList creaturePaths = collectCreatureXdbPaths();
    qCritical() << "Найдено существ:" << creaturePaths.size();

    int processed = 0;
    for (const QString &creaturePath : creaturePaths) {
        g_currentCreaturePath = creaturePath;
        if (processCreature(creaturePath)) {
            ++processed;
        }
    }

    qCritical() << "Готово. Существ обработано:" << processed
                << "из" << creaturePaths.size();

    return 0;
}
