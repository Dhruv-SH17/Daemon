The recipe has four steps, and each one covers a different failure:

| Step | Without it |
|---|---|
| Write to a temporary file | A crash halfway leaves half a file |
| `fsync` the file | The new name can reach the disk before the data, leaving an empty or partial file |
| `rename` over the old name | Readers could see a moment with no file |
| `fsync` the directory | After a power cut, the old file may be back, although you reported success |

The temporary file must be in the same directory because `rename` can't cross file systems: it fails with `EXDEV`.

If `fsync` fails, don't call it again and hope. Linux may already have marked the pages clean, so a second call can succeed although the data never reached the disk. Treat the write as lost, and start again from your own copy.

`mkostemp` creates the file with mode 0600. A real version would also copy the old file's permissions.

**Say it aloud:** "Write, fsync the file, rename, fsync the directory."
