#include <cstdint> 
#include <ctime>
#include <string> 
#include <iostream> 

using Currency = std::int64_t; 

struct Portfolio {
    Currency usd; 
    double quantity; 
};

struct Purchase {
    Currency purchased;
    std::time_t result = std::time(nullptr);
};

struct Fruit {
    std::string name; 
    double price;
};

struct Player {
    //TODO: initialize crates of fruits owned, name, and total return so far 
    
};

int main(void){

}