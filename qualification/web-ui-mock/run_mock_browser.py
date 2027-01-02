"""Run the file-only mock DOM fixture in an installed Chromium browser.

Normal browser sandbox is retained. Output is a fresh caller-owned directory;
profiles are not part of the exported evidence. No server or device connection.
"""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", required=True)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    browser = shutil.which(args.browser)
    if not browser:
        raise SystemExit("Existing browser executable unavailable")
    source = Path(__file__).resolve().parent
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    test = output / "fixture"
    test.mkdir()
    for name in ("index.html", "style.css", "registry.generated.js", "demo-model.js",
                 "app.js", "browser_fixture.js"):
        shutil.copyfile(source / name, test / name)
    html = (test / "index.html").read_text(encoding="utf-8")
    if html.count("</head>") != 1:
        raise RuntimeError("Expected exact single head closure")
    # Only the disposable fixture copy gains the extra test script. The five
    # candidate asset bytes remain unchanged, and the original CSP stands.
    (test / "index.html").write_text(
        html.replace("</head>", '<script defer src="browser_fixture.js"></script>\n</head>'),
        encoding="utf-8")
    reports = []
    for width, height in ((1280, 850), (375, 800)):
        profile = output / f"profile-{width}"
        command = [browser, "--headless=new", "--disable-background-networking", "--no-first-run",
                   "--disable-default-apps", "--disable-sync", "--disable-extensions", "--disable-gpu",
                   "--host-resolver-rules=MAP * ~NOTFOUND", "--no-proxy-server", f"--user-data-dir={profile}",
                   f"--window-size={width},{height}", "--virtual-time-budget=1000", "--dump-dom",
                   (test / "index.html").as_uri()]
        try:
            result = subprocess.run(command, capture_output=True, timeout=35)
            stdout, stderr, status = result.stdout, result.stderr, result.returncode
        except subprocess.TimeoutExpired as exc:
            stdout, stderr, status = exc.stdout or b"", exc.stderr or b"", "TIMEOUT"
        (output / f"dom-{width}.html").write_bytes(stdout)
        (output / f"browser-{width}.stderr").write_bytes(stderr)
        match = re.search(rb'<body[^>]*data-test-status="pass"[^>]*data-test-checks="(\d+)"'
                          rb'[^>]*data-test-viewport="(\d+)"', stdout)
        checks = int(match[1]) if match else 0
        viewport = int(match[2]) if match else None
        passed = status == 0 and checks == 24 and viewport is not None and (
            viewport > 760 if width > 760 else 0 < viewport <= 760)
        report = {"requested_width": width, "actual_viewport_width": viewport,
                  "exit_status": status, "fixture_checks": checks, "required_checks": 24,
                  "result": "PASS" if passed else "FAIL"}
        print(json.dumps(report, sort_keys=True))
        reports.append(report)
    receipt = {"kind": "file-only-mock-browser-dom-fixture", "reports": reports,
               "actual_keyboard_input": "NOT RUN", "assistive_technology": "NOT RUN",
               "product_network": "NOT RUN", "physical": "NOT RUN", "product": "NOT RUN"}
    (output / "browser-receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n",
                                                encoding="utf-8")
    return 0 if all(r["result"] == "PASS" for r in reports) else 1


if __name__ == "__main__":
    raise SystemExit(main())
