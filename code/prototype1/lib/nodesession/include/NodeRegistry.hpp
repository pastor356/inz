#pragma once
#include "IConnectionHandler.hpp"
#include "IDataAccessor.hpp"
#include <unordered_map>
#include <mutex>


class NodeRegistry {
    std::unordered_map<uint16_t, SessionConfig> registry;
    mutable std::mutex mut;

public:
    bool isEmpty(SessionConfig const& config) const;

    SessionConfig findSession(const uint16_t sessionId) const;
    SessionConfig removeSession(const uint16_t sessionId);
    void addSession(const uint16_t sessionId, SessionConfig const& config);
};

