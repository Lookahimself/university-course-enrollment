#pragma once
// Core entities: Student, Course, Section (+ the waitlist priority key).
#include <cctype>
#include <string>
#include <vector>

#include "ds/HashMap.h"
#include "ds/IntervalSet.h"
#include "ds/PriorityQueue.h"

enum class Level { Freshman = 1, Sophomore = 2, Junior = 3, Senior = 4 };

inline int levelRank(Level level) { return static_cast<int>(level); }

inline const char* levelName(Level level) {
    switch (level) {
        case Level::Senior: return "Senior";
        case Level::Junior: return "Junior";
        case Level::Sophomore: return "Sophomore";
        default: return "Freshman";
    }
}

inline bool parseLevel(std::string text, Level& out) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (text == "senior") out = Level::Senior;
    else if (text == "junior") out = Level::Junior;
    else if (text == "sophomore") out = Level::Sophomore;
    else if (text == "freshman") out = Level::Freshman;
    else return false;
    return true;
}

struct TimeSlot {
    int start = 0;
    int end = 0;  // exclusive
};

struct Course {
    std::string cid;
    int credits = 3;
    std::vector<int> sections;  // section indices
};

// WaitlistKey = (LevelRank desc, RequestTS asc, GPA desc), then arrival ticket asc
// so the order is total and deterministic.
struct WaitEntry {
    int student;
    int levelRank;
    int requestTs;
    double gpa;
    long long ticket;
};

struct WaitPriority {
    bool operator()(const WaitEntry& a, const WaitEntry& b) const {
        if (a.levelRank != b.levelRank) return a.levelRank > b.levelRank;
        if (a.requestTs != b.requestTs) return a.requestTs < b.requestTs;
        if (a.gpa != b.gpa) return a.gpa > b.gpa;
        return a.ticket < b.ticket;
    }
};

struct Section {
    std::string secId;
    int course = -1;
    int capacity = 0;
    TimeSlot slot;
    bool active = true;
    ds::HashSet<std::string> roster;                       // enrolled SIDs
    ds::PriorityQueue<WaitEntry, WaitPriority> waitlist;   // lazy deletion, see liveTicket
    ds::HashMap<int, long long> liveTicket;                // student index -> ticket of its live entry

    std::size_t waitingCount() const { return liveTicket.size(); }
    bool full() const { return roster.size() >= static_cast<std::size_t>(capacity); }
};

struct Student {
    std::string sid;
    Level level = Level::Freshman;
    double gpa = 0.0;
    int maxCredits = 0;
    int credits = 0;
    ds::HashSet<int> completed;            // course indices already passed
    ds::IntervalSet schedule;              // enrolled time intervals, id = section index
    ds::HashMap<int, int> sectionOfCourse; // course index -> enrolled section index
    ds::HashSet<int> waitingIn;            // section indices where this student is waitlisted
};
