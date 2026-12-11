#include "Person.h"

#include <algorithm>
#include <iomanip>
#include <istream>
#include <numeric>
#include <ostream>
#include <sstream>

namespace {
bool readMark(std::istream& in, int& mark, int minimum) {
    std::string token;
    if (!(in >> token)) {
        return false;
    }
    std::istringstream parser(token);
    char extra;
    if (!(parser >> mark) || (parser >> extra) || mark < minimum || mark > 10) {
        in.setstate(std::ios::failbit);
        return false;
    }
    return true;
}
}

Person::Person() : exam_(0) {}

Person::Person(const std::string& name, const std::string& surname,
               const std::vector<int>& homework, int exam)
    : name_(name), surname_(surname), homework_(homework), exam_(exam) {}

Person::Person(const Person& other)
    : name_(other.name_), surname_(other.surname_), homework_(other.homework_),
      exam_(other.exam_) {}

Person& Person::operator=(const Person& other) {
    if (this != &other) {
        name_ = other.name_;
        surname_ = other.surname_;
        homework_ = other.homework_;
        exam_ = other.exam_;
    }
    return *this;
}

Person::~Person() {
    // Strings and the vector release their own storage.
}

const std::string& Person::name() const { return name_; }
const std::string& Person::surname() const { return surname_; }
const std::vector<int>& Person::homework() const { return homework_; }
int Person::exam() const { return exam_; }

double Person::finalAverage() const {
    double average = 0.0;
    if (!homework_.empty()) {
        average = std::accumulate(homework_.begin(), homework_.end(), 0.0)
                  / homework_.size();
    }
    return 0.4 * average + 0.6 * exam_;
}

double Person::finalMedian() const {
    double median = 0.0;
    if (!homework_.empty()) {
        std::vector<int> sorted(homework_);
        std::sort(sorted.begin(), sorted.end());
        const std::size_t middle = sorted.size() / 2;
        median = sorted[middle];
        if (sorted.size() % 2 == 0) {
            median = (sorted[middle - 1] + sorted[middle]) / 2.0;
        }
    }
    return 0.4 * median + 0.6 * exam_;
}

std::istream& operator>>(std::istream& in, Person& person) {
    std::string name, surname;
    if (!(in >> name >> surname)) {
        return in;
    }

    std::vector<int> marks;
    int mark;
    while (readMark(in, mark, 0) && mark != 0) {
        marks.push_back(mark);
    }
    int exam;
    if (in && readMark(in, exam, 1)) {
        person = Person(name, surname, marks, exam);
    }
    return in;
}

std::ostream& operator<<(std::ostream& out, const Person& person) {
    const std::ios::fmtflags flags = out.flags();
    const std::streamsize precision = out.precision();
    out << person.name_ << ' ' << person.surname_ << ": "
        << std::fixed << std::setprecision(2) << person.finalAverage();
    out.flags(flags);
    out.precision(precision);
    return out;
}
