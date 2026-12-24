# Daemon

A local website for practising C++ systems and quant developer interviews: coding problems with a judge, and multiple choice questions with explanations. It's for one person on one computer, and works offline.

## Requirements

- Node 24 or later
- On Windows, WSL with an Ubuntu distribution that has g++ 13 or later and python3: `sudo apt install g++ python3`

## Start

```
npm install    # first time only
npm start
```

Then open http://localhost:4173. Press Ctrl+C in the terminal to stop.

| Setting (environment variable) | Default |
|---|---|
| `PORT` | `4173` |
| `DATA_DIR`, where progress is kept | `data` |
| `WSL_DISTRO` | `Ubuntu` |

## Shortcuts

| Where | Keys |
|---|---|
| Problem page | Ctrl+Enter to run, Ctrl+Shift+Enter to submit, Escape then Tab to leave the editor |
| Questions | 1 to 4 to answer, Enter for the next question |
| Problem list | / to search |

## How the judge works

The server passes your code to `judge/judge.py`, which compiles it in WSL as C++20 along with the problem's `tests.cpp`, and starts one process per test. **Run** uses the sample tests. **Submit** uses them all.

- Functional tests run with AddressSanitizer, UndefinedBehaviorSanitizer and leak detection.
- Thread tests run with ThreadSanitizer.
- Speed tests run at `-O2` with no sanitizers. Close heavy programs first, since they affect the timing.

Thread and speed tests are skipped until the functional tests pass. Submissions run one at a time.

The judge is not a sandbox: your code runs with your own permissions. The server only listens on this computer and refuses requests from other websites. Don't expose it to a network.

## Progress

Everything is in `data/progress.json`: your code, submissions and answers. Copy that file to back it up.

- **Reset progress**, at the bottom of the dashboard, keeps a copy as `data/progress.backup-<time>.json`. To go back to it, stop the server and rename it to `progress.json`.
- If the file is ever damaged, it's kept as `data/progress.damaged-<time>.json`, and the site tells you.

Hints shown, the timer, the theme and the layout are kept in the browser.

## Adding content

Problems are folders in `problems/`, and questions are JSON files in `mcq/`. `docs/authoring.md` describes both. Reload the page to see changes. Check them with:

```
npm run validate                    # everything
npm run validate -- spsc-queue      # one problem
npm run validate -- cpu.json        # one question file
```

Anything unfinished is left out, and listed at the bottom of the dashboard.

## Troubleshooting

- **The judge couldn't run.** Check that `wsl -d Ubuntu -- g++ --version` and `wsl -d Ubuntu -- python3 --version` both work. If the distribution has another name (see `wsl -l`), set `WSL_DISTRO`. If WSL has stopped responding, run `wsl --shutdown` and try again.
- **The first run is slow.** WSL is starting. Later runs are quicker.
- **Port already in use.** The site may already be running in another terminal. Otherwise set `PORT`, for example `$env:PORT=5000; npm start` in PowerShell.
- **"Unknown host".** Use `localhost` or `127.0.0.1` in the address, not the computer's name.
- **A blank page or missing files.** Run `npm install`.
