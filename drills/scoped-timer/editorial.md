The timer holds the start time and a pointer to the total. A null pointer means there's nothing left to record, which covers `stop`, double `stop` and moved-from timers with one check. `std::exchange` clears the old pointer in the same expression.

Use `steady_clock`, never `system_clock`: time synchronisation can move the latter backwards.

Taking the clock as a template parameter costs nothing at run time and makes the class testable. That's worth pointing out in an interview.
