#include "UI.h"

#include <algorithm>
#include <cstdio>
#include <iostream>

namespace {

constexpr std::size_t W = 84;  // inner content width

const char* RESET = "\x1b[0m";
const char* BOLD = "\x1b[1m";
const char* DIM = "\x1b[2m";
const char* GREEN = "\x1b[38;5;78m";
const char* AMBER = "\x1b[38;5;75m";   // waitlist: sky blue
const char* RED = "\x1b[38;5;203m";
const char* VIOLET = "\x1b[38;5;178m";  // promotion: Horus gold
const char* CYAN = "\x1b[38;5;178m";    // headings: Horus gold
const char* GREY = "\x1b[38;5;244m";

// Visible width: skips ANSI escapes, counts UTF-8 code points.
std::size_t visibleLen(const std::string& s) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\x1b') {
            while (i < s.size() && s[i] != 'm') ++i;
            continue;
        }
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) ++n;
    }
    return n;
}

// Pads or truncates to exactly `w` visible columns, keeping escapes intact.
std::string fit(const std::string& s, std::size_t w) {
    std::size_t len = visibleLen(s);
    if (len <= w) return s + std::string(w - len, ' ');
    std::string out;
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\x1b') {
            std::size_t j = i;
            while (j < s.size() && s[j] != 'm') ++j;
            out += s.substr(i, j - i + 1);
            i = j;
            continue;
        }
        bool lead = (static_cast<unsigned char>(s[i]) & 0xC0) != 0x80;
        if (lead && n == w - 1) break;
        if (lead) ++n;
        out += s[i];
    }
    return out + "…" + (s.find('\x1b') != std::string::npos ? RESET : "");
}

std::string repeat(const std::string& unit, std::size_t n) {
    std::string out;
    for (std::size_t i = 0; i < n; ++i) out += unit;
    return out;
}

std::string padTo(const std::string& s, std::size_t w) { return fit(s, std::max(w, visibleLen(s))); }

}  // namespace

std::string UI::c(const char* code) const { return opt_.color ? code : ""; }

std::string UI::top(const std::string& title, const std::string& right) const {
    std::size_t used = 3 + visibleLen(title) + 1 + 1 + visibleLen(right) + 3;
    std::size_t fill = W + 4 > used ? W + 4 - used : 1;
    return c(GREY) + "╭─ " + c(RESET) + title + " " + c(GREY) + repeat("─", fill) + c(RESET) + " " + right + c(GREY) +
           " ─╮" + c(RESET) + "\n";
}

std::string UI::sep(const std::string& title) const {
    std::size_t fill = W + 4 - 3 - visibleLen(title) - 1 - 1;
    return c(GREY) + "├─ " + c(RESET) + c(BOLD) + title + c(RESET) + " " + c(GREY) + repeat("─", fill) + "┤" +
           c(RESET) + "\n";
}

std::string UI::row(const std::string& content) const {
    return c(GREY) + "│" + c(RESET) + " " + fit(content, W) + c(RESET) + " " + c(GREY) + "│" + c(RESET) + "\n";
}

std::string UI::bottom(const std::string& hint) const {
    std::size_t fill = W + 4 - 2 - visibleLen(hint) - 4;
    return c(GREY) + "╰" + repeat("─", fill) + "─ " + c(RESET) + hint + c(GREY) + " ─╯" + c(RESET) + "\n";
}

void UI::clear() const {
    if (opt_.color) std::cout << "\x1b[2J\x1b[H";
    else std::cout << "\n";
}

UIAction UI::prompt() const {
    std::string line;
    if (!std::getline(std::cin, line)) return UIAction::RunToEnd;
    if (!line.empty() && (line[0] == 'q' || line[0] == 'Q')) return UIAction::Quit;
    if (!line.empty() && (line[0] == 'a' || line[0] == 'A')) return UIAction::RunToEnd;
    return UIAction::Next;
}

UIAction UI::intro(const Simulator& sim, const std::string& inputPath) {
    clear();
    std::string out;
    out += top(c(BOLD) + c(CYAN) + "HORUS UNIVERSITY" + c(RESET) + c(BOLD) + " · Faculty of AI · Course Enrollment Simulation" + c(RESET),
               c(GREY) + "Interactive" + c(RESET));
    out += row("Input   " + inputPath);
    out += row("Loaded  " + std::to_string(sim.courses().size()) + " courses · " + std::to_string(sim.sections().size()) +
               " sections · " + std::to_string(sim.students().size()) + " students · " +
               std::to_string(sim.totalEvents()) + " events (last timestep " + std::to_string(sim.lastTs()) + ")");
    out += sep("PREREQUISITE GRAPH");
    const auto& courses = sim.courses();
    bool any = false;
    for (std::size_t v = 0; v < courses.size(); ++v) {
        const auto& pre = sim.prereqGraph().prerequisitesOf(static_cast<int>(v));
        if (pre.empty()) continue;
        any = true;
        std::string line = c(CYAN) + courses[v].cid + c(RESET) + "  needs  ";
        for (std::size_t i = 0; i < pre.size(); ++i) line += (i ? ", " : "") + courses[pre[i]].cid;
        out += row(line);
    }
    if (!any) out += row(c(DIM) + "no prerequisites" + c(RESET));
    if (!sim.warnings().empty()) {
        out += sep("WARNINGS");
        for (const auto& w : sim.warnings()) out += row(c(AMBER) + "! " + w + c(RESET));
    }
    out += sep("LEGEND");
    out += row(c(GREEN) + "✔ OK" + c(RESET) + "   " + c(AMBER) + "◷ Waitlisted" + c(RESET) + "   " + c(RED) +
               "✖ Rejected" + c(RESET) + "   " + c(VIOLET) + "★ Auto-promotion" + c(RESET) + "   " + c(DIM) +
               "↷ passed over" + c(RESET));
    out += row("Waitlist priority: Senior > Junior > Sophomore > Freshman → earlier TS → higher GPA");
    out += bottom(c(BOLD) + "[Enter]" + c(RESET) + " start · " + c(BOLD) + "a" + c(RESET) + " run to end · " + c(BOLD) +
                  "q" + c(RESET) + " quit");
    std::cout << out << std::flush;
    return prompt();
}

UIAction UI::renderStep(const Simulator& sim, const StepInfo& step, int prevTs, int stepNo) {
    clear();
    const auto& log = sim.log();
    const auto& students = sim.students();
    const auto& courses = sim.courses();
    int promotions = 0;
    for (std::size_t i = step.logBegin; i < step.logEnd; ++i)
        if (log[i].action == "Promote") ++promotions;

    std::size_t left = sim.upcoming(static_cast<std::size_t>(-1)).size();
    std::string right = c(GREY) + "step " + std::to_string(stepNo) + " · events left " + std::to_string(left) + c(RESET);
    if (promotions > 0)
        right = c(VIOLET) + "★ " + std::to_string(promotions) + " promotion" + (promotions > 1 ? "s" : "") + c(RESET) +
                "  " + right;
    std::string out = top(c(BOLD) + c(CYAN) + "TIMESTEP " + std::to_string(step.ts) + c(RESET), right);
    if (step.ts - prevTs > 1)
        out += row(c(DIM) + "timesteps " + std::to_string(prevTs + 1) + "–" + std::to_string(step.ts - 1) +
                   " had no events" + c(RESET));

    out += sep("ACTIVITY");
    for (std::size_t i = step.logBegin; i < step.logEnd; ++i) {
        const LogRecord& r = log[i];
        std::string icon, color;
        if (r.action == "Promote") icon = "★", color = VIOLET;
        else if (r.result == "OK") icon = "✔", color = GREEN;
        else if (r.result == "Waitlisted") icon = "◷", color = AMBER;
        else icon = "✖", color = RED;
        std::string who = r.sid == "-" ? "" : r.sid + " ";
        std::string target = who + "→ " + r.sec;
        if (r.sid == "-") target = "section " + r.sec;
        if (r.action == "Swap") {
            std::size_t arrow = r.sec.find("->");
            target = who + r.sec.substr(0, arrow) + " ⇄ " + (arrow == std::string::npos ? "" : r.sec.substr(arrow + 2));
        }
        std::string what = padTo(c(BOLD) + r.action + c(RESET), 8) + " " + padTo(target, 26);
        std::string res = c(color.c_str()) + icon + " " + r.result + c(RESET);
        if (!r.reason.empty()) res += c(DIM) + " · " + r.reason + c(RESET);
        if (r.waited >= 0) res += c(DIM) + " · waited " + std::to_string(r.waited) + c(RESET);
        out += row((r.action == "Promote" ? c(VIOLET) + "▌" + c(RESET) : std::string(" ")) + " " + what + " " + res);
    }
    for (std::size_t i = step.skipBegin; i < step.skipEnd; ++i) {
        const SkipRecord& sk = sim.skips()[i];
        out += row(c(DIM) + "  ↷ " + sk.sid + " passed over for " + sk.sec + " (" + sk.reason + ")" + c(RESET));
    }

    out += sep("SECTIONS");
    const auto& sections = sim.sections();
    for (std::size_t k = 0; k < sections.size(); ++k) {
        const Section& sec = sections[k];
        std::string line = padTo(c(BOLD) + sec.secId + c(RESET), 8) + " " + padTo(courses[sec.course].cid, 8) + " ";
        if (!sec.active) {
            out += row(c(GREY) + line + "closed" + c(RESET));
            continue;
        }
        std::size_t size = sec.roster.size();
        std::size_t cells = std::min<std::size_t>(std::max(sec.capacity, 1), 12);
        std::size_t filled = sec.capacity > 0 ? (size * cells + sec.capacity - 1) / sec.capacity : 0;
        bool full = sec.full();
        std::string bar = c(full ? AMBER : GREEN) + repeat("■", filled) + c(GREY) + repeat("□", cells - filled) + c(RESET);
        line += padTo(bar, 13) + padTo(std::to_string(size) + "/" + std::to_string(sec.capacity), 7);
        line += padTo(c(DIM) + std::to_string(sec.slot.start) + "–" + std::to_string(sec.slot.end) + c(RESET), 11);
        std::vector<int> wl = sim.waitlistOrder(static_cast<int>(k));
        if (wl.empty()) {
            line += c(DIM) + "waitlist —" + c(RESET);
        } else {
            const Student& head = students[wl.front()];
            line += c(AMBER) + "waitlist " + std::to_string(wl.size()) + c(RESET) + "  head " + head.sid + " " + c(DIM) +
                    "(" + levelName(head.level) + ")" + c(RESET);
        }
        out += row(line);
    }

    out += sep("NEXT EVENTS");
    auto next = sim.upcoming(opt_.nextEvents);
    if (next.empty()) out += row(c(DIM) + "queue empty — simulation ends after this step" + c(RESET));
    for (const Event* ev : next) out += row(c(DIM) + "  " + ev->describe() + c(RESET));

    if (opt_.showStudents) {
        out += sep("STUDENTS");
        for (const Student& st : students) {
            std::size_t cells = 12;
            std::size_t filled = st.maxCredits > 0 ? std::min<std::size_t>(cells, static_cast<std::size_t>(st.credits) * cells / st.maxCredits) : 0;
            std::string line = padTo(c(BOLD) + st.sid + c(RESET), 7) + " " + padTo(levelName(st.level), 10);
            char gpa[16];
            std::snprintf(gpa, sizeof gpa, "%.2f", st.gpa);
            line += c(DIM) + "GPA " + gpa + c(RESET) + "  " + c(CYAN) + repeat("▮", filled) + c(GREY) +
                    repeat("▯", cells - filled) + c(RESET) + " " +
                    padTo(std::to_string(st.credits) + "/" + std::to_string(st.maxCredits) + " cr", 9);
            std::vector<ds::Interval> ivs = st.schedule.toVector();
            for (const auto& iv : ivs)
                line += " " + sections[iv.id].secId + c(DIM) + "[" + std::to_string(iv.start) + "–" +
                        std::to_string(iv.end) + "]" + c(RESET);
            out += row(line);
        }
    }
    out += bottom(c(BOLD) + "[Enter]" + c(RESET) + " next · " + c(BOLD) + "a" + c(RESET) + " run to end · " + c(BOLD) +
                  "q" + c(RESET) + " finish silently");
    std::cout << out << std::flush;
    return prompt();
}

void UI::finish(const Simulator& sim, const std::string& outputPath, const std::string& tracePath) {
    std::cout << "\n" << sim.summaryText() << "\n";
    std::cout << c(GREEN) << "✔ Output written to " << outputPath << c(RESET) << "\n";
    if (!tracePath.empty()) std::cout << c(GREEN) << "✔ Replay trace written to " << tracePath << c(RESET) << "\n";
}
