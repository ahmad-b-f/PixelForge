"""Read-only checks for the PixelForge repository. Run from the Git root."""

import configparser
from pathlib import Path
import re
import subprocess


def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()


def require(condition, message):
    if not condition:
        raise SystemExit(f"FAIL: {message}")


def check_links(path, content):
    count = 0
    content = re.sub(r"^```.*?^```[ \t]*$", "", content, flags=re.M | re.S)
    for link in re.findall(r"\]\(([^)]+)\)", content):
        target = link.split("#")[0]
        if not target or "://" in target or target.startswith("mailto:"):
            continue
        resolved = (path.parent / target).resolve()
        require(resolved.is_relative_to(Path.cwd()) and resolved.exists(),
                f"{path} has a broken local link to {target}")
        count += 1
    return count


def main():
    require(Path(git("rev-parse", "--show-toplevel")).resolve() == Path.cwd(),
            "run from the repository root")
    private = [".env", "masterprompt.md", "frontend/.env.local",
               "frontend/masterprompt.md", "backend/data/sample", "backend/build/app",
               "build/object", "test.key", "credentials.json", "notes.tmp"]
    ignored = git("check-ignore", "--no-index", "--", *private).splitlines()
    require(set(ignored) == set(private), "missing exclusion rule")
    require(not git("ls-files", "--", ".env", "masterprompt.md", "*/masterprompt.md"),
            "private file in index")
    require(not git("ls-files", "--cached", "--ignored", "--exclude-standard"),
            "ignored files present in index")
    for name in private[:2]:
        require(git("check-attr", "export-ignore", "--", name).endswith(": set"),
                f"archive rule missing for {name}")
    require(git("check-attr", "eol", "--", "README.md").endswith(": lf"), "line endings")
    require(Path(".env.example").read_text(encoding="utf-8").splitlines()[-1]
            == "PIXELFORGE_MASTER_PROMPT=", "expected blank template setting")
    rules = Path(".dockerignore").read_text(encoding="utf-8").splitlines()
    require([r for r in rules if r and not r.startswith("#")] == ["**"],
            "review root Docker context policy")
    config = configparser.ConfigParser()
    config.read_string("[global]\n" + Path(".editorconfig").read_text(encoding="utf-8"))
    require(config.getboolean("global", "root") and config["*"]["end_of_line"] == "lf"
            and config["*"]["charset"] == "utf-8", "editor defaults")

    files = git("ls-files", "--cached", "--others", "--exclude-standard").splitlines()
    required = {".gitignore", ".editorconfig", ".gitattributes", ".env.example",
                ".dockerignore", "README.md", "CONTRIBUTING.md", "CHANGELOG.md",
                ".github/pull_request_template.md", "scripts/check-foundation.py",
                "docs/architecture/system-design.md", "docs/progress/M01.md"}
    required.update(f"{tier}/README.md" for tier in
                    ("frontend", "backend", "deployment", "contracts", "tests"))
    require(required <= set(files), f"missing public files: {required - set(files)}")
    links = 0
    for name in sorted(required):
        path = Path(name)
        data = path.read_bytes()
        require(data.endswith(b"\n") and b"\r" not in data, f"check LF in {name}")
        content = data.decode("utf-8")
        if path.suffix == ".md":
            links += check_links(path, content)
    readme = Path("README.md").read_text(encoding="utf-8")
    modules = re.findall(r"^\| M(\d\d) \|", readme, re.M)
    require(modules == [f"{i:02}" for i in range(1, 31)], "module order or count")
    owners = re.findall(r"^\| \d+ \| [^|]+ \| (P[12]) \|", readme, re.M)
    require(owners.count("P1") == 7 and owners.count("P2") == 8, "DSA ownership")
    print(f"PASS: {len(required)} foundation files, {links} local links, "
          f"{len(private)} exclusions, configuration, 30 modules and 15 assignments")


if __name__ == "__main__":
    main()
