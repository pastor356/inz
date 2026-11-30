#include "NodeRegistry.hpp"


bool NodeRegistry::isEmpty(SessionConfig const& config) const {
    return config.authData.login.empty() && config.topic.empty();
}

SessionConfig NodeRegistry::findSession(const uint16_t sessionId) const {
    std::lock_guard<std::mutex> lock(mut);
    auto it = registry.find(sessionId);
    if (it == registry.end()) {
        return SessionConfig{};
    }
    return it->second;
}

SessionConfig NodeRegistry::removeSession(const uint16_t sessionId) {
    std::lock_guard<std::mutex> lock(mut);
    auto it = registry.find(sessionId);
    if (it == registry.end()) {
        return SessionConfig{};
    }
    SessionConfig cfg = std::move(it->second);
    registry.erase(it);
    return cfg;
}

void NodeRegistry::addSession(const uint16_t sessionId, SessionConfig const& config) {
    std::lock_guard<std::mutex> lock(mut);
    registry[sessionId] = config; 
}

