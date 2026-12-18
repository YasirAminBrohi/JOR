#include "DuoSound/RoutingSession.h"
namespace duosound {
namespace {
constexpr std::array<PlaybackRole, 3> roles{PlaybackRole::Console, PlaybackRole::Multimedia, PlaybackRole::Communications};
}
bool RoutingSession::begin(const QString& target, QString& error) {
    if (target.isEmpty()) { error="A primary playback endpoint is required."; return false; }
    RoutingSnapshot existing; bool present=false;
    if (!journal_.load(existing,present,error)) return false;
    if (present) { error="A previous audio routing session requires recovery first."; return false; }
    RoutingSnapshot snapshot; snapshot.target=target;
    for (size_t i=0;i<roles.size();++i) {
        if (!backend_.current(roles[i],snapshot.original[i],error) || snapshot.original[i].isEmpty()) { if(error.isEmpty())error="Could not read a Windows default output."; return false; }
    }
    if (!journal_.save(snapshot,error)) return false;
    for (const auto role: roles) {
        if (!backend_.set(role,target,error)) {
            const QString failure=error; QString rollbackError;
            if (!restore(rollbackError)) error=failure+" Rollback incomplete: "+rollbackError;
            else error=failure;
            return false;
        }
    }
    return true;
}
bool RoutingSession::restore(QString& error) {
    RoutingSnapshot snapshot; bool present=false;
    if (!journal_.load(snapshot,present,error)) return false;
    if (!present) return true;
    bool success=true; QString errors;
    for (size_t i=0;i<roles.size();++i) {
        QString current, detail;
        if (!backend_.current(roles[i],current,detail)) { success=false; errors+=detail+" "; continue; }
        // Respect a default changed by the user or another program after JOR started.
        if (current==snapshot.target && current!=snapshot.original[i] && !backend_.set(roles[i],snapshot.original[i],detail)) { success=false; errors+=detail+" "; }
    }
    if (!success) { error=errors.trimmed(); return false; }
    return journal_.clear(error);
}
}
