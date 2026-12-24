`fork` returns 0 in the child and the child's id in the parent. The child runs `f`, then calls `_exit`. Every path through the child must end there: if an exception escaped, or the function returned, there would be two processes running the caller's code.

`waitpid` packs two facts into one integer: how the child ended, and the code or signal. Reading `WEXITSTATUS` without checking `WIFEXITED` turns a crash into exit code 0.

The wait also removes the zombie, which is the small record that the kernel keeps until the parent has read the status.

**Say it aloud:** "The child leaves with `_exit`, because `exit` would flush the parent's stdio buffers a second time."
