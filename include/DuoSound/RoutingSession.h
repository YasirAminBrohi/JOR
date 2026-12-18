#pragma once
#include <QString>
#include <array>

namespace duosound {
// A platform adapter must address stable endpoint IDs for all three Windows roles.
enum class PlaybackRole { Console, Multimedia, Communications };
struct RoutingSnapshot { QString target; std::array<QString, 3> original; };
class DefaultEndpointBackend {
public:
    virtual ~DefaultEndpointBackend() = default;
    virtual bool current(PlaybackRole role, QString& endpoint, QString& error) = 0;
    virtual bool set(PlaybackRole role, const QString& endpoint, QString& error) = 0;
};
class RoutingJournal {
public:
    virtual ~RoutingJournal() = default;
    // save must durably record the complete snapshot before the first change.
    virtual bool save(const RoutingSnapshot& snapshot, QString& error) = 0;
    virtual bool load(RoutingSnapshot& snapshot, bool& present, QString& error) = 0;
    virtual bool clear(QString& error) = 0;
};
class RoutingSession {
public:
    RoutingSession(DefaultEndpointBackend& backend, RoutingJournal& journal) : backend_(backend), journal_(journal) {}
    bool begin(const QString& target, QString& error);
    bool restore(QString& error);
private:
    DefaultEndpointBackend& backend_;
    RoutingJournal& journal_;
};
}
