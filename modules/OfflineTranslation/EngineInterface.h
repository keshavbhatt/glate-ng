#pragma once

#include <string>
#include <vector>

// What Glate and its offline engine library (EngineLibrary.cpp) agree on. Only
// standard types: the library is loaded at run time and knows nothing of Qt.
namespace glate::offline {

struct EngineModel
{
    std::string key;    // id plus version, so an updated model is loaded again
    std::string config; // the engine's YAML configuration
};

struct EngineReply
{
    bool ok = false;
    std::vector<std::string> translations; // one per input paragraph
    std::string error;
};

class EngineInterface
{
public:
    EngineInterface() = default;
    virtual ~EngineInterface() = default;
    EngineInterface(const EngineInterface&) = delete;
    EngineInterface& operator=(const EngineInterface&) = delete;
    EngineInterface(EngineInterface&&) = delete;
    EngineInterface& operator=(EngineInterface&&) = delete;

    // Through one model, or two when the languages go through a third.
    virtual EngineReply translate(const std::vector<EngineModel>& route,
                                  const std::vector<std::string>& paragraphs) = 0;
    virtual void unloadAll() = 0;
};

// The library's one function. The caller owns the engine.
using CreateEngine = EngineInterface* (*)();
inline constexpr const char* kCreateEngineSymbol = "glateCreateOfflineEngine";

} // namespace glate::offline
