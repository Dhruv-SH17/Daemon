#!/bin/bash
# Installs NumPy and pandas for the Python problems, in an environment of their own.
# Usage: npm run setup-python
# It needs no password, and changes nothing outside its folder. To undo it, delete that folder.
set -euo pipefail
ENV_DIR="$HOME/.local/share/daemon-python"
PACKAGES=(numpy==2.5.5 pandas==3.1.2)

python3 -m venv --without-pip "$ENV_DIR"
# Ubuntu leaves pip out of its Python, so fetch it from PyPI and check it against the hash that PyPI lists.
wheel_dir=$(mktemp -d)
trap 'rm -rf "$wheel_dir"' EXIT
wheel=$("$ENV_DIR/bin/python" -I - "$wheel_dir" <<'PY'
import hashlib, json, pathlib, sys, urllib.request
with urllib.request.urlopen("https://pypi.org/pypi/pip/json", timeout=60) as r:
    file = next(u for u in json.load(r)["urls"] if u["packagetype"] == "bdist_wheel")
with urllib.request.urlopen(file["url"], timeout=60) as r:
    data = r.read()
if hashlib.sha256(data).hexdigest() != file["digests"]["sha256"]:
    sys.exit("The download of pip was damaged. Try again.")
path = pathlib.Path(sys.argv[1]) / file["filename"]
path.write_bytes(data)
print(path)
PY
)
"$ENV_DIR/bin/python" "$wheel/pip" --python "$ENV_DIR/bin/python" install --quiet --disable-pip-version-check --only-binary :all: "${PACKAGES[@]}"
"$ENV_DIR/bin/python" -c 'import numpy, pandas; print(f"Ready: NumPy {numpy.__version__} and pandas {pandas.__version__}")'
