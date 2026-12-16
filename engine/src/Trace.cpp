#include "Trace.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace {

std::string q(const std::string& s) {
    std::string out = "\"";
    for (char ch : s) {
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", ch);
                    out += buf;
                } else {
                    out += ch;
                }
        }
    }
    return out + "\"";
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4g", v);
    return buf;
}

template <typename T, typename F>
std::string arr(const std::vector<T>& items, F each) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) out += (i ? "," : "") + each(items[i]);
    return out + "]";
}

std::string statsJson(const Stats& st) {
    std::string levels = "{";
    for (int r = 4; r >= 1; --r) {
        const LevelStats& ls = st.byLevel[r];
        levels += std::string(r == 4 ? "" : ",") + q(levelName(static_cast<Level>(r))) + ":{\"requests\":" +
                  std::to_string(ls.requests) + ",\"ok\":" + std::to_string(ls.ok) + ",\"waitlisted\":" +
                  std::to_string(ls.waitlisted) + ",\"rejected\":" + std::to_string(ls.rejected) +
                  ",\"promoted\":" + std::to_string(ls.promoted) + "}";
    }
    levels += "}";
    return "{\"enroll\":{\"requests\":" + std::to_string(st.enrollRequests) + ",\"ok\":" + std::to_string(st.enrollOk) +
           ",\"waitlisted\":" + std::to_string(st.enrollWaitlisted) + ",\"rejected\":" + std::to_string(st.enrollRejected) +
           "},\"swap\":{\"requests\":" + std::to_string(st.swapRequests) + ",\"ok\":" + std::to_string(st.swapOk) +
           ",\"rejected\":" + std::to_string(st.swapRejected) + "},\"drop\":{\"requests\":" +
           std::to_string(st.dropRequests) + ",\"ok\":" + std::to_string(st.dropOk) + ",\"rejected\":" +
           std::to_string(st.dropRejected) + "},\"sectionsOpened\":" + std::to_string(st.sectionsOpened) +
           ",\"sectionsClosed\":" + std::to_string(st.sectionsClosed) + ",\"closeDrops\":" +
           std::to_string(st.closeDrops) + ",\"promotions\":" + std::to_string(st.promotions) + ",\"latencySum\":" +
           std::to_string(st.latencySum) + ",\"latencyMax\":" + std::to_string(st.latencyMax) +
           ",\"conflicts\":{\"time\":" + std::to_string(st.timeConflict) + ",\"prereq\":" + std::to_string(st.prereq) +
           ",\"credits\":" + std::to_string(st.credits) + "},\"otherRejections\":{\"duplicate\":" +
           std::to_string(st.duplicate) + ",\"closed\":" + std::to_string(st.closed) + ",\"full\":" +
           std::to_string(st.full) + ",\"unknown\":" + std::to_string(st.unknown) + ",\"other\":" +
           std::to_string(st.other) + "},\"skips\":{\"time\":" + std::to_string(st.skipTime) + ",\"credits\":" +
           std::to_string(st.skipCredits) + ",\"prereq\":" + std::to_string(st.skipPrereq) + "},\"byLevel\":" + levels +
           "}";
}

}  // namespace

std::string TraceRecorder::snapshot(const Simulator& sim) const {
    const auto& sections = sim.sections();
    const auto& students = sim.students();
    const auto& courses = sim.courses();
    std::string secs = "[";
    for (std::size_t k = 0; k < sections.size(); ++k) {
        const Section& sec = sections[k];
        std::vector<std::string> roster = sec.roster.keys();
        std::sort(roster.begin(), roster.end());
        std::vector<int> wl = sim.waitlistOrder(static_cast<int>(k));
        secs += std::string(k ? "," : "") + "{\"id\":" + q(sec.secId) + ",\"cid\":" + q(courses[sec.course].cid) +
                ",\"capacity\":" + std::to_string(sec.capacity) + ",\"start\":" + std::to_string(sec.slot.start) +
                ",\"end\":" + std::to_string(sec.slot.end) + ",\"active\":" + (sec.active ? "true" : "false") +
                ",\"roster\":" + arr(roster, q) + ",\"waitlist\":" +
                arr(wl, [&](int s) { return q(students[s].sid); }) + "}";
    }
    secs += "]";
    std::string studs = "[";
    for (std::size_t s = 0; s < students.size(); ++s) {
        const Student& st = students[s];
        std::vector<ds::Interval> ivs = st.schedule.toVector();
        std::vector<int> waiting = st.waitingIn.keys();
        std::sort(waiting.begin(), waiting.end());
        studs += std::string(s ? "," : "") + "{\"sid\":" + q(st.sid) + ",\"credits\":" + std::to_string(st.credits) +
                 ",\"sections\":" + arr(ivs, [&](const ds::Interval& iv) { return q(sections[iv.id].secId); }) +
                 ",\"waiting\":" + arr(waiting, [&](int k) { return q(sections[k].secId); }) + "}";
    }
    studs += "]";
    return "\"sections\":" + secs + ",\"students\":" + studs + ",\"stats\":" + statsJson(sim.stats());
}

void TraceRecorder::begin(const Simulator& sim, const std::string& inputName) {
    const auto& courses = sim.courses();
    const auto& students = sim.students();
    std::string cs = "[";
    for (std::size_t v = 0; v < courses.size(); ++v) {
        const auto& pre = sim.prereqGraph().prerequisitesOf(static_cast<int>(v));
        cs += std::string(v ? "," : "") + "{\"cid\":" + q(courses[v].cid) + ",\"credits\":" +
              std::to_string(courses[v].credits) + ",\"prereqs\":" +
              arr(pre, [&](int u) { return q(courses[u].cid); }) + "}";
    }
    cs += "]";
    std::string ss = "[";
    for (std::size_t s = 0; s < students.size(); ++s) {
        const Student& st = students[s];
        std::vector<int> done = st.completed.keys();
        std::sort(done.begin(), done.end());
        ss += std::string(s ? "," : "") + "{\"sid\":" + q(st.sid) + ",\"level\":" + q(levelName(st.level)) +
              ",\"gpa\":" + num(st.gpa) + ",\"maxCredits\":" + std::to_string(st.maxCredits) + ",\"completed\":" +
              arr(done, [&](int c) { return q(courses[c].cid); }) + "}";
    }
    ss += "]";
    header_ = "\"meta\":{\"input\":" + q(inputName) + ",\"generator\":\"enroll-sim 1.0\",\"defaultCredits\":" +
              std::to_string(kDefaultCredits) + ",\"totalEvents\":" + std::to_string(sim.totalEvents()) +
              ",\"lastTs\":" + std::to_string(sim.lastTs()) + ",\"warnings\":" + arr(sim.warnings(), q) +
              "},\"courses\":" + cs + ",\"students\":" + ss;
    frames_.push_back("{\"ts\":0,\"events\":[],\"log\":[],\"skips\":[]," + snapshot(sim) + "}");
}

void TraceRecorder::frame(const Simulator& sim, const StepInfo& step) {
    std::string logs = "[";
    for (std::size_t i = step.logBegin; i < step.logEnd; ++i) {
        const LogRecord& r = sim.log()[i];
        logs += std::string(i > step.logBegin ? "," : "") + "{\"action\":" + q(r.action) + ",\"sid\":" + q(r.sid) +
                ",\"sec\":" + q(r.sec) + ",\"result\":" + q(r.result) + ",\"reason\":" + q(r.reason) +
                (r.waited >= 0 ? ",\"waited\":" + std::to_string(r.waited) : "") + ",\"text\":" + q(r.str()) + "}";
    }
    logs += "]";
    std::string skips = "[";
    for (std::size_t i = step.skipBegin; i < step.skipEnd; ++i) {
        const SkipRecord& sk = sim.skips()[i];
        skips += std::string(i > step.skipBegin ? "," : "") + "{\"sid\":" + q(sk.sid) + ",\"sec\":" + q(sk.sec) +
                 ",\"reason\":" + q(sk.reason) + "}";
    }
    skips += "]";
    frames_.push_back("{\"ts\":" + std::to_string(step.ts) + ",\"events\":" + arr(step.events, q) + ",\"log\":" + logs +
                      ",\"skips\":" + skips + "," + snapshot(sim) + "}");
}

void TraceRecorder::write(const Simulator& sim, const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write trace file: " + path);
    out << "{" << header_ << ",\"frames\":[\n";
    for (std::size_t i = 0; i < frames_.size(); ++i) out << (i ? ",\n" : "") << frames_[i];
    out << "\n],\"summaryText\":" << q(sim.summaryText()) << "}\n";
}
