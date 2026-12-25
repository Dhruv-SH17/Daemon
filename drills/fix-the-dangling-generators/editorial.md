**`fields`** took a `const std::string&`. The frame gets a copy of each parameter, but the copy of a reference is still a reference. The temporary message dies at the end of the statement that made the generator, before the loop starts. Take the string by value, so that the frame owns it.

**`ladder`** made a lambda that captures, and called it as a coroutine. The body reads `best` and `tick` through the lambda's `this` pointer. The lambda was a local variable, so it's gone when `ladder` returns. Making `ladder` itself the coroutine puts both values in the frame. If you need a lambda, pass the values as parameters instead of capturing them.

A `string_view` parameter would have the first problem too.

**Say it aloud:** "A coroutine takes its parameters by value, unless I can show that the caller waits for it to finish. And I don't call a capturing lambda as a coroutine unless the lambda outlives it."
