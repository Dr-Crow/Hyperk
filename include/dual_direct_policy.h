// Local opt-in dual-network profile. Independent, wrap-safe retry timer.
#pragma once
#include <stdint.h>
namespace DualDirect {
enum class Link : uint8_t { None, Ethernet, WiFi };

// For ordinary contiguous IPv4 netmasks, two prefixes overlap if their
// common prefix contains both addresses. A zero mask is treated as unknown.
constexpr bool overlaps(uint32_t first, uint32_t firstMask, uint32_t second, uint32_t secondMask) {
    const uint32_t common = firstMask & secondMask;
    return common == 0 || (first & common) == (second & common);
}

class StreamPolicy {
    Link preferred;
    bool fallback;
    uint32_t returnDelay;
    Link active = Link::None;
    bool preferredSeen = false;
    uint32_t preferredSince = 0;
public:
    constexpr StreamPolicy(Link first, bool allowFallback, uint32_t delay)
        : preferred(first), fallback(allowFallback), returnDelay(delay) {}

    void addressChanged(Link link) { if (link == preferred) preferredSeen = false; }

    Link select(uint32_t now, bool ethernet, bool wifi) {
        const bool preferredReady = preferred == Link::Ethernet ? ethernet : wifi;
        const Link secondary = preferred == Link::Ethernet ? Link::WiFi : Link::Ethernet;
        const bool secondaryReady = preferred == Link::Ethernet ? wifi : ethernet;
        if (preferredReady && !preferredSeen) {
            preferredSeen = true;
            preferredSince = now;
        } else if (!preferredReady) {
            preferredSeen = false;
        }
        if (active == preferred && preferredReady) return active;
        if (active == secondary && secondaryReady && fallback) {
            // A returning primary must stay usable before preempting a live secondary.
            if (preferredReady && uint32_t(now - preferredSince) >= returnDelay)
                active = preferred;
            return active;
        }
        // On startup or active-link loss, use any permitted ready link immediately.
        active = preferredReady ? preferred : (fallback && secondaryReady ? secondary : Link::None);
        return active;
    }
};

class Retry {
    uint32_t last = 0;
    bool attempted = false;
public:
    bool due(uint32_t now, uint32_t interval) {
        if (!attempted || static_cast<uint32_t>(now - last) >= interval) {
            attempted = true; last = now; return true;
        }
        return false;
    }
    void reset() { attempted = false; }
};
}
