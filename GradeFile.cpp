#include "GradeFile.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
bool isHeader(const std::vector<std::string>& fields) {
    return fields.size() >= 3 &&
           ((fields.front() == "FirstName" && fields[1] == "LastName" &&
             fields.back() == "Exam") ||
            (fields.front() == "Name" && fields[1] == "Surname" &&
             fields.back() == "Exam") ||
            (fields.front() == "Vardas" && fields[1] == "Pavarde" &&
             fields.back() == "Egz."));
}

int parseMark(const std::string& field, std::size_t lineNumber) {
    std::istringstream parser(field);
    int mark;
    char extra;
    if (!(parser >> mark) || (parser >> extra) || mark < 1 || mark > 10) {
        throw std::runtime_error("Invalid mark on line " + std::to_string(lineNumber) +
                                 ": " + field);
    }
    return mark;
}
}

StudentFileReader::StudentFileReader(std::istream& in)
    : input_(in), lineNumber_(0), headerWidth_(0), firstRecord_(true) {}

bool StudentFileReader::next(Person& student) {
    std::string line, field;
    while (std::getline(input_, line)) {
        ++lineNumber_;
        std::istringstream row(line);
        std::vector<std::string> fields;
        while (row >> field) {
            fields.push_back(field);
        }
        if (fields.empty()) {
            continue;
        }
        if (firstRecord_ && isHeader(fields)) {
            headerWidth_ = fields.size();
            firstRecord_ = false;
            continue;
        }
        firstRecord_ = false;
        if (fields.size() < 3 || (headerWidth_ && fields.size() != headerWidth_)) {
            throw std::runtime_error("Wrong number of fields on line " +
                                     std::to_string(lineNumber_) + ".");
        }
        std::vector<int> homework;
        for (std::size_t i = 2; i + 1 < fields.size(); ++i) {
            homework.push_back(parseMark(fields[i], lineNumber_));
        }
        const int exam = parseMark(fields.back(), lineNumber_);
        student = Person(fields[0], fields[1], homework, exam);
        return true;
    }
    if (!input_.eof()) {
        throw std::runtime_error("The student file could not be read completely.");
    }
    return false;
}

std::vector<Person> readStudents(std::istream& in) {
    std::vector<Person> students;
    StudentFileReader reader(in);
    Person student;
    while (reader.next(student)) {
        students.push_back(student);
    }
    if (students.empty()) {
        throw std::runtime_error("The student file contains no student records.");
    }
    return students;
}

bool compareByName(const Person& left, const Person& right) {
    if (left.surname() == right.surname()) {
        return left.name() < right.name();
    }
    return left.surname() < right.surname();
}

void writeGradeTable(std::ostream& out, const std::vector<Person>& students) {
    std::size_t nameWidth = 12, surnameWidth = 12;
    for (std::size_t i = 0; i < students.size(); ++i) {
        nameWidth = std::max(nameWidth, students[i].name().size() + 2);
        surnameWidth = std::max(surnameWidth, students[i].surname().size() + 2);
    }
    const std::ios::fmtflags flags = out.flags();
    const std::streamsize precision = out.precision();
    out << std::left << std::setw(nameWidth) << "First name"
        << std::setw(surnameWidth) << "Surname" << std::right
        << std::setw(14) << "Final (Avg.)" << std::setw(14) << "Final (Med.)" << '\n'
        << std::string(nameWidth + surnameWidth + 28, '-') << '\n'
        << std::fixed << std::setprecision(2);
    for (std::size_t i = 0; i < students.size(); ++i) {
        const Person& student = students[i];
        out << std::left << std::setw(nameWidth) << student.name()
            << std::setw(surnameWidth) << student.surname() << std::right
            << std::setw(14) << student.finalAverage()
            << std::setw(14) << student.finalMedian() << '\n';
    }
    out.flags(flags);
    out.precision(precision);
}
