#pragma once
// Event hierarchy: one abstract base, one subclass per event code (E, D, O, X, S).
#include <string>

class Simulator;

class Event {
public:
    Event(int ts, long long seq) : ts_(ts), seq_(seq) {}
    virtual ~Event() = default;

    int ts() const { return ts_; }
    long long seq() const { return seq_; }  // position in the input file (tie-break)

    virtual char code() const = 0;
    virtual std::string describe() const = 0;  // the event as an input line
    virtual void execute(Simulator& sim) const = 0;

protected:
    int ts_;
    long long seq_;
};

class EnrollEvent final : public Event {
public:
    EnrollEvent(int ts, long long seq, std::string sid, std::string sec);
    char code() const override { return 'E'; }
    std::string describe() const override;
    void execute(Simulator& sim) const override;

private:
    std::string sid_, sec_;
};

class DropEvent final : public Event {
public:
    DropEvent(int ts, long long seq, std::string sid, std::string sec);
    char code() const override { return 'D'; }
    std::string describe() const override;
    void execute(Simulator& sim) const override;

private:
    std::string sid_, sec_;
};

class OpenEvent final : public Event {
public:
    OpenEvent(int ts, long long seq, std::string sec, std::string cid, int capacity, int start, int end);
    char code() const override { return 'O'; }
    std::string describe() const override;
    void execute(Simulator& sim) const override;

private:
    std::string sec_, cid_;
    int capacity_, start_, end_;
};

class CloseEvent final : public Event {
public:
    CloseEvent(int ts, long long seq, std::string sec);
    char code() const override { return 'X'; }
    std::string describe() const override;
    void execute(Simulator& sim) const override;

private:
    std::string sec_;
};

class SwapEvent final : public Event {
public:
    SwapEvent(int ts, long long seq, std::string sid, std::string from, std::string to);
    char code() const override { return 'S'; }
    std::string describe() const override;
    void execute(Simulator& sim) const override;

private:
    std::string sid_, from_, to_;
};

// Event queue order: earlier timestep first, then input-file order.
struct EventOrder {
    bool operator()(const Event* a, const Event* b) const {
        if (a->ts() != b->ts()) return a->ts() < b->ts();
        return a->seq() < b->seq();
    }
};
