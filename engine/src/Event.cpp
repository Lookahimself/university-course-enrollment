#include "Event.h"

#include <utility>

#include "Simulator.h"

EnrollEvent::EnrollEvent(int ts, long long seq, std::string sid, std::string sec)
    : Event(ts, seq), sid_(std::move(sid)), sec_(std::move(sec)) {}
std::string EnrollEvent::describe() const { return "E " + std::to_string(ts_) + " " + sid_ + " " + sec_; }
void EnrollEvent::execute(Simulator& sim) const { sim.enroll(ts_, sid_, sec_); }

DropEvent::DropEvent(int ts, long long seq, std::string sid, std::string sec)
    : Event(ts, seq), sid_(std::move(sid)), sec_(std::move(sec)) {}
std::string DropEvent::describe() const { return "D " + std::to_string(ts_) + " " + sid_ + " " + sec_; }
void DropEvent::execute(Simulator& sim) const { sim.drop(ts_, sid_, sec_); }

OpenEvent::OpenEvent(int ts, long long seq, std::string sec, std::string cid, int capacity, int start, int end)
    : Event(ts, seq), sec_(std::move(sec)), cid_(std::move(cid)), capacity_(capacity), start_(start), end_(end) {}
std::string OpenEvent::describe() const {
    return "O " + std::to_string(ts_) + " " + sec_ + " " + cid_ + " " + std::to_string(capacity_) + " " +
           std::to_string(start_) + " " + std::to_string(end_);
}
void OpenEvent::execute(Simulator& sim) const { sim.open(ts_, sec_, cid_, capacity_, start_, end_); }

CloseEvent::CloseEvent(int ts, long long seq, std::string sec) : Event(ts, seq), sec_(std::move(sec)) {}
std::string CloseEvent::describe() const { return "X " + std::to_string(ts_) + " " + sec_; }
void CloseEvent::execute(Simulator& sim) const { sim.close(ts_, sec_); }

SwapEvent::SwapEvent(int ts, long long seq, std::string sid, std::string from, std::string to)
    : Event(ts, seq), sid_(std::move(sid)), from_(std::move(from)), to_(std::move(to)) {}
std::string SwapEvent::describe() const {
    return "S " + std::to_string(ts_) + " " + sid_ + " " + from_ + " " + to_;
}
void SwapEvent::execute(Simulator& sim) const { sim.swap(ts_, sid_, from_, to_); }
