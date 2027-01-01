# SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
"""Check tracked public inputs without staging, packaging or publishing files."""

import posixpath
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = re.compile(
    r"(^|/)(out|build|[.]local|[.]vs|maxsdk|sdk)/"
    r"|(^|/)(AGENTS|Next_Session_Prompt|TECTON-KIT-PROPOSAL)[.]md$"
    r"|[.](exe|dll|dlm|dlo|gup|pdb|lib|obj|so|a|o|max|log|pfx|gguf|onnx)$",
    re.I,
)


def issues(files):
    for name in sorted(files):
        if PRIVATE.search(name):
            yield f"Unexpected public input {name}"
    required = {"LICENSE", "NOTICE", "AUTHORS.md", "THIRD_PARTY_NOTICES.md", "README.md"}
    for name in sorted(required - files):
        yield f"Missing {name}"
    if "NOTICE" in files and "Mohammadreza Mohseni" not in read("NOTICE"):
        yield "Missing original attribution in NOTICE"
    adapter = "src/integrations/max2027"
    cmake = read(f"{adapter}/CMakeLists.txt")
    modules = re.findall(r"tecton_max_plugin\((\w+)\s+(\w+)\s+(\.dl[om])\)", cmake)
    if {suffix for _, _, suffix in modules} != {".dlo", ".dlm"}:
        yield "Expected a native object and modifier"
    for constructor, source, suffix in modules:
        module = constructor + suffix
        if f'L"{constructor}"' not in read(f"{adapter}/{source}.cpp"):
            yield f"Check the MAXScript constructor for {module}"
        for name in ("scripts/load-max2027.ms", "scripts/start-max2027.ps1",
                     "scripts/test-max2027.ps1", "docs/max2027.md"):
            if module not in read(name):
                yield f"Missing {module} in {name}"
        if f"#{constructor}," not in read("scripts/load-max2027.ms"):
            yield f"Missing loader registration for {constructor}"
    versions = re.findall(r"plugins/(v[0-9]+)", cmake)
    if len(versions) != 2 or len(set(versions)) != 1:
        yield "Inconsistent native output directories"
    else:
        for name, prefix in [
            ("README.md", "development preview · "),
            ("docs/roadmap.md", "**"),
            ("docs/pattern.md", "Tecton Pattern "),
            ("docs/max2027.md", "plugins/"),
            ("scripts/test-max2027.ps1", "plugins/"),
            ("scripts/start-max2027.ps1", "plugins/"),
            ("scripts/start-max2027.ps1", "tecton-"),
            ("scripts/test-nitrous.ps1", "tecton-"),
            ("scripts/load-max2027.ms", "plugins/"),
        ]:
            text = read(name).replace(chr(92) * 2, "/").replace(chr(92), "/")
            if not re.search(re.escape(prefix + versions[0]) + r"(?![0-9])", text):
                yield f"Missing {versions[0]} in {name}"
    for name in sorted(files):
        if not (name == "README.md" or name.startswith("docs/") and name.endswith(".md")):
            continue
        for url in re.findall(r'(?:\]\(|(?:href|src)=")([^)"]+)', read(name)):
            parsed = urlsplit(url)
            if parsed.scheme or parsed.netloc or not parsed.path:
                continue
            path = posixpath.normpath(posixpath.join(posixpath.dirname(name), unquote(parsed.path)))
            if path not in files and not any(item.startswith(path + "/") for item in files):
                yield f"Untracked link in {name} -> {url}"


def read(name):
    return (ROOT / name).read_text(encoding="utf-8")


if __name__ == "__main__":
    tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT)
    files = set(tracked.decode("utf-8").split(chr(0))) - {""}
    failures = list(issues(files))
    if failures:
        sys.exit(chr(10).join(failures))
    print(f"Source checks passed for {len(files)} tracked files")
