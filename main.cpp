#include <iostream>
#include <string>
#include <vector>

#include "Algorithms.h"

namespace {

void printCourse(const Course& c) {
    std::cout << c.id << ' ' << c.start << ' ' << c.finish << ' '
              << c.enrollments << '\n';
}

// COUNT / ENROLLMENTS block: title, "<count> <total>", then the courses
void printSelection(const std::string& title, const std::vector<Course>& chosen) {
    std::cout << title << '\n';
    std::cout << chosen.size() << ' ' << totalEnrollments(chosen) << '\n';
    for (const Course& c : chosen) printCourse(c);
}

// ROOMS block: title, number of rooms, then "<room> <course>" room by room
void printRooms(const std::vector<std::vector<Course>>& rooms) {
    std::cout << "ROOMS\n";
    std::cout << rooms.size() << '\n';
    for (std::size_t r = 0; r < rooms.size(); ++r) {
        for (const Course& c : rooms[r]) {
            std::cout << (r + 1) << ' ';
            printCourse(c);
        }
    }
}

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::size_t n = 0;
    std::cin >> n;

    std::vector<Course> original;
    original.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        Course c;
        std::cin >> c.id >> c.start >> c.finish >> c.enrollments;
        original.push_back(c);
    }

    // COUNT and ENROLLMENTS work on a copy sorted by finish time
    std::vector<Course> byFinish = original;
    mergeSort(byFinish);

    std::vector<Course> countResult = selectCourses(byFinish);
    std::vector<std::vector<Course>> roomsResult = allocateClassrooms(original);
    std::vector<Course> enrollmentsResult = selectCoursesDP(byFinish);

    printSelection("COUNT", countResult);
    printRooms(roomsResult);
    printSelection("ENROLLMENTS", enrollmentsResult);

    return 0;
}
