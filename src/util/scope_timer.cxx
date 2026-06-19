#include "scope_timer.hxx"

#include <stdio.h>
#include <GLFW/glfw3.h>

timer_map_t global_timers;

scope_timer::scope_timer(double& elapsed_output, bool add)
    : elapsed_output(elapsed_output), add(add)
{
    start_time = glfwGetTime();
}

scope_timer::scope_timer(timer_map_t& map, const char* name, bool add)
// I've never seen the "," operator used in the wild, so I think this warrants
// an explanation. "," does nothing but has the lowest operator precedence, so
// the last part after the "," is the result of the expression.
// So this initializer runs the map insertion, then assigns the reference from ".at()".
// - torph
    : elapsed_output((map.insert({name, 0}), map.at(name))), add(add)
{
    start_time = glfwGetTime();
}

scope_timer::scope_timer(const char* name, bool add) : scope_timer(global_timers, name, add) {
}

scope_timer::~scope_timer() {
    if (add) {
        elapsed_output += glfwGetTime() - start_time;
    } else {
        elapsed_output = glfwGetTime() - start_time;
    }
}

double scope_timer::current_elapsed() {
    return glfwGetTime() - start_time;
}

void print_timings() {
    for (const auto& pair : global_timers) {
        printf("%s: %lfms\n", pair.first.c_str(), pair.second * 1000.0);
    }
    printf("\n");

}