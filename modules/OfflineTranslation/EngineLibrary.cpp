// The offline engine as a library of its own, loaded by TranslationEngine.cpp.
// Mozilla's engine needs SSE4.1 from its first instruction on, so Glate itself
// must not link it: it would not even start on a processor without it (ADR-013).
//
// Built as C++17 (CMakeLists.txt): the engine's headers do not compile as C++20
// on GCC 13, so no C++20 features in this file.
#include "EngineInterface.h"
#include "common/logging.h"
#include "translator/parser.h"
#include "translator/response_options.h"
#include "translator/service.h"

#include <algorithm>
#include <exception>
#include <list>
#include <memory>
#include <utility>

#ifdef _WIN32
#define GLATE_ENGINE_EXPORT __declspec(dllexport)
#else
#define GLATE_ENGINE_EXPORT __attribute__((visibility("default")))
#endif

namespace glate::offline {

namespace bergamot = marian::bergamot;

namespace {

constexpr std::size_t kLoadedModelLimit = 4;

class BergamotEngine final : public EngineInterface
{
public:
    BergamotEngine()
        : m_service(bergamot::BlockingService::Config{})
    {
        // Errors in marian become exceptions instead of std::abort().
        marian::setThrowExceptionOnAbort(true);
    }

    EngineReply translate(const std::vector<EngineModel>& route,
                          const std::vector<std::string>& paragraphs) override
    {
        EngineReply reply;
        std::vector<std::string> sources = paragraphs;
        const std::vector<bergamot::ResponseOptions> options(sources.size());
        try {
            std::vector<bergamot::Response> responses;
            if (route.size() == 1) {
                responses = m_service.translateMultiple(modelFor(route.at(0)), std::move(sources), options);
            } else {
                responses = m_service.pivotMultiple(modelFor(route.at(0)), modelFor(route.at(1)),
                                                    std::move(sources), options);
            }
            for (const bergamot::Response& response : responses) {
                reply.translations.push_back(response.target.text);
            }
            reply.ok = true;
        } catch (const std::exception& e) {
            m_loaded.clear();
            reply.error = e.what();
        }
        return reply;
    }

    void unloadAll() override { m_loaded.clear(); }

private:
    struct Loaded
    {
        std::string key;
        std::shared_ptr<bergamot::TranslationModel> model;
    };

    std::shared_ptr<bergamot::TranslationModel> modelFor(const EngineModel& wanted)
    {
        const auto found = std::find_if(m_loaded.begin(), m_loaded.end(),
                                        [&wanted](const Loaded& loaded) { return loaded.key == wanted.key; });
        if (found != m_loaded.end()) {
            m_loaded.splice(m_loaded.begin(), m_loaded, found); // most recently used first
            return m_loaded.front().model;
        }
        const auto options = bergamot::parseOptionsFromString(wanted.config, /*validate=*/false);
        auto model = std::make_shared<bergamot::TranslationModel>(options);
        m_loaded.push_front(Loaded{wanted.key, model});
        if (m_loaded.size() > kLoadedModelLimit) {
            m_loaded.pop_back();
        }
        return model;
    }

    bergamot::BlockingService m_service;
    std::list<Loaded> m_loaded;
};

} // namespace

} // namespace glate::offline

extern "C" GLATE_ENGINE_EXPORT glate::offline::EngineInterface* glateCreateOfflineEngine()
{
    try {
        return new glate::offline::BergamotEngine;
    } catch (const std::exception&) {
        return nullptr;
    }
}
