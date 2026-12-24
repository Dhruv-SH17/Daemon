The steps are always the same: `pipe`, `fork`, `dup2` in the child, close every copy that you don't need, exec, read to the end, wait.

Two mistakes cause a hang rather than an error:

- **Forgetting to close the write end in the parent.** The pipe still has a writer, so `read` waits for ever.
- **Waiting before reading.** Once the output passes 64 KiB, the child blocks in `write`, and the parent blocks in `waitpid`. This passes every test with a short output.

**Say it aloud:** "End of file on a pipe means that every copy of the write end is closed, including mine."
