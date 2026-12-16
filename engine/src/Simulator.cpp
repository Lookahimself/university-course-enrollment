#include "Simulator.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

// ───────────────────────────── input parsing ─────────────────────────────

namespace {

struct Line {
    int no;
    std::vector<std::string> tok;
};

std::vector<Line> readLines(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open input file: " + path);
    std::vector<Line> lines;
    std::string raw;
    int no = 0;
    while (std::getline(in, raw)) {
        ++no;
        if (no == 1 && raw.size() >= 3 && static_cast<unsigned char>(raw[0]) == 0xEF) raw.erase(0, 3);  // UTF-8 BOM
        std::size_t hash = raw.find('#');
        if (hash != std::string::npos) raw.erase(hash);
        std::istringstream ss(raw);
        Line line{no, {}};
        std::string t;
        while (ss >> t) line.tok.push_back(t);
        if (!line.tok.empty()) lines.push_back(std::move(line));
    }
    return lines;
}

[[noreturn]] void fail(const Line& line, const std::string& msg) {
    throw std::runtime_error("input line " + std::to_string(line.no) + ": " + msg);
}

int toInt(const Line& line, const std::string& s, const char* what) {
    try {
        std::size_t used = 0;
        int v = std::stoi(s, &used);
        if (used != s.size()) throw std::invalid_argument(s);
        return v;
    } catch (const std::exception&) {
        fail(line, std::string("expected an integer for ") + what + ", got '" + s + "'");
    }
}

double toDouble(const Line& line, const std::string& s, const char* what) {
    try {
        std::size_t used = 0;
        double v = std::stod(s, &used);
        if (used != s.size()) throw std::invalid_argument(s);
        return v;
    } catch (const std::exception&) {
        fail(line, std::string("expected a number for ") + what + ", got '" + s + "'");
    }
}

// TimeSlot is either two tokens "start end" or one token "start-end".
// Returns how many tokens were consumed.
int parseSlot(const Line& line, std::size_t at, int& start, int& end) {
    if (at >= line.tok.size()) fail(line, "missing time slot");
    const std::string& t = line.tok[at];
    std::size_t dash = t.find('-', 1);
    if (dash != std::string::npos) {
        start = toInt(line, t.substr(0, dash), "slot start");
        end = toInt(line, t.substr(dash + 1), "slot end");
        return 1;
    }
    if (at + 1 >= line.tok.size()) fail(line, "time slot needs a start and an end");
    start = toInt(line, t, "slot start");
    end = toInt(line, line.tok[at + 1], "slot end");
    return 2;
}

void expectTokens(const Line& line, std::size_t n, const char* format) {
    if (line.tok.size() != n) fail(line, std::string("expected: ") + format);
}

// One event line (E/D/O/X/S) -> Event object. Shared by the file loader and submit().
std::unique_ptr<Event> makeEvent(const Line& l, int ts, long long seq) {
    const std::string& code = l.tok[0];
    std::unique_ptr<Event> ev;
    if (code == "E") {
        expectTokens(l, 4, "E TS SID SecID");
        ev = std::make_unique<EnrollEvent>(ts, seq, l.tok[2], l.tok[3]);
    } else if (code == "D") {
        expectTokens(l, 4, "D TS SID SecID");
        ev = std::make_unique<DropEvent>(ts, seq, l.tok[2], l.tok[3]);
    } else if (code == "O") {
        if (l.tok.size() < 6) fail(l, "expected: O TS SecID CID Capacity Start End");
        int start = 0, end = 0;
        int used = parseSlot(l, 5, start, end);
        if (l.tok.size() != 5 + static_cast<std::size_t>(used)) fail(l, "expected: O TS SecID CID Capacity Start End");
        ev = std::make_unique<OpenEvent>(ts, seq, l.tok[2], l.tok[3], toInt(l, l.tok[4], "Capacity"), start, end);
    } else if (code == "X") {
        expectTokens(l, 3, "X TS SecID");
        ev = std::make_unique<CloseEvent>(ts, seq, l.tok[2]);
    } else if (code == "S") {
        expectTokens(l, 5, "S TS SID SecID_from SecID_to");
        ev = std::make_unique<SwapEvent>(ts, seq, l.tok[2], l.tok[3], l.tok[4]);
    } else {
        fail(l, "unknown event code '" + code + "' (expected E, D, O, X or S)");
    }
    return ev;
}

}  // namespace

std::string LogRecord::str() const {
    std::string s = std::to_string(ts) + " " + action + " " + sid + " " + sec + " " + result;
    if (!reason.empty()) s += " " + reason;
    return s;
}

int Simulator::courseIndex(const std::string& cid, bool create) {
    if (const int* found = courseIx_.find(cid)) return *found;
    if (!create) return -1;
    int idx = static_cast<int>(courses_.size());
    courses_.push_back(Course{cid, kDefaultCredits, {}});
    prereq_.addVertex();
    courseIx_.put(cid, idx);
    return idx;
}

int Simulator::createSection(const std::string& secId, int course, int capacity, int start, int end) {
    int idx = static_cast<int>(sections_.size());
    Section sec;
    sec.secId = secId;
    sec.course = course;
    sec.capacity = capacity;
    sec.slot = {start, end};
    sections_.push_back(std::move(sec));
    sectionIx_.put(secId, idx);
    courses_[course].sections.push_back(idx);
    return idx;
}

int Simulator::studentIndex(const std::string& sid) const {
    const int* found = studentIx_.find(sid);
    return found ? *found : -1;
}

void Simulator::load(const std::string& path) {
    std::vector<Line> lines = readLines(path);
    std::size_t at = 0;
    auto next = [&](const char* what) -> const Line& {
        if (at >= lines.size())
            throw std::runtime_error(std::string("input ended early: expected ") + what);
        return lines[at++];
    };

    // C S
    const Line& head = next("header 'C S'");
    expectTokens(head, 2, "C S");
    int declaredCourses = toInt(head, head.tok[0], "C");
    int studentCount = toInt(head, head.tok[1], "S");

    // P + prerequisite edges
    const Line& pLine = next("prerequisite count P");
    expectTokens(pLine, 1, "P");
    int p = toInt(pLine, pLine.tok[0], "P");
    for (int i = 0; i < p; ++i) {
        const Line& l = next("prerequisite line 'u v'");
        expectTokens(l, 2, "u v   (u is a prerequisite of v)");
        int u = courseIndex(l.tok[0], true);
        int v = courseIndex(l.tok[1], true);
        prereq_.addEdge(u, v);
    }

    // CS + sections
    const Line& csLine = next("section count CS");
    expectTokens(csLine, 1, "CS");
    int cs = toInt(csLine, csLine.tok[0], "CS");
    for (int i = 0; i < cs; ++i) {
        const Line& l = next("section line");
        if (l.tok.size() < 4) fail(l, "expected: SecID CID Capacity Start End");
        int start = 0, end = 0;
        int used = parseSlot(l, 3, start, end);
        if (l.tok.size() != 3 + static_cast<std::size_t>(used)) fail(l, "expected: SecID CID Capacity Start End");
        int capacity = toInt(l, l.tok[2], "Capacity");
        if (capacity < 0) fail(l, "capacity cannot be negative");
        if (start >= end) fail(l, "time slot start must be before its end");
        if (sectionIx_.contains(l.tok[0])) fail(l, "duplicate section " + l.tok[0]);
        createSection(l.tok[0], courseIndex(l.tok[1], true), capacity, start, end);
    }

    // S student lines
    for (int i = 0; i < studentCount; ++i) {
        const Line& l = next("student line");
        if (l.tok.size() < 5) fail(l, "expected: SID Level GPA MaxCredits K c1 ... cK");
        Student st;
        st.sid = l.tok[0];
        if (!parseLevel(l.tok[1], st.level)) fail(l, "unknown level '" + l.tok[1] + "'");
        st.gpa = toDouble(l, l.tok[2], "GPA");
        st.maxCredits = toInt(l, l.tok[3], "MaxCredits");
        int k = toInt(l, l.tok[4], "K");
        if (k < 0 || l.tok.size() != 5 + static_cast<std::size_t>(k))
            fail(l, "K says " + l.tok[4] + " completed courses but the line lists " +
                        std::to_string(l.tok.size() - 5));
        for (int j = 0; j < k; ++j) st.completed.insert(courseIndex(l.tok[5 + j], true));
        if (studentIx_.contains(st.sid)) fail(l, "duplicate student " + st.sid);
        studentIx_.put(st.sid, static_cast<int>(students_.size()));
        students_.push_back(std::move(st));
    }

    // M + events
    const Line& mLine = next("event count M");
    expectTokens(mLine, 1, "M");
    int m = toInt(mLine, mLine.tok[0], "M");
    for (int i = 0; i < m; ++i) {
        const Line& l = next("event line");
        if (l.tok.size() < 2) fail(l, "event line too short");
        int ts = toInt(l, l.tok[1], "TS");
        if (ts < 1) fail(l, "timesteps start at 1");
        std::unique_ptr<Event> ev = makeEvent(l, ts, static_cast<long long>(events_.size()));
        lastTs_ = std::max(lastTs_, ts);
        queue_.push(ev.get());
        events_.push_back(std::move(ev));
    }

    if (at < lines.size())
        warnings_.push_back(std::to_string(lines.size() - at) + " extra line(s) after the events were ignored");
    if (declaredCourses != static_cast<int>(courses_.size()))
        warnings_.push_back("header declares " + std::to_string(declaredCourses) + " courses but " +
                            std::to_string(courses_.size()) + " distinct course IDs appear");
    std::vector<int> cycle;
    if (prereq_.findCycle(cycle)) {
        std::string path;
        for (int c : cycle) path += courses_[c].cid + " -> ";
        path += courses_[cycle.front()].cid;
        warnings_.push_back("prerequisite cycle " + path + ": nobody can ever take these courses");
    }
}

// ───────────────────────────── core operations ─────────────────────────────

void Simulator::record(int ts, const std::string& action, const std::string& sid, const std::string& sec,
                       const std::string& result, const std::string& reason, int waited) {
    log_.push_back(LogRecord{ts, action, sid, sec, result, reason, waited});
}

void Simulator::countRejection(const std::string& reason) {
    if (reason == "Prereq") ++stats_.prereq;
    else if (reason == "Conflict") ++stats_.timeConflict;
    else if (reason == "Credits") ++stats_.credits;
    else if (reason == "Duplicate") ++stats_.duplicate;
    else if (reason == "Closed") ++stats_.closed;
    else if (reason == "Full") ++stats_.full;
    else if (reason == "Unknown") ++stats_.unknown;
    else ++stats_.other;
}

// Checks 1-3 of the mandated order (Prereq -> Conflict -> Credits). Capacity is
// checked by the caller. `excludeSection` is treated as already released (swap).
std::string Simulator::eligibility(int s, int k, int excludeSection) const {
    const Student& st = students_[s];
    const Section& sec = sections_[k];
    for (int u : prereq_.prerequisitesOf(sec.course))
        if (!st.completed.contains(u)) return "Prereq";
    if (st.schedule.findOverlap(sec.slot.start, sec.slot.end, excludeSection) != -1) return "Conflict";
    int credits = st.credits + courses_[sec.course].credits;
    if (excludeSection >= 0) credits -= courses_[sections_[excludeSection].course].credits;
    if (credits > st.maxCredits) return "Credits";
    return "";
}

void Simulator::enrollInto(int s, int k) {
    Student& st = students_[s];
    Section& sec = sections_[k];
    sec.roster.insert(st.sid);
    st.schedule.insert({sec.slot.start, sec.slot.end, k});
    st.credits += courses_[sec.course].credits;
    st.sectionOfCourse.put(sec.course, k);
    // A student holds at most one section per course: leave every other waitlist of it.
    for (int w : st.waitingIn.keys())
        if (sections_[w].course == sec.course) removeFromWaitlist(s, w);
}

void Simulator::unenroll(int s, int k) {
    Student& st = students_[s];
    Section& sec = sections_[k];
    sec.roster.erase(st.sid);
    st.schedule.erase(sec.slot.start, k);
    st.credits -= courses_[sec.course].credits;
    st.sectionOfCourse.erase(sec.course);
    markDirty(k);                                    // a seat opened here
    for (int w : st.waitingIn.keys()) markDirty(w);  // this student may now fit elsewhere
}

void Simulator::addToWaitlist(int s, int k, int ts) {
    const Student& st = students_[s];
    long long ticket = ++nextTicket_;
    sections_[k].waitlist.push(WaitEntry{s, levelRank(st.level), ts, st.gpa, ticket});
    sections_[k].liveTicket.put(s, ticket);
    students_[s].waitingIn.insert(k);
}

// Lazy deletion: the heap entry stays but no longer matches liveTicket.
void Simulator::removeFromWaitlist(int s, int k) {
    sections_[k].liveTicket.erase(s);
    students_[s].waitingIn.erase(k);
}

bool Simulator::popLive(int k, WaitEntry& out) {
    Section& sec = sections_[k];
    while (!sec.waitlist.empty()) {
        WaitEntry e = sec.waitlist.pop();
        const long long* live = sec.liveTicket.find(e.student);
        if (live && *live == e.ticket) {
            out = e;
            return true;
        }
    }
    return false;
}

void Simulator::markDirty(int k) {
    if (dirtySet_.insert(k)) dirty_.push_back(k);
}

// Drains the worklist. A section is (re)visited when a seat opens in it or when one
// of its waitlisted students releases a seat elsewhere (and may now fit).
void Simulator::processPromotions(int ts) {
    while (dirtyHead_ < dirty_.size()) {
        int k = dirty_[dirtyHead_++];
        dirtySet_.erase(k);
        if (!sections_[k].active) continue;
        std::vector<WaitEntry> skipped;
        WaitEntry e{};
        while (!sections_[k].full() && popLive(k, e)) {
            const Student& st = students_[e.student];
            if (st.sectionOfCourse.contains(sections_[k].course)) {  // defensive: already placed
                removeFromWaitlist(e.student, k);
                continue;
            }
            std::string why = eligibility(e.student, k, -1);
            if (!why.empty()) {
                skipped.push_back(e);
                skips_.push_back(SkipRecord{ts, st.sid, sections_[k].secId, why});
                if (why == "Prereq") ++stats_.skipPrereq;
                else if (why == "Conflict") ++stats_.skipTime;
                else ++stats_.skipCredits;
                continue;
            }
            removeFromWaitlist(e.student, k);
            enrollInto(e.student, k);
            int waited = ts - e.requestTs;
            ++stats_.promotions;
            stats_.latencySum += waited;
            stats_.latencyMax = std::max(stats_.latencyMax, waited);
            ++stats_.byLevel[e.levelRank].promoted;
            record(ts, "Promote", st.sid, sections_[k].secId, "OK", "", waited);
        }
        for (const WaitEntry& x : skipped) sections_[k].waitlist.push(x);  // keep their place
    }
    dirty_.clear();
    dirtyHead_ = 0;
}

// ───────────────────────────── event handlers ─────────────────────────────

void Simulator::enroll(int ts, const std::string& sid, const std::string& secId) {
    ++stats_.enrollRequests;
    const int* si = studentIx_.find(sid);
    const int* ki = sectionIx_.find(secId);
    if (!si || !ki) {
        ++stats_.enrollRejected;
        countRejection("Unknown");
        record(ts, "Enroll", sid, secId, "Rejected", "Unknown");
        return;
    }
    const int s = *si, k = *ki;
    Student& st = students_[s];
    LevelStats& ls = stats_.byLevel[levelRank(st.level)];
    ++ls.requests;
    auto reject = [&](const std::string& reason) {
        ++stats_.enrollRejected;
        ++ls.rejected;
        countRejection(reason);
        record(ts, "Enroll", sid, secId, "Rejected", reason);
    };

    if (!sections_[k].active) return reject("Closed");
    if (st.sectionOfCourse.contains(sections_[k].course) || sections_[k].liveTicket.contains(s))
        return reject("Duplicate");
    std::string why = eligibility(s, k, -1);
    if (!why.empty()) return reject(why);

    if (sections_[k].full()) {
        addToWaitlist(s, k, ts);
        ++stats_.enrollWaitlisted;
        ++ls.waitlisted;
        record(ts, "Enroll", sid, secId, "Waitlisted");
        return;
    }
    enrollInto(s, k);
    ++stats_.enrollOk;
    ++ls.ok;
    record(ts, "Enroll", sid, secId, "OK");
}

void Simulator::drop(int ts, const std::string& sid, const std::string& secId) {
    ++stats_.dropRequests;
    const int* si = studentIx_.find(sid);
    const int* ki = sectionIx_.find(secId);
    if (!si || !ki) {
        ++stats_.dropRejected;
        record(ts, "Drop", sid, secId, "Rejected", "Unknown");
        return;
    }
    const int s = *si, k = *ki;
    const int* held = students_[s].sectionOfCourse.find(sections_[k].course);
    if (held && *held == k) {
        unenroll(s, k);
        ++stats_.dropOk;
        record(ts, "Drop", sid, secId, "OK");
    } else if (sections_[k].liveTicket.contains(s)) {
        removeFromWaitlist(s, k);
        ++stats_.dropOk;
        record(ts, "Drop", sid, secId, "OK", "LeftWaitlist");
    } else {
        ++stats_.dropRejected;
        record(ts, "Drop", sid, secId, "Rejected", "NotEnrolled");
    }
}

void Simulator::open(int ts, const std::string& secId, const std::string& cid, int capacity, int start, int end) {
    if (capacity < 0 || start >= end) {
        record(ts, "Open", "-", secId, "Rejected", "Invalid");
        return;
    }
    const int c = courseIndex(cid, true);
    if (const int* found = sectionIx_.find(secId)) {
        const int k = *found;
        Section& sec = sections_[k];
        if (sec.active) {  // expand / shrink an open section
            if (sec.course != c || sec.slot.start != start || sec.slot.end != end) {
                record(ts, "Open", "-", secId, "Rejected", "Exists");
                return;
            }
            if (static_cast<std::size_t>(capacity) < sec.roster.size()) {
                record(ts, "Open", "-", secId, "Rejected", "Capacity");
                return;
            }
            bool grew = capacity > sec.capacity;
            sec.capacity = capacity;
            record(ts, "Open", "-", secId, "OK", "Resized");
            if (grew) markDirty(k);
            return;
        }
        // re-open a closed section (its roster and waitlist are empty)
        if (sec.course != c) {
            std::vector<int>& old = courses_[sec.course].sections;
            old.erase(std::remove(old.begin(), old.end(), k), old.end());
            courses_[c].sections.push_back(k);
            sec.course = c;
        }
        sec.capacity = capacity;
        sec.slot = {start, end};
        sec.active = true;
        ++stats_.sectionsOpened;
        record(ts, "Open", "-", secId, "OK", "Reopened");
        return;
    }
    createSection(secId, c, capacity, start, end);
    ++stats_.sectionsOpened;
    record(ts, "Open", "-", secId, "OK");
}

void Simulator::close(int ts, const std::string& secId) {
    const int* ki = sectionIx_.find(secId);
    if (!ki) {
        record(ts, "Close", "-", secId, "Rejected", "Unknown");
        return;
    }
    const int k = *ki;
    if (!sections_[k].active) {
        record(ts, "Close", "-", secId, "Rejected", "Closed");
        return;
    }
    ++stats_.sectionsClosed;
    record(ts, "Close", "-", secId, "OK");

    std::vector<std::string> enrolled = sections_[k].roster.keys();
    std::sort(enrolled.begin(), enrolled.end());
    for (const std::string& sid : enrolled) {
        unenroll(studentIndex(sid), k);
        ++stats_.closeDrops;
        record(ts, "Close", sid, secId, "OK", "Dropped");
    }
    for (int s : waitlistOrder(k)) {
        removeFromWaitlist(s, k);
        ++stats_.waitlistCancelled;
        record(ts, "Close", students_[s].sid, secId, "Rejected", "SectionClosed");
    }
    sections_[k].waitlist.clear();
    sections_[k].active = false;
}

// Atomic: every check runs against the state "as if fromId were released" before
// anything changes; the two mutations after the checks cannot fail.
void Simulator::swap(int ts, const std::string& sid, const std::string& fromId, const std::string& toId) {
    ++stats_.swapRequests;
    const std::string label = fromId + "->" + toId;
    auto reject = [&](const std::string& reason) {
        ++stats_.swapRejected;
        countRejection(reason);
        record(ts, "Swap", sid, label, "Rejected", reason);
    };
    const int* si = studentIx_.find(sid);
    const int* fi = sectionIx_.find(fromId);
    const int* ti = sectionIx_.find(toId);
    if (!si || !fi || !ti) return reject("Unknown");
    const int s = *si, f = *fi, t = *ti;
    if (f == t) return reject("Invalid");
    const Student& st = students_[s];
    const int* held = st.sectionOfCourse.find(sections_[f].course);
    if (!held || *held != f) return reject("NotEnrolled");
    if (!sections_[t].active) return reject("Closed");
    const int* other = st.sectionOfCourse.find(sections_[t].course);
    if (other && *other != f) return reject("Duplicate");
    std::string why = eligibility(s, t, f);
    if (!why.empty()) return reject(why);
    if (sections_[t].full()) return reject("Full");

    unenroll(s, f);
    if (sections_[t].liveTicket.contains(s)) removeFromWaitlist(s, t);
    enrollInto(s, t);
    ++stats_.swapOk;
    record(ts, "Swap", sid, label, "OK");
}

// ───────────────────────────── driver ─────────────────────────────

StepInfo Simulator::step() {
    StepInfo info;
    if (queue_.empty()) return info;
    info.ts = queue_.top()->ts();
    nowTs_ = info.ts;
    info.logBegin = log_.size();
    info.skipBegin = skips_.size();
    while (!queue_.empty() && queue_.top()->ts() == info.ts) {
        const Event* ev = queue_.pop();
        info.events.push_back(ev->describe());
        ev->execute(*this);
        processPromotions(info.ts);  // cascade before the next event of the same timestep
        if (checkInvariants_) checkInvariants();
    }
    info.logEnd = log_.size();
    info.skipEnd = skips_.size();
    return info;
}

std::vector<const Event*> Simulator::upcoming(std::size_t n) const {
    ds::PriorityQueue<const Event*, EventOrder> copy = queue_;
    std::vector<const Event*> out;
    while (!copy.empty() && out.size() < n) out.push_back(copy.pop());
    return out;
}

std::vector<int> Simulator::waitlistOrder(int k) const {
    const Section& sec = sections_[k];
    ds::PriorityQueue<WaitEntry, WaitPriority> copy = sec.waitlist;
    std::vector<int> out;
    while (!copy.empty()) {
        WaitEntry e = copy.pop();
        const long long* live = sec.liveTicket.find(e.student);
        if (live && *live == e.ticket) out.push_back(e.student);
    }
    return out;
}

void Simulator::checkInvariants() const {
    auto broken = [](const std::string& what) { throw std::logic_error("invariant broken: " + what); };
    std::size_t rosterTotal = 0, enrolledTotal = 0;
    for (const Section& sec : sections_) {
        rosterTotal += sec.roster.size();
        if (sec.active && sec.roster.size() > static_cast<std::size_t>(sec.capacity))
            broken(sec.secId + " is over capacity");
        if (!sec.active && (!sec.roster.empty() || !sec.liveTicket.empty()))
            broken("closed section " + sec.secId + " still has students");
    }
    for (std::size_t s = 0; s < students_.size(); ++s) {
        const Student& st = students_[s];
        int credits = 0;
        st.sectionOfCourse.forEach([&](const int& course, const int& k) {
            const Section& sec = sections_[k];
            if (sec.course != course) broken(st.sid + " course/section mismatch");
            if (!sec.roster.contains(st.sid)) broken(st.sid + " missing from roster of " + sec.secId);
            credits += courses_[course].credits;
        });
        enrolledTotal += st.sectionOfCourse.size();
        if (credits != st.credits) broken(st.sid + " credit total out of sync");
        if (st.credits > st.maxCredits) broken(st.sid + " exceeds MaxCredits");
        if (st.schedule.size() != st.sectionOfCourse.size()) broken(st.sid + " schedule size out of sync");
        std::vector<ds::Interval> ivs = st.schedule.toVector();
        for (std::size_t i = 1; i < ivs.size(); ++i)
            if (ivs[i].start < ivs[i - 1].end) broken(st.sid + " has overlapping sections");
        st.waitingIn.forEach([&](const int& k) {
            if (!sections_[k].liveTicket.contains(static_cast<int>(s))) broken(st.sid + " waitlist link broken");
            if (st.sectionOfCourse.contains(sections_[k].course))
                broken(st.sid + " waitlisted for a course already held");
        });
    }
    if (rosterTotal != enrolledTotal) broken("roster sizes do not match enrollments");
}

// ───────────────────────────── output ─────────────────────────────

namespace {

std::string pct(int part, int whole) {
    if (whole <= 0) return "  -  ";
    char buf[32];
    std::snprintf(buf, sizeof buf, "%5.1f%%", 100.0 * part / whole);
    return buf;
}

std::string pad(const std::string& s, std::size_t w) { return s.size() >= w ? s : s + std::string(w - s.size(), ' '); }
std::string padLeft(const std::string& s, std::size_t w) {
    return s.size() >= w ? s : std::string(w - s.size(), ' ') + s;
}

}  // namespace

std::string Simulator::summaryText() const {
    const Stats& st = stats_;
    std::ostringstream o;
    const std::string rule(64, '=');
    o << rule << "\n SUMMARY STATISTICS\n" << rule << "\n";

    o << "\n[1] Request Outcomes\n";
    o << "    Enroll requests ........ " << st.enrollRequests << "\n";
    o << "      Accepted (OK) ........ " << padLeft(std::to_string(st.enrollOk), 4) << "  " << pct(st.enrollOk, st.enrollRequests) << "\n";
    o << "      Waitlisted ........... " << padLeft(std::to_string(st.enrollWaitlisted), 4) << "  " << pct(st.enrollWaitlisted, st.enrollRequests) << "\n";
    o << "      Rejected ............. " << padLeft(std::to_string(st.enrollRejected), 4) << "  " << pct(st.enrollRejected, st.enrollRequests) << "\n";
    o << "    Swap requests .......... " << st.swapRequests << "  (OK " << st.swapOk << ", Rejected " << st.swapRejected << ")\n";
    o << "    Drop requests .......... " << st.dropRequests << "  (OK " << st.dropOk << ", Rejected " << st.dropRejected << ")\n";
    o << "    Sections opened/closed . " << st.sectionsOpened << " / " << st.sectionsClosed
      << "  (students dropped by closures: " << st.closeDrops << ", waitlist entries cancelled: " << st.waitlistCancelled << ")\n";

    int stillWaiting = 0;
    for (const Section& sec : sections_) stillWaiting += static_cast<int>(sec.waitingCount());
    o << "\n[2] Waitlist Latency & Churn\n";
    o << "    Promotions (churn) ..... " << st.promotions << "\n";
    char avg[32];
    if (st.promotions > 0) std::snprintf(avg, sizeof avg, "%.2f", static_cast<double>(st.latencySum) / st.promotions);
    else std::snprintf(avg, sizeof avg, "-");
    o << "    Avg time-to-enroll ..... " << avg << " timesteps\n";
    o << "    Max time-to-enroll ..... " << (st.promotions > 0 ? std::to_string(st.latencyMax) : "-") << " timesteps\n";
    o << "    Still waitlisted at end  " << stillWaiting << "\n";

    o << "\n[3] Section Utilization\n";
    o << "    " << pad("Section", 10) << pad("Course", 10) << pad("Roster/Cap", 12) << pad("Utilization", 13) << "Status\n";
    double utilSum = 0;
    int activeCount = 0;
    for (const Section& sec : sections_) {
        std::string rc = std::to_string(sec.roster.size()) + "/" + std::to_string(sec.capacity);
        std::string util = sec.capacity > 0 ? pct(static_cast<int>(sec.roster.size()), sec.capacity) : "  -  ";
        o << "    " << pad(sec.secId, 10) << pad(courses_[sec.course].cid, 10) << pad(rc, 12) << pad(util, 13)
          << (sec.active ? "open" : "closed") << "\n";
        if (sec.active && sec.capacity > 0) {
            utilSum += 100.0 * sec.roster.size() / sec.capacity;
            ++activeCount;
        }
    }
    char avgUtil[32];
    if (activeCount > 0) std::snprintf(avgUtil, sizeof avgUtil, "%.1f%%", utilSum / activeCount);
    else std::snprintf(avgUtil, sizeof avgUtil, "-");
    o << "    Average over open sections: " << avgUtil << "\n";

    o << "\n[4] Fairness & Conflicts\n";
    o << "    " << pad("Level", 11) << padLeft("Requests", 8) << padLeft("OK", 6) << padLeft("Wait", 6) << padLeft("Rej", 6)
      << padLeft("Accept%", 9) << padLeft("Promoted", 10) << padLeft("Eventual%", 11) << "\n";
    for (int r = 4; r >= 1; --r) {
        const LevelStats& ls = st.byLevel[r];
        o << "    " << pad(levelName(static_cast<Level>(r)), 11) << padLeft(std::to_string(ls.requests), 8)
          << padLeft(std::to_string(ls.ok), 6) << padLeft(std::to_string(ls.waitlisted), 6)
          << padLeft(std::to_string(ls.rejected), 6) << padLeft(pct(ls.ok, ls.requests), 9)
          << padLeft(std::to_string(ls.promoted), 10) << padLeft(pct(ls.ok + ls.promoted, ls.requests), 11) << "\n";
    }
    o << "    (Accept% = OK at request time; Eventual% = OK + later promoted)\n";
    o << "    Conflicts prevented: Time " << st.timeConflict << " | Prereq " << st.prereq << " | Credits " << st.credits
      << " | Total " << (st.timeConflict + st.prereq + st.credits) << "\n";
    o << "    Other rejections   : Duplicate " << st.duplicate << " | Closed section " << st.closed << " | Full (swap) "
      << st.full << " | Unknown ID " << st.unknown << " | Other " << st.other << "\n";
    o << "    Promotion skips    : Time " << st.skipTime << " | Credits " << st.skipCredits << " | Prereq "
      << st.skipPrereq << "\n";
    if (!warnings_.empty()) {
        o << "\n[!] Input warnings\n";
        for (const std::string& w : warnings_) o << "    - " << w << "\n";
    }
    return o.str();
}

void Simulator::writeOutput(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write output file: " + path);
    for (const LogRecord& r : log_) out << r.str() << "\n";
    out << "\n" << summaryText();
}

// Live mode (web portal): parse one event line and queue it. It may not be in the past.
void Simulator::submit(const std::string& eventLine) {
    Line l{0, {}};
    std::istringstream ss(eventLine);
    std::string t;
    while (ss >> t) l.tok.push_back(t);
    if (l.tok.size() < 2) fail(l, "event line too short");
    int ts = toInt(l, l.tok[1], "TS");
    if (ts < 1 || ts <= nowTs_) fail(l, "timestep " + std::to_string(ts) + " is already in the past");
    std::unique_ptr<Event> ev = makeEvent(l, ts, static_cast<long long>(events_.size()));
    lastTs_ = std::max(lastTs_, ts);
    queue_.push(ev.get());
    events_.push_back(std::move(ev));
}
