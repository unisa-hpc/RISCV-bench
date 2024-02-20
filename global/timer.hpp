#include <stdio.h>
#include <chrono>
#include <stdio.h>

using time_point = std::chrono::time_point<std::chrono::high_resolution_clock>;

time_point get_time()
{
    return std::chrono::high_resolution_clock::now();
}

// Returns the number of microseconds elapsed between the two specified times
float elapsed_time(time_point start_time, time_point end_time)
{
    return std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();
}
