#include "TranslationEngine.h"

#include "EngineConfig.h"
#include "EngineInterface.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLibrary>

#if defined(_MSC_VER) && defined(_M_X64)
#include <array>
#include <intrin.h>
#endif

using namespace Qt::StringLiterals;

namespace glate::offline {

namespace {

// Beside the program's folder, both installed (bin, lib/glate) and in a build
// folder (src or tests, lib/glate).
QString libraryPath()
{
#ifdef Q_OS_WIN
    const QString name = u"/glate-offline-engine.dll"_s;
    const QString beside = QCoreApplication::applicationDirPath() + name;
    if (QFileInfo::exists(beside)) {
        return beside;
    }
    return QCoreApplication::applicationDirPath() + u"/../lib/glate"_s + name;
#else
    return QCoreApplication::applicationDirPath() + u"/../lib/glate/glate-offline-engine.so"_s;
#endif
}

} // namespace

struct TranslationEngine::Private
{
    std::unique_ptr<EngineInterface> engine;

    // Loaded with the first translation, and kept until Glate quits.
    QString load()
    {
        if (engine) {
            return {};
        }
        if (!processorCanRunEngine()) {
            return u"this processor cannot run the offline engine"_s;
        }
        QLibrary library(libraryPath());
        const auto create = reinterpret_cast<CreateEngine>(library.resolve(kCreateEngineSymbol));
        if (create == nullptr) {
            return u"the offline engine could not be loaded"_s;
        }
        engine.reset(create());
        return engine ? QString() : u"the offline engine did not start"_s;
    }
};

TranslationEngine::TranslationEngine()
    : m_d(std::make_unique<Private>())
{}

TranslationEngine::~TranslationEngine() = default;

bool TranslationEngine::processorCanRunEngine()
{
#if defined(__x86_64__) || defined(__i386__)
    return __builtin_cpu_supports("sse4.1") && __builtin_cpu_supports("popcnt");
#elif defined(_MSC_VER) && defined(_M_X64)
    std::array<int, 4> registers{};
    __cpuid(registers.data(), 1);
    constexpr unsigned kNeeded = (1U << 19U) | (1U << 23U); // SSE4.1 and POPCNT, in ECX
    return (static_cast<unsigned>(registers[2]) & kNeeded) == kNeeded;
#else
    return true;
#endif
}

bool TranslationEngine::isAvailable()
{
    static const bool available = processorCanRunEngine() && QFileInfo::exists(libraryPath());
    return available;
}

void TranslationEngine::unloadAll()
{
    if (m_d->engine) {
        m_d->engine->unloadAll();
    }
}

EngineResult TranslationEngine::translate(const QList<InstalledModel>& route, const QStringList& paragraphs)
{
    EngineResult result;
    if (route.isEmpty() || route.size() > 2) {
        result.error = u"no route between these languages"_s;
        return result;
    }
    result.error = m_d->load();
    if (!result.error.isEmpty()) {
        return result;
    }

    std::vector<EngineModel> models;
    for (const InstalledModel& model : route) {
        const QString key = model.id() + u'@' + model.version;
        models.push_back({.key = key.toStdString(), .config = engineConfig(model)});
    }
    std::vector<std::string> sources;
    sources.reserve(static_cast<size_t>(paragraphs.size()));
    for (const QString& paragraph : paragraphs) {
        sources.push_back(paragraph.toStdString());
    }

    const EngineReply reply = m_d->engine->translate(models, sources);
    result.ok = reply.ok;
    result.error = QString::fromStdString(reply.error);
    for (const std::string& translation : reply.translations) {
        result.translations.append(QString::fromStdString(translation));
    }
    return result;
}

} // namespace glate::offline
