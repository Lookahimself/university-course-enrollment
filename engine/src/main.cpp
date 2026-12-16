// University Course Enrollment System — discrete-event simulation.
// Usage: enroll <input.txt> [-o output.txt] [-m interactive|silent] [-t trace.json]
//                           [-n N] [--students] [--no-color] [--check]
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

#include "Simulator.h"
#include "Trace.h"
#include "UI.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
static bool prepareConsole() {
    SetConsoleOutputCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (!GetConsoleMode(h, &mode)) return false;
    return SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}
#else
#include <unistd.h>
static bool prepareConsole() { return isatty(STDOUT_FILENO) != 0; }
#endif

namespace {

void usage() {
    std::cout << "Usage: enroll <input.txt> [options]\n"
                 "  -o, --output FILE     output log + summary (default: output.txt)\n"
                 "  -m, --mode MODE       interactive | silent (asked when omitted)\n"
                 "  -t, --trace FILE      also write a JSON replay for the web dashboard\n"
                 "  -n, --next N          upcoming events shown per step (default 5)\n"
                 "  -s, --students        show the per-student snapshot in interactive mode\n"
                 "      --no-color        plain output\n"
                 "      --check           verify data-structure invariants after every event\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string input, output = "output.txt", trace, mode;
    UIOptions uiOpt;
    bool check = false, forceColor = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&](const char* name) -> std::string {
            if (i + 1 >= argc) throw std::runtime_error(std::string("missing value after ") + name);
            return argv[++i];
        };
        try {
            if (a == "-h" || a == "--help") { usage(); return 0; }
            else if (a == "-o" || a == "--output") output = value("--output");
            else if (a == "-m" || a == "--mode") mode = value("--mode");
            else if (a == "-t" || a == "--trace") trace = value("--trace");
            else if (a == "-n" || a == "--next") uiOpt.nextEvents = static_cast<std::size_t>(std::stoul(value("--next")));
            else if (a == "-s" || a == "--students") uiOpt.showStudents = true;
            else if (a == "--no-color") uiOpt.color = false;
            else if (a == "--force-color") forceColor = true;
            else if (a == "--check") check = true;
            else if (!a.empty() && a[0] == '-') throw std::runtime_error("unknown option " + a);
            else input = a;
        } catch (const std::exception& e) {
            std::cerr << "error: " << e.what() << "\n";
            usage();
            return 1;
        }
    }
    if (input.empty()) {
        usage();
        return 1;
    }
    bool vt = prepareConsole();
    if (!vt && !forceColor) uiOpt.color = false;

    if (mode.empty()) {
        std::cout << "Select mode:  1) Interactive   2) Silent\n> " << std::flush;
        std::string choice;
        std::getline(std::cin, choice);
        mode = (!choice.empty() && (choice[0] == '2' || choice[0] == 's' || choice[0] == 'S')) ? "silent" : "interactive";
    }
    if (mode != "interactive" && mode != "silent") {
        std::cerr << "error: mode must be interactive or silent\n";
        return 1;
    }

    Simulator sim;
    try {
        sim.load(input);
        sim.setCheckInvariants(check);
        TraceRecorder rec;
        if (!trace.empty()) rec.begin(sim, input);

        bool interactive = mode == "interactive";
        UI ui(uiOpt);
        if (interactive && ui.intro(sim, input) != UIAction::Next) interactive = false;

        int prevTs = 0, stepNo = 0;
        while (sim.hasNext()) {
            StepInfo step = sim.step();
            ++stepNo;
            if (!trace.empty()) rec.frame(sim, step);
            if (interactive && ui.renderStep(sim, step, prevTs, stepNo) != UIAction::Next) interactive = false;
            prevTs = step.ts;
        }
        sim.writeOutput(output);
        if (!trace.empty()) rec.write(sim, trace);

        if (mode == "interactive") ui.finish(sim, output, trace);
        else std::cout << "Done: " << sim.log().size() << " log records written to " << output
                       << (trace.empty() ? "" : " (trace: " + trace + ")") << "\n";
    } catch (const std::logic_error& e) {
        std::cerr << "INTERNAL ERROR: " << e.what() << "\n";
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 2;
    }
    return 0;
}
