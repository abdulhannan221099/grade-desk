#ifndef GRADE_FILE_H
#define GRADE_FILE_H

#include "Person.h"

#include <iosfwd>
#include <vector>

// The optional header declares the expected number of marks in each row.
class StudentFileReader {
public:
    explicit StudentFileReader(std::istream& in);
    bool next(Person& student);

private:
    std::istream& input_;
    std::size_t lineNumber_;
    std::size_t headerWidth_;
    bool firstRecord_;
};

std::vector<Person> readStudents(std::istream& in);
bool compareByName(const Person& left, const Person& right);
void writeGradeTable(std::ostream& out, const std::vector<Person>& students);

#endif
