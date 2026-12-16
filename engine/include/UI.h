#pragma once
// Console renderer for Interactive Mode.
#include <string>

#include "Simulator.h"

struct UIOptions {
    bool color = true;
    bool showStudents = false;
    std::size_t nextEvents = 5;
};

enum class UIAction { Next, RunToEnd, Quit };

class UI {
public:
    explicit UI(UIOptions opt) : opt_(opt) {}

    UIAction intro(const Simulator& sim, const std::string& inputPath);
    UIAction renderStep(const Simulator& sim, const StepInfo& step, int prevTs, int stepNo);
    void finish(const Simulator& sim, const std::string& outputPath, const std::string& tracePath);

private:
    std::string c(const char* code) const;
    std::string top(const std::string& title, const std::string& right) const;
    std::string sep(const std::string& title) const;
    std::string row(const std::string& content) const;
    std::string bottom(const std::string& hint) const;
    UIAction prompt() const;
    void clear() const;

    UIOptions opt_;
};
