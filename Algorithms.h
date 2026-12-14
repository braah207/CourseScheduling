#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <string>
#include <vector>
#include <cstddef>

#include "Course.h"

// ---- Required signatures ----

// Sorts by finish, then start, then id (all ascending). Only the order changes.
void mergeSort(std::vector<Course>& courses);

// COUNT: greedy, input must be sorted with mergeSort.
std::vector<Course> selectCourses(
    const std::vector<Course>& sortedCourses);

// ENROLLMENTS: dynamic programming, input must be sorted with mergeSort.
std::vector<Course> selectCoursesDP(
    const std::vector<Course>& sortedCourses);

// ROOMS: any order of input, returns rooms (room 1 = index 0).
std::vector<std::vector<Course>> allocateClassrooms(
    const std::vector<Course>& courses);

// Brute force versions, used only by the tests (at most 5 courses).
std::size_t optimalCountExhaustive(
    const std::vector<Course>& courses);
std::size_t minClassroomsExhaustive(
    const std::vector<Course>& courses);
long long optimalEnrollmentsExhaustive(
    const std::vector<Course>& courses);

// ---- Optional extension ----

// Same as selectCoursesDP, but p(j) is found with binary search.
std::vector<Course> selectCoursesDPBinary(
    const std::vector<Course>& sortedCourses);

// ---- Helpers (also used by the tests) ----

// Sorts by start, then finish, then id (all ascending). Used by ROOMS.
void mergeSortByStart(std::vector<Course>& courses);

// True if the two courses cannot share a room.
// Touching courses (a.finish == b.start) do not overlap.
bool coursesOverlap(const Course& a, const Course& b);

// Sum of enrollments of a list.
long long totalEnrollments(const std::vector<Course>& courses);

// prev[j] = last index i < j with finish(i) <= start(j), or -1 if none.
// Input must be sorted with mergeSort.
std::vector<int> computePreviousLinear(const std::vector<Course>& sortedCourses);
std::vector<int> computePreviousBinary(const std::vector<Course>& sortedCourses);

#endif // ALGORITHMS_H
