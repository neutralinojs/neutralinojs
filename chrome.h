#ifndef NEU_CHROME_H
#define NEU_CHROME_H

#include <string>
#include <vector>

#include "lib/json/json.hpp"

using namespace std;
using json = nlohmann::json;

namespace chrome {

bool init(const json &input);
void exit(int code);

} // namesapce chrome

#endif // #define NEU_CHROME_H

