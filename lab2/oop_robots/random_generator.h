#ifndef OOP_ROBOTS_RANDOM_GENERATOR_H_
#define OOP_ROBOTS_RANDOM_GENERATOR_H_

#include <random>

namespace robots {

class RandomGenerator {
 public:
	RandomGenerator();

	int GetInt(int min_value, int max_value);

 private:
	std::mt19937 generator_;
};

}  

#endif  
