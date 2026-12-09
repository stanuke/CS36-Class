#include <iostream>

class Test
{
  private:
    float grade;

  public:
    void setGrade(float g)
    {
        grade = g;
    }

    float getGrade()
    {
        return grade;
    }
};

int main(void)
{
    float num = {0};
    std::cout << "\n";
    std::cout << "Grade for test5 is: ";
    std::cin >> num;
    std::cout << "\n";
    Test test5;
    test5.setGrade(num);
    // std::cout << "test5 grade value is:" << test5.getGrade() << "\n";
    return 0;
}

// TODO (LATER): can i use gnu or linux compiler to compile cpp code?
/*
    Answer: No I can't, because the use of "Undefined symbols for architecture arm64"
    The reasoning being that the gcc compiler only works for c because of the library.
    The arm64 library doesn't support the value.
*/