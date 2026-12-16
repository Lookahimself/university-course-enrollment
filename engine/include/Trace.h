#pragma once
// Records a JSON replay of the run (one frame per timestep) for the web dashboard.
#include <string>
#include <vector>

#include "Simulator.h"

class TraceRecorder {
public:
    void begin(const Simulator& sim, const std::string& inputName);
    void frame(const Simulator& sim, const StepInfo& step);
    void write(const Simulator& sim, const std::string& path) const;
    const std::string& header() const { return header_; }        // "meta", "courses", "students" members
    const std::string& lastFrame() const { return frames_.back(); }

private:
    std::string snapshot(const Simulator& sim) const;
    std::string header_;
    std::vector<std::string> frames_;
};
