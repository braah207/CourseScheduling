#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Algorithms.h"

#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// ============================================================
// Helpers for the tests
// ============================================================

namespace {

bool sameCourse(const Course& a, const Course& b) {
    return a.id == b.id && a.start == b.start && a.finish == b.finish &&
           a.enrollments == b.enrollments;
}

std::vector<std::string> idsOf(const std::vector<Course>& list) {
    std::vector<std::string> ids;
    for (const Course& c : list) ids.push_back(c.id);
    return ids;
}

bool sameList(const std::vector<Course>& a, const std::vector<Course>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!sameCourse(a[i], b[i])) return false;
    }
    return true;
}

// Text form of an input, printed by doctest if a check fails,
// so a failing random case can be copied into a .in file.
std::string describe(const std::vector<Course>& courses) {
    std::ostringstream out;
    out << courses.size() << '\n';
    for (const Course& c : courses) {
        out << c.id << ' ' << c.start << ' ' << c.finish << ' ' << c.enrollments << '\n';
    }
    return out.str();
}

// Every course in 'chosen' is an unchanged record from 'input' and no id repeats.
bool takenFromInput(const std::vector<Course>& chosen, const std::vector<Course>& input) {
    std::map<std::string, Course> byId;
    for (const Course& c : input) byId[c.id] = c;
    std::set<std::string> seen;
    for (const Course& c : chosen) {
        auto it = byId.find(c.id);
        if (it == byId.end() || !sameCourse(it->second, c)) return false;
        if (!seen.insert(c.id).second) return false;  // duplicate
    }
    return true;
}

// Courses are listed in the order they happen and no two of them overlap.
bool isValidSchedule(const std::vector<Course>& list) {
    for (std::size_t i = 0; i + 1 < list.size(); ++i) {
        if (list[i].finish > list[i + 1].start) return false;
    }
    for (std::size_t a = 0; a < list.size(); ++a) {
        for (std::size_t b = a + 1; b < list.size(); ++b) {
            if (coursesOverlap(list[a], list[b])) return false;
        }
    }
    return true;
}

// Full check for ROOMS: each input course exactly once, unchanged,
// no empty room, every room is a valid schedule.
bool isValidAllocation(const std::vector<std::vector<Course>>& rooms,
                       const std::vector<Course>& input) {
    std::size_t total = 0;
    std::vector<Course> all;
    for (const auto& room : rooms) {
        if (room.empty()) return false;
        if (!isValidSchedule(room)) return false;
        total += room.size();
        all.insert(all.end(), room.begin(), room.end());
    }
    return total == input.size() && takenFromInput(all, input);
}

// Max number of courses running at the same moment.
// The maximum is always reached right at some start time.
std::size_t maxOverlapDepth(const std::vector<Course>& courses) {
    std::size_t best = 0;
    for (const Course& c : courses) {
        std::size_t here = 0;
        for (const Course& d : courses) {
            if (d.start <= c.start && c.start < d.finish) ++here;
        }
        if (here > best) best = here;
    }
    return best;
}

std::vector<Course> sortedByFinish(std::vector<Course> v) {
    mergeSort(v);
    return v;
}

// Simple deterministic generator. We avoid std::uniform_int_distribution
// because its output can differ between standard libraries.
struct Rng {
    std::mt19937 engine;
    explicit Rng(std::uint32_t seed) : engine(seed) {}
    int between(int lo, int hi) {  // inclusive
        return lo + static_cast<int>(engine() % static_cast<std::uint32_t>(hi - lo + 1));
    }
};

std::vector<Course> randomCourses(Rng& rng, int n, int step, int slots, int maxLenSteps,
                                  int maxEnroll) {
    std::vector<Course> v;
    for (int i = 0; i < n; ++i) {
        Course c;
        c.id = "C" + std::to_string(i);
        c.start = 480 + step * rng.between(0, slots - 1);
        c.finish = c.start + step * rng.between(1, maxLenSteps);
        c.enrollments = rng.between(1, maxEnroll);
        v.push_back(c);
    }
    // shuffle so the input order says nothing about ids or times
    for (int i = n - 1; i > 0; --i) {
        int j = rng.between(0, i);
        std::swap(v[i], v[j]);
    }
    return v;
}

}  // namespace

// ============================================================
// Merge sort
// ============================================================

TEST_CASE("mergeSort: finish, then start, then id") {
    std::vector<Course> v = {
        {"E", 600, 700, 1}, {"D", 500, 700, 1}, {"C", 500, 700, 1},
        {"B", 540, 600, 1}, {"A", 650, 660, 1},
    };
    mergeSort(v);
    CHECK(idsOf(v) == std::vector<std::string>{"B", "A", "C", "D", "E"});
}

TEST_CASE("mergeSortByStart: start, then finish, then id") {
    std::vector<Course> v = {
        {"E", 600, 700, 1}, {"D", 500, 700, 1}, {"C", 500, 700, 1},
        {"B", 500, 600, 1}, {"A", 650, 660, 1},
    };
    mergeSortByStart(v);
    CHECK(idsOf(v) == std::vector<std::string>{"B", "C", "D", "E", "A"});
}

TEST_CASE("mergeSort keeps every record and does not change fields") {
    // catches a merge that drops or duplicates elements when one half runs out
    Rng rng(7);
    for (int round = 0; round < 200; ++round) {
        std::vector<Course> input = randomCourses(rng, rng.between(0, 40), 15, 40, 8, 100);
        std::vector<Course> v = input;
        mergeSort(v);
        INFO(describe(input));
        REQUIRE(v.size() == input.size());
        CHECK(takenFromInput(v, input));
        for (std::size_t i = 0; i + 1 < v.size(); ++i) {
            bool ordered = v[i].finish < v[i + 1].finish ||
                           (v[i].finish == v[i + 1].finish && v[i].start < v[i + 1].start) ||
                           (v[i].finish == v[i + 1].finish && v[i].start == v[i + 1].start &&
                            v[i].id < v[i + 1].id);
            CHECK(ordered);
        }
    }
}

TEST_CASE("mergeSort on empty and one element") {
    std::vector<Course> empty;
    mergeSort(empty);
    CHECK(empty.empty());

    std::vector<Course> one = {{"Algorithms", 540, 600, 4}};
    mergeSort(one);
    REQUIRE(one.size() == 1);
    CHECK(sameCourse(one[0], Course{"Algorithms", 540, 600, 4}));
}

// ============================================================
// The three examples from the assignment
// ============================================================

TEST_CASE("assignment example: sample") {
    std::vector<Course> input = {
        {"Algorithms", 540, 600, 4},
        {"Databases", 600, 660, 4},
        {"Operating_Systems", 540, 660, 11},
    };
    std::vector<Course> sorted = sortedByFinish(input);

    std::vector<Course> count = selectCourses(sorted);
    CHECK(idsOf(count) == std::vector<std::string>{"Algorithms", "Databases"});
    CHECK(totalEnrollments(count) == 8);

    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 2);
    CHECK(idsOf(rooms[0]) == std::vector<std::string>{"Algorithms", "Databases"});
    CHECK(idsOf(rooms[1]) == std::vector<std::string>{"Operating_Systems"});

    std::vector<Course> best = selectCoursesDP(sorted);
    CHECK(idsOf(best) == std::vector<std::string>{"Operating_Systems"});
    CHECK(totalEnrollments(best) == 11);
}

TEST_CASE("assignment example: empty input") {
    std::vector<Course> input;
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(selectCourses(sorted).empty());
    CHECK(allocateClassrooms(input).empty());
    CHECK(selectCoursesDP(sorted).empty());
    CHECK(totalEnrollments(selectCoursesDP(sorted)) == 0);
    CHECK(optimalCountExhaustive(input) == 0);
    CHECK(minClassroomsExhaustive(input) == 0);
    CHECK(optimalEnrollmentsExhaustive(input) == 0);
}

TEST_CASE("assignment example: equal times and enrollments") {
    // catches a sort that ignores the id tie-break, and a room choice
    // that does not prefer the lower room number on ties
    std::vector<Course> input = {
        {"Databases", 540, 600, 5},
        {"Algorithms", 540, 600, 5},
        {"Operating_Systems", 600, 660, 2},
    };
    std::vector<Course> sorted = sortedByFinish(input);

    CHECK(idsOf(selectCourses(sorted)) ==
          std::vector<std::string>{"Algorithms", "Operating_Systems"});

    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 2);
    CHECK(idsOf(rooms[0]) == std::vector<std::string>{"Algorithms", "Operating_Systems"});
    CHECK(idsOf(rooms[1]) == std::vector<std::string>{"Databases"});

    std::vector<Course> best = selectCoursesDP(sorted);
    CHECK(idsOf(best) == std::vector<std::string>{"Algorithms", "Operating_Systems"});
    CHECK(totalEnrollments(best) == 7);
}

// ============================================================
// Edge cases we added
// ============================================================

TEST_CASE("single course") {
    std::vector<Course> input = {{"Logic", 600, 690, 12}};
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(idsOf(selectCourses(sorted)) == std::vector<std::string>{"Logic"});
    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 1);
    CHECK(sameCourse(rooms[0][0], input[0]));
    CHECK(totalEnrollments(selectCoursesDP(sorted)) == 12);
}

TEST_CASE("touching courses can share a room") {
    // catches '>' instead of '>=' (or '<' instead of '<=') in the compatibility test
    std::vector<Course> input = {
        {"A", 540, 600, 1}, {"B", 600, 660, 1}, {"C", 660, 720, 1},
    };
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(selectCourses(sorted).size() == 3);
    CHECK(allocateClassrooms(input).size() == 1);
    CHECK(selectCoursesDP(sorted).size() == 3);
    CHECK(computePreviousLinear(sorted) == std::vector<int>{-1, 0, 1});
}

TEST_CASE("all courses overlap") {
    // overlapping only by one minute still counts as overlap
    std::vector<Course> input = {
        {"A", 540, 601, 3}, {"B", 600, 700, 9}, {"C", 560, 650, 4}, {"D", 599, 610, 2},
    };
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(selectCourses(sorted).size() == 1);
    CHECK(allocateClassrooms(input).size() == 4);
    std::vector<Course> best = selectCoursesDP(sorted);
    CHECK(idsOf(best) == std::vector<std::string>{"B"});
    CHECK(optimalCountExhaustive(input) == 1);
    CHECK(minClassroomsExhaustive(input) == 4);
}

TEST_CASE("same times, different ids") {
    std::vector<Course> input = {
        {"Zeta", 600, 660, 3}, {"Alpha", 600, 660, 3}, {"Mid", 600, 660, 3},
    };
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(idsOf(sorted) == std::vector<std::string>{"Alpha", "Mid", "Zeta"});
    CHECK(idsOf(selectCourses(sorted)) == std::vector<std::string>{"Alpha"});
    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 3);
    CHECK(rooms[0][0].id == "Alpha");
    CHECK(rooms[1][0].id == "Mid");
    CHECK(rooms[2][0].id == "Zeta");
    // three equal options: the DP keeps the first one because ties are not taken
    CHECK(idsOf(selectCoursesDP(sorted)) == std::vector<std::string>{"Alpha"});
}

TEST_CASE("equal start or equal finish") {
    std::vector<Course> input = {
        {"Long", 540, 720, 5},  {"Short", 540, 600, 2},   // same start
        {"Late", 690, 720, 4},  {"Mid", 600, 690, 3},      // Late and Long same finish
    };
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(idsOf(sorted) == std::vector<std::string>{"Short", "Mid", "Long", "Late"});
    CHECK(idsOf(selectCourses(sorted)) == std::vector<std::string>{"Short", "Mid", "Late"});
    CHECK(totalEnrollments(selectCoursesDP(sorted)) == 9);
    CHECK(allocateClassrooms(input).size() == 2);
}

TEST_CASE("unsorted input gives the same answer as sorted input") {
    std::vector<Course> input = {
        {"D", 700, 760, 1}, {"A", 540, 600, 2}, {"C", 610, 680, 3}, {"B", 570, 630, 4},
    };
    std::vector<Course> reversed(input.rbegin(), input.rend());
    auto r1 = allocateClassrooms(input);
    auto r2 = allocateClassrooms(reversed);
    REQUIRE(r1.size() == r2.size());
    for (std::size_t r = 0; r < r1.size(); ++r) CHECK(sameList(r1[r], r2[r]));
    CHECK(sameList(selectCoursesDP(sortedByFinish(input)),
                   selectCoursesDP(sortedByFinish(reversed))));
}

TEST_CASE("max count and max enrollments are different answers") {
    // greedy by finish takes 3 small courses (60), the DP takes 2 big ones (75)
    std::vector<Course> input = {
        {"Calculus", 480, 570, 20},  {"Algorithms", 540, 660, 45},
        {"Databases", 600, 690, 25}, {"Statistics", 690, 780, 15},
        {"Networks", 660, 750, 30},
    };
    std::vector<Course> sorted = sortedByFinish(input);

    std::vector<Course> count = selectCourses(sorted);
    CHECK(idsOf(count) == std::vector<std::string>{"Calculus", "Databases", "Statistics"});
    CHECK(totalEnrollments(count) == 60);

    std::vector<Course> best = selectCoursesDP(sorted);
    CHECK(idsOf(best) == std::vector<std::string>{"Algorithms", "Networks"});
    CHECK(totalEnrollments(best) == 75);

    CHECK(computePreviousLinear(sorted) == std::vector<int>{-1, -1, 0, 1, 2});
    CHECK(optimalEnrollmentsExhaustive(input) == 75);
}

TEST_CASE("several optimal answers: the DP does not take a course on a tie") {
    // C alone = A + B = 6. The rule says skip B at the tie, so we get C.
    std::vector<Course> input = {{"A", 0, 10, 3}, {"B", 10, 20, 3}, {"C", 0, 20, 6}};
    std::vector<Course> sorted = sortedByFinish(input);
    CHECK(idsOf(sorted) == std::vector<std::string>{"A", "C", "B"});
    CHECK(idsOf(selectCoursesDP(sorted)) == std::vector<std::string>{"C"});
    CHECK(totalEnrollments(selectCoursesDP(sorted)) == optimalEnrollmentsExhaustive(input));
}

TEST_CASE("a freed room is reused, the earliest-freed one is picked") {
    // When Compilers starts, room 1 (free at 680) and room 2 (free at 630) are both free.
    // The rule picks room 2 because it was freed earlier.
    std::vector<Course> input = {
        {"Networks", 610, 680, 35}, {"Algorithms", 540, 600, 40},
        {"Compilers", 700, 760, 20}, {"Databases", 570, 630, 15},
    };
    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 2);
    CHECK(idsOf(rooms[0]) == std::vector<std::string>{"Algorithms", "Networks"});
    CHECK(idsOf(rooms[1]) == std::vector<std::string>{"Databases", "Compilers"});
}

TEST_CASE("a new room is opened only when every room is busy") {
    std::vector<Course> input = {
        {"A", 540, 600, 1}, {"B", 550, 620, 1}, {"C", 560, 640, 1}, {"D", 600, 700, 1},
    };
    auto rooms = allocateClassrooms(input);
    REQUIRE(rooms.size() == 3);
    CHECK(idsOf(rooms[0]) == std::vector<std::string>{"A", "D"});
    CHECK(isValidAllocation(rooms, input));
}

TEST_CASE("functions do not change their input") {
    std::vector<Course> input = {
        {"D", 700, 760, 1}, {"A", 540, 600, 2}, {"C", 610, 680, 3}, {"B", 570, 630, 4},
    };
    const std::vector<Course> copy = input;
    allocateClassrooms(input);
    CHECK(sameList(input, copy));

    std::vector<Course> sorted = sortedByFinish(input);
    const std::vector<Course> sortedCopy = sorted;
    selectCourses(sorted);
    selectCoursesDP(sorted);
    selectCoursesDPBinary(sorted);
    CHECK(sameList(sorted, sortedCopy));
}

// ============================================================
// Algorithm critique: p[j] is not always j-1
// ============================================================

TEST_CASE("critique: previous compatible course is not always the neighbour") {
    // Sorted by finish: Algorithms(600), Databases(630), Networks(680), Compilers(760).
    // For Networks (index 2), Databases overlaps it but Algorithms does not.
    // The wrong rule only looks at j-1 and gives p[2] = -1; the right value is 0.
    std::vector<Course> input = {
        {"Networks", 610, 680, 35}, {"Algorithms", 540, 600, 40},
        {"Compilers", 700, 760, 20}, {"Databases", 570, 630, 15},
    };
    std::vector<Course> sorted = sortedByFinish(input);
    REQUIRE(idsOf(sorted) ==
            std::vector<std::string>{"Algorithms", "Databases", "Networks", "Compilers"});

    CHECK(computePreviousLinear(sorted) == std::vector<int>{-1, -1, 0, 2});

    // with the wrong p the DP would stop at 60 (Algorithms + Compilers)
    std::vector<Course> best = selectCoursesDP(sorted);
    CHECK(idsOf(best) == std::vector<std::string>{"Algorithms", "Networks", "Compilers"});
    CHECK(totalEnrollments(best) == 95);
    CHECK(totalEnrollments(best) == optimalEnrollmentsExhaustive(input));
}

// ============================================================
// Sanity checks for the exhaustive functions themselves
// ============================================================

TEST_CASE("exhaustive functions on cases we can solve by hand") {
    std::vector<Course> disjoint = {
        {"A", 0, 10, 1}, {"B", 10, 20, 2}, {"C", 20, 30, 3}, {"D", 30, 40, 4}, {"E", 40, 50, 5},
    };
    CHECK(optimalCountExhaustive(disjoint) == 5);
    CHECK(minClassroomsExhaustive(disjoint) == 1);
    CHECK(optimalEnrollmentsExhaustive(disjoint) == 15);

    std::vector<Course> stacked = {
        {"A", 0, 50, 1}, {"B", 1, 50, 2}, {"C", 2, 50, 3}, {"D", 3, 50, 4}, {"E", 4, 50, 5},
    };
    CHECK(optimalCountExhaustive(stacked) == 1);
    CHECK(minClassroomsExhaustive(stacked) == 5);
    CHECK(optimalEnrollmentsExhaustive(stacked) == 5);
}

// ============================================================
// Random tests
// ============================================================

TEST_CASE("random inputs up to 5 courses match the exhaustive answers") {
    // 30-minute grid, short lengths, small enrollments -> lots of touching,
    // overlapping and tied cases.
    Rng rng(20261209);
    const int rounds = 5000;
    int checked = 0;
    for (int round = 0; round < rounds; ++round) {
        int n = rng.between(0, 5);
        std::vector<Course> input = randomCourses(rng, n, 30, 10, 4, 6);
        INFO("failing input:\n" << describe(input));

        std::vector<Course> sorted = sortedByFinish(input);
        std::vector<Course> count = selectCourses(sorted);
        auto rooms = allocateClassrooms(input);
        std::vector<Course> best = selectCoursesDP(sorted);
        std::vector<Course> bestBinary = selectCoursesDPBinary(sorted);

        // legality
        CHECK(takenFromInput(count, input));
        CHECK(isValidSchedule(count));
        CHECK(isValidAllocation(rooms, input));
        CHECK(takenFromInput(best, input));
        CHECK(isValidSchedule(best));

        // optimal values
        CHECK(count.size() == optimalCountExhaustive(input));
        CHECK(rooms.size() == minClassroomsExhaustive(input));
        CHECK(totalEnrollments(best) == optimalEnrollmentsExhaustive(input));

        // optional extension: same p and the very same list
        CHECK(computePreviousLinear(sorted) == computePreviousBinary(sorted));
        CHECK(sameList(best, bestBinary));
        ++checked;
    }
    CHECK(checked == rounds);
}

TEST_CASE("random large inputs: legality and cross checks") {
    // No exhaustive here. We check the lists are legal and compare
    // the results with things we can compute independently.
    Rng rng(4242);
    for (int round = 0; round < 300; ++round) {
        int n = rng.between(6, 200);
        std::vector<Course> input = randomCourses(rng, n, 5, 150, 36, 500);
        INFO("failing input:\n" << describe(input));

        std::vector<Course> sorted = sortedByFinish(input);
        std::vector<Course> count = selectCourses(sorted);
        auto rooms = allocateClassrooms(input);
        std::vector<Course> best = selectCoursesDP(sorted);

        CHECK(takenFromInput(count, input));
        CHECK(isValidSchedule(count));
        CHECK(isValidAllocation(rooms, input));
        CHECK(takenFromInput(best, input));
        CHECK(isValidSchedule(best));

        // number of rooms must equal the max number of courses at the same moment
        CHECK(rooms.size() == maxOverlapDepth(input));
        // COUNT is the max size, so no legal list (the DP one) is longer
        CHECK(count.size() >= best.size());
        // the DP is the max total, so it is at least the total of the COUNT list
        CHECK(totalEnrollments(best) >= totalEnrollments(count));

        CHECK(computePreviousLinear(sorted) == computePreviousBinary(sorted));
        CHECK(sameList(best, selectCoursesDPBinary(sorted)));
    }
}
