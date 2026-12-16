// WebAssembly bridge: the browser portal drives the very same Simulator as the CLI.
// Every function returns JSON (or plain text) through one reusable buffer.
#include <emscripten/emscripten.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

#include "Simulator.h"
#include "Trace.h"

namespace {

std::unique_ptr<Simulator> sim;
std::unique_ptr<TraceRecorder> rec;
std::string buf;

const char* out(std::string s) {
    buf = std::move(s);
    return buf.c_str();
}

std::string q(const std::string& s) {
    std::string r = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') r += '\\';
        if (c == '\n') { r += "\\n"; continue; }
        r += c;
    }
    return r + "\"";
}

std::string err(const std::string& msg) { return "{\"error\":" + q(msg) + "}"; }

int sectionIndex(const std::string& id) {
    const auto& secs = sim->sections();
    for (std::size_t k = 0; k < secs.size(); ++k)
        if (secs[k].secId == id) return static_cast<int>(k);
    return -1;
}

}  // namespace

extern "C" {

// Load an input file's text. Returns {"ok":true} or {"error":...}.
EMSCRIPTEN_KEEPALIVE const char* sim_load(const char* text, const char* name) {
    try {
        { std::ofstream f("/input.txt"); f << text; }
        auto s = std::make_unique<Simulator>();
        s->load("/input.txt");
        s->setCheckInvariants(true);
        auto r = std::make_unique<TraceRecorder>();
        r->begin(*s, name);
        sim = std::move(s);
        rec = std::move(r);
        return out("{\"ok\":true}");
    } catch (const std::exception& e) {
        return out(err(e.what()));
    }
}

// {"meta":...,"courses":...,"students":...} of the loaded run.
EMSCRIPTEN_KEEPALIVE const char* sim_header() { return out(sim ? "{" + rec->header() + "}" : err("nothing loaded")); }

// Current state as a frame (ts 0 before any step).
EMSCRIPTEN_KEEPALIVE const char* sim_frame() { return out(sim ? rec->lastFrame() : err("nothing loaded")); }

EMSCRIPTEN_KEEPALIVE int sim_has_next() { return sim && sim->hasNext() ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE int sim_now() { return sim ? sim->now() : 0; }

// Process the next timestep; returns its frame.
EMSCRIPTEN_KEEPALIVE const char* sim_step() {
    if (!sim) return out(err("nothing loaded"));
    try {
        StepInfo st = sim->step();
        rec->frame(*sim, st);
        return out(rec->lastFrame());
    } catch (const std::exception& e) {
        return out(err(std::string("invariant broken: ") + e.what()));
    }
}

// Queue one event line ("E 12 H2402 PHY101A") for live mode.
EMSCRIPTEN_KEEPALIVE const char* sim_submit(const char* line) {
    if (!sim) return out(err("nothing loaded"));
    try {
        sim->submit(line);
        return out("{\"ok\":true}");
    } catch (const std::exception& e) {
        return out(err(e.what()));
    }
}

// The four checks of an enroll request, evaluated without changing anything:
// prerequisites -> time conflict -> credit limit -> seats.
EMSCRIPTEN_KEEPALIVE const char* sim_explain(const char* sidC, const char* secC) {
    if (!sim) return out(err("nothing loaded"));
    int s = sim->studentIndex(sidC);
    int k = sectionIndex(secC);
    if (s < 0 || k < 0) return out(err("unknown student or section"));
    const Student& st = sim->students()[s];
    const Section& sec = sim->sections()[k];
    const auto& courses = sim->courses();
    std::string missing = "[";
    bool first = true;
    for (int u : sim->prereqGraph().prerequisitesOf(sec.course))
        if (!st.completed.contains(u)) {
            missing += std::string(first ? "" : ",") + q(courses[u].cid);
            first = false;
        }
    missing += "]";
    int clash = st.schedule.findOverlap(sec.slot.start, sec.slot.end, -1);
    const int* heldPtr = st.sectionOfCourse.find(sec.course);
    int held = heldPtr ? *heldPtr : -1;
    int free = sec.capacity - static_cast<int>(sec.roster.size());
    std::vector<int> wl = sim->waitlistOrder(k);
    return out("{\"active\":" + std::string(sec.active ? "true" : "false") +
               ",\"enrolled\":" + (sec.roster.contains(st.sid) ? "true" : "false") +
               ",\"waiting\":" + (st.waitingIn.contains(k) ? "true" : "false") +
               ",\"sameCourse\":" + (held >= 0 ? q(sim->sections()[held].secId) : "null") +
               ",\"missing\":" + missing +
               ",\"clash\":" + (clash >= 0 ? q(sim->sections()[clash].secId) : "null") +
               ",\"credits\":{\"have\":" + std::to_string(st.credits) + ",\"add\":" +
               std::to_string(courses[sec.course].credits) + ",\"max\":" + std::to_string(st.maxCredits) + "}" +
               ",\"seats\":{\"free\":" + std::to_string(free) + ",\"capacity\":" + std::to_string(sec.capacity) +
               ",\"queue\":" + std::to_string(wl.size()) + "}}");
}

// output.txt exactly as the CLI writes it.
EMSCRIPTEN_KEEPALIVE const char* sim_output() {
    if (!sim) return out("");
    sim->writeOutput("/output.txt");
    std::ifstream f("/output.txt");
    std::stringstream ss;
    ss << f.rdbuf();
    return out(ss.str());
}

}  // extern "C"
