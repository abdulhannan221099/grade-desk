#include "ReportBridge.h"
#include "GradeFile.h"
#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>

std::string toGradeRows(const std::string& input)
{
    std::istringstream inputStream(input);
    std::vector<Person> students = readStudents(inputStream);
    std::stable_sort(students.begin(), students.end(), compareByName);

    std::ostringstream result;
    result.imbue(std::locale::classic());
    result << std::fixed << std::setprecision(2);
    for (const Person& s : students)
    {
        const double a = s.finalAverage();
        const double m = s.finalMedian();
        result << s.name() << '\t' << s.surname() << '\t' << a << '\t' << m
               << '\t' << (a < 5.0 ? "Fail" : "Pass")
               << '\t' << (m < 5.0 ? "Fail" : "Pass") << '\n';
    }
    return result.str();
}
