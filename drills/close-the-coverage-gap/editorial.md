Coverage says which lines **ran**. It doesn't say whether a test would notice if they were wrong. All four checks in the starter use times far from any edge, so `<` and `<=` give the same answer.

For each comparison, test the value where the answer changes and its neighbour: 569 and 570, then 959 and 960. That's **boundary value analysis**. Do it for each kind of session, and add the special case where `open == close`.

Deliberately breaking code to see whether the tests notice is called **mutation testing**. It's what this drill does to your checks, and you can do it by hand: change one operator, and a test should fail.

**Say it aloud:** "Low coverage proves that something is untested. High coverage doesn't prove that it's tested."
