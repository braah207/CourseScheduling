#include "Algorithms.h"

#include <algorithm>  // std::reverse only, no library sorting
#include <utility>

namespace {

// ------------------------------------------------------------
// Merge sort (shared by both orders)
// ------------------------------------------------------------

enum class SortOrder { ByFinish, ByStart };

// finish -> start -> id
bool lessByFinish(const Course& a, const Course& b) {
    if (a.finish != b.finish) return a.finish < b.finish;
    if (a.start != b.start) return a.start < b.start;
    return a.id < b.id;
}

// start -> finish -> id
bool lessByStart(const Course& a, const Course& b) {
    if (a.start != b.start) return a.start < b.start;
    if (a.finish != b.finish) return a.finish < b.finish;
    return a.id < b.id;
}

bool comesBefore(const Course& a, const Course& b, SortOrder order) {
    return order == SortOrder::ByFinish ? lessByFinish(a, b) : lessByStart(a, b);
}

// Merges the sorted halves [lo, mid) and [mid, hi) using buffer.
void mergeHalves(std::vector<Course>& v, std::vector<Course>& buffer,
                 std::size_t lo, std::size_t mid, std::size_t hi,
                 SortOrder order) {
    std::size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        // take from the left half unless the right one is strictly smaller
        if (comesBefore(v[j], v[i], order)) {
            buffer[k++] = std::move(v[j++]);
        } else {
            buffer[k++] = std::move(v[i++]);
        }
    }
    while (i < mid) buffer[k++] = std::move(v[i++]);
    while (j < hi) buffer[k++] = std::move(v[j++]);

    for (std::size_t t = lo; t < hi; ++t) {
        v[t] = std::move(buffer[t]);
    }
}

// Sorts v[lo, hi).
void mergeSortRange(std::vector<Course>& v, std::vector<Course>& buffer,
                    std::size_t lo, std::size_t hi, SortOrder order) {
    if (hi - lo < 2) return;  // 0 or 1 elements are already sorted
    std::size_t mid = lo + (hi - lo) / 2;
    mergeSortRange(v, buffer, lo, mid, order);
    mergeSortRange(v, buffer, mid, hi, order);
    mergeHalves(v, buffer, lo, mid, hi, order);
}

void sortCourses(std::vector<Course>& courses, SortOrder order) {
    if (courses.size() < 2) return;
    std::vector<Course> buffer(courses.size());  // one buffer for the whole sort
    mergeSortRange(courses, buffer, 0, courses.size(), order);
}

// ------------------------------------------------------------
// DP shared part: table + reconstruction.
// selectCoursesDP and selectCoursesDPBinary differ only in prev.
// ------------------------------------------------------------

std::vector<Course> solveWithPrevious(const std::vector<Course>& sorted,
                                      const std::vector<int>& prev) {
    const std::size_t n = sorted.size();

    // best[j] = max total enrollments using only the first j courses
    // (1-based in the table: best[0] = 0 is the empty prefix)
    std::vector<long long> best(n + 1, 0);
    for (std::size_t j = 1; j <= n; ++j) {
        const Course& c = sorted[j - 1];
        long long skip = best[j - 1];
        long long take = c.enrollments + best[prev[j - 1] + 1];
        best[j] = (take > skip) ? take : skip;
    }

    // Walk back through the table. On a tie we do NOT take the course.
    std::vector<Course> chosen;
    long long j = static_cast<long long>(n);
    while (j > 0) {
        const Course& c = sorted[j - 1];
        long long skip = best[j - 1];
        long long take = c.enrollments + best[prev[j - 1] + 1];
        if (take > skip) {
            chosen.push_back(c);
            j = prev[j - 1] + 1;  // continue from the compatible prefix
        } else {
            --j;
        }
    }

    // we collected from the end, so flip to the order they happen in the room
    std::reverse(chosen.begin(), chosen.end());
    return chosen;
}

// Fills label[] with all set partitions (restricted growth strings):
// label[i] <= max(label[0..i-1]) + 1, so every partition is generated once.
void tryAllPartitions(const std::vector<Course>& courses, std::vector<int>& label,
                      std::size_t index, int roomsUsed, std::size_t& bestRooms) {
    const std::size_t n = courses.size();
    if (index == n) {
        // check the full partition: no overlap inside any room
        for (std::size_t a = 0; a < n; ++a) {
            for (std::size_t b = a + 1; b < n; ++b) {
                if (label[a] == label[b] && coursesOverlap(courses[a], courses[b])) {
                    return;
                }
            }
        }
        if (static_cast<std::size_t>(roomsUsed) < bestRooms) {
            bestRooms = static_cast<std::size_t>(roomsUsed);
        }
        return;
    }
    for (int r = 0; r <= roomsUsed; ++r) {  // r == roomsUsed opens a new room
        label[index] = r;
        tryAllPartitions(courses, label, index + 1,
                         (r == roomsUsed) ? roomsUsed + 1 : roomsUsed, bestRooms);
    }
}

}  // namespace

// ------------------------------------------------------------
// Sorting
// ------------------------------------------------------------

void mergeSort(std::vector<Course>& courses) {
    sortCourses(courses, SortOrder::ByFinish);
}

void mergeSortByStart(std::vector<Course>& courses) {
    sortCourses(courses, SortOrder::ByStart);
}

// ------------------------------------------------------------
// Small helpers
// ------------------------------------------------------------

bool coursesOverlap(const Course& a, const Course& b) {
    return a.start < b.finish && b.start < a.finish;
}

long long totalEnrollments(const std::vector<Course>& courses) {
    long long sum = 0;
    for (const Course& c : courses) sum += c.enrollments;
    return sum;
}

// ------------------------------------------------------------
// COUNT - greedy by earliest finish
// ------------------------------------------------------------

std::vector<Course> selectCourses(const std::vector<Course>& sortedCourses) {
    std::vector<Course> chosen;
    bool hasLast = false;
    int lastFinish = 0;

    for (const Course& c : sortedCourses) {
        if (!hasLast || c.start >= lastFinish) {
            chosen.push_back(c);
            lastFinish = c.finish;
            hasLast = true;
        }
    }
    return chosen;
}

// ------------------------------------------------------------
// ROOMS - greedy by start time
// ------------------------------------------------------------

std::vector<std::vector<Course>> allocateClassrooms(const std::vector<Course>& courses) {
    std::vector<Course> sorted = courses;  // keep the input untouched
    mergeSortByStart(sorted);

    std::vector<std::vector<Course>> rooms;
    std::vector<int> lastFinish;  // lastFinish[r] = finish of the last course in room r

    for (const Course& c : sorted) {
        // among the rooms that are free by c.start, pick the one that
        // freed up earliest; strict '<' keeps the lowest room number on ties
        int chosenRoom = -1;
        for (std::size_t r = 0; r < rooms.size(); ++r) {
            if (lastFinish[r] <= c.start) {
                if (chosenRoom == -1 || lastFinish[r] < lastFinish[chosenRoom]) {
                    chosenRoom = static_cast<int>(r);
                }
            }
        }

        if (chosenRoom == -1) {
            rooms.push_back(std::vector<Course>{c});
            lastFinish.push_back(c.finish);
        } else {
            rooms[chosenRoom].push_back(c);
            lastFinish[chosenRoom] = c.finish;
        }
    }
    return rooms;
}

// ------------------------------------------------------------
// ENROLLMENTS - dynamic programming
// ------------------------------------------------------------

std::vector<int> computePreviousLinear(const std::vector<Course>& sortedCourses) {
    const std::size_t n = sortedCourses.size();
    std::vector<int> prev(n, -1);
    for (std::size_t j = 0; j < n; ++j) {
        // scanning backwards, the first fit is the last one (list is sorted by finish)
        for (std::size_t i = j; i-- > 0;) {
            if (sortedCourses[i].finish <= sortedCourses[j].start) {
                prev[j] = static_cast<int>(i);
                break;
            }
        }
    }
    return prev;
}

std::vector<int> computePreviousBinary(const std::vector<Course>& sortedCourses) {
    const std::size_t n = sortedCourses.size();
    std::vector<int> prev(n, -1);
    for (std::size_t j = 0; j < n; ++j) {
        // finish times are non-decreasing, so "finish <= start(j)" is true
        // for a prefix of [0, j) and false after it. Find the end of that prefix.
        std::size_t lo = 0, hi = j;  // answer count is in [lo, hi]
        while (lo < hi) {
            std::size_t mid = lo + (hi - lo) / 2;
            if (sortedCourses[mid].finish <= sortedCourses[j].start) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        prev[j] = static_cast<int>(lo) - 1;  // lo = number of fitting courses
    }
    return prev;
}

std::vector<Course> selectCoursesDP(const std::vector<Course>& sortedCourses) {
    return solveWithPrevious(sortedCourses, computePreviousLinear(sortedCourses));
}

std::vector<Course> selectCoursesDPBinary(const std::vector<Course>& sortedCourses) {
    return solveWithPrevious(sortedCourses, computePreviousBinary(sortedCourses));
}

// ------------------------------------------------------------
// Exhaustive checks (tests only, n <= 5)
// They do not call the greedy / DP code on purpose.
// ------------------------------------------------------------

namespace {

bool subsetIsValid(const std::vector<Course>& courses, unsigned mask) {
    const std::size_t n = courses.size();
    for (std::size_t a = 0; a < n; ++a) {
        if (!(mask & (1u << a))) continue;
        for (std::size_t b = a + 1; b < n; ++b) {
            if ((mask & (1u << b)) && coursesOverlap(courses[a], courses[b])) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace

std::size_t optimalCountExhaustive(const std::vector<Course>& courses) {
    const std::size_t n = courses.size();
    std::size_t best = 0;
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
        if (!subsetIsValid(courses, mask)) continue;
        std::size_t count = 0;
        for (std::size_t a = 0; a < n; ++a) {
            if (mask & (1u << a)) ++count;
        }
        if (count > best) best = count;
    }
    return best;
}

long long optimalEnrollmentsExhaustive(const std::vector<Course>& courses) {
    const std::size_t n = courses.size();
    long long best = 0;
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
        if (!subsetIsValid(courses, mask)) continue;
        long long sum = 0;
        for (std::size_t a = 0; a < n; ++a) {
            if (mask & (1u << a)) sum += courses[a].enrollments;
        }
        if (sum > best) best = sum;
    }
    return best;
}

std::size_t minClassroomsExhaustive(const std::vector<Course>& courses) {
    if (courses.empty()) return 0;
    std::vector<int> label(courses.size(), 0);
    std::size_t best = courses.size();  // one room per course always works
    tryAllPartitions(courses, label, 0, 0, best);
    return best;
}
