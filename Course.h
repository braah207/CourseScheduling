#ifndef COURSE_H
#define COURSE_H

#include <string>

// One course = one meeting on a given day.
// Times are minutes from the start of the day (09:00 -> 540).
struct Course {
    std::string id;          // unique name, English, no spaces
    int start;
    int finish;              // start < finish
    long long enrollments;   // positive, used as the weight in ENROLLMENTS
};

#endif // COURSE_H
