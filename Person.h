#ifndef PERSON_H
#define PERSON_H

#include <iosfwd>
#include <string>
#include <vector>

class Person {
public:
    Person();
    Person(const std::string& name, const std::string& surname,
           const std::vector<int>& homework, int exam);
    Person(const Person& other);
    Person& operator=(const Person& other);
    ~Person();

    const std::string& name() const;
    const std::string& surname() const;
    const std::vector<int>& homework() const;
    int exam() const;
    double finalAverage() const;
    double finalMedian() const;

    friend std::istream& operator>>(std::istream& in, Person& person);
    friend std::ostream& operator<<(std::ostream& out, const Person& person);

private:
    std::string name_;
    std::string surname_;
    std::vector<int> homework_;
    int exam_;
};

#endif
