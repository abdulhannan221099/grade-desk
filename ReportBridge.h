#ifndef REPORT_BRIDGE_H
#define REPORT_BRIDGE_H
#include <string>
#if defined(_WIN32) && defined(REPORT_BUILD)
#define REPORT_API __declspec(dllexport)
#elif defined(_WIN32)
#define REPORT_API __declspec(dllimport)
#else
#define REPORT_API
#endif
// Returns sorted rows with first name, surname, average, median and exact statuses.
REPORT_API std::string toGradeRows(const std::string& input);
#endif
