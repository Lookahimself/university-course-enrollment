#pragma once
// Discrete-event simulator: owns the entities, the event queue, the audit log
// and the statistics. Events call back into enroll/drop/open/close/swap.
#include <memory>
#include <string>
#include <vector>

#include "Event.h"
#include "Model.h"
#include "ds/Digraph.h"

constexpr int kDefaultCredits = 3;  // the input format carries no credit hours

struct LogRecord {
    int ts;
    std::string action, sid, sec, result, reason;
    int waited = -1;  // Promote only: timesteps spent on the waitlist
    std::string str() const;
};

// A waitlisted candidate passed over during auto-promotion.
struct SkipRecord {
    int ts;
    std::string sid, sec, reason;
};

struct LevelStats {
    int requests = 0, ok = 0, waitlisted = 0, rejected = 0, promoted = 0;
};

struct Stats {
    int enrollRequests = 0, enrollOk = 0, enrollWaitlisted = 0, enrollRejected = 0;
    int swapRequests = 0, swapOk = 0, swapRejected = 0;
    int dropRequests = 0, dropOk = 0, dropRejected = 0;
    int sectionsOpened = 0, sectionsClosed = 0, closeDrops = 0, waitlistCancelled = 0;
    int promotions = 0, latencyMax = 0;
    long long latencySum = 0;
    LevelStats byLevel[5];  // index = levelRank (1..4)
    // Rejections of enroll + swap requests by reason
    int prereq = 0, timeConflict = 0, credits = 0;
    int duplicate = 0, closed = 0, full = 0, unknown = 0, other = 0;
    // Candidates skipped during promotion
    int skipPrereq = 0, skipTime = 0, skipCredits = 0;
};

struct StepInfo {
    int ts = 0;
    std::vector<std::string> events;
    std::size_t logBegin = 0, logEnd = 0;
    std::size_t skipBegin = 0, skipEnd = 0;
};

class Simulator {
public:
    void load(const std::string& path);

    // Event handlers (called from Event::execute).
    void enroll(int ts, const std::string& sid, const std::string& secId);
    void drop(int ts, const std::string& sid, const std::string& secId);
    void open(int ts, const std::string& secId, const std::string& cid, int capacity, int start, int end);
    void close(int ts, const std::string& secId);
    void swap(int ts, const std::string& sid, const std::string& fromId, const std::string& toId);

    void submit(const std::string& eventLine);  // live mode: queue one more event line
    int now() const { return nowTs_; }          // timestep of the last processed step

    bool hasNext() const { return !queue_.empty(); }
    StepInfo step();  // all events of the next timestep + cascading promotions
    std::vector<const Event*> upcoming(std::size_t n) const;

    void setCheckInvariants(bool on) { checkInvariants_ = on; }
    void checkInvariants() const;  // throws std::logic_error

    void writeOutput(const std::string& path) const;
    std::string summaryText() const;

    const std::vector<Student>& students() const { return students_; }
    const std::vector<Course>& courses() const { return courses_; }
    const std::vector<Section>& sections() const { return sections_; }
    const std::vector<LogRecord>& log() const { return log_; }
    const std::vector<SkipRecord>& skips() const { return skips_; }
    const std::vector<std::string>& warnings() const { return warnings_; }
    const Stats& stats() const { return stats_; }
    const ds::Digraph& prereqGraph() const { return prereq_; }
    std::size_t totalEvents() const { return events_.size(); }
    int lastTs() const { return lastTs_; }

    std::vector<int> waitlistOrder(int section) const;  // student indices, priority order
    int studentIndex(const std::string& sid) const;

private:
    int courseIndex(const std::string& cid, bool create);
    int createSection(const std::string& secId, int course, int capacity, int start, int end);

    std::string eligibility(int student, int section, int excludeSection) const;
    void enrollInto(int student, int section);
    void unenroll(int student, int section);
    void addToWaitlist(int student, int section, int ts);
    void removeFromWaitlist(int student, int section);
    bool popLive(int section, WaitEntry& out);
    void markDirty(int section);
    void processPromotions(int ts);

    void record(int ts, const std::string& action, const std::string& sid, const std::string& sec,
                const std::string& result, const std::string& reason = "", int waited = -1);
    void countRejection(const std::string& reason);

    std::vector<Student> students_;
    std::vector<Course> courses_;
    std::vector<Section> sections_;
    ds::HashMap<std::string, int> studentIx_, courseIx_, sectionIx_;
    ds::Digraph prereq_;

    std::vector<std::unique_ptr<Event>> events_;
    ds::PriorityQueue<const Event*, EventOrder> queue_;

    std::vector<LogRecord> log_;
    std::vector<SkipRecord> skips_;
    std::vector<std::string> warnings_;
    Stats stats_;

    // Promotion worklist: sections that may now be able to promote someone.
    std::vector<int> dirty_;
    std::size_t dirtyHead_ = 0;
    ds::HashSet<int> dirtySet_;

    long long nextTicket_ = 0;
    int lastTs_ = 0;
    int nowTs_ = 0;
    bool checkInvariants_ = false;
};
