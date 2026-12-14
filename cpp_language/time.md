Old-style:
time_t = usually signed int, seconds after unix epoch

Modern: <chrono>
steady_clock::now() -> steady_clock::time_point
system_clock::now() -> system_clock::time_point

Arithmetic
-> steady_clock::duration (generic intern representation)
-> duration<double, milli>.count() for standard type

