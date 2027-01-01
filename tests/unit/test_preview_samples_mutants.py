"""Compile isolated preview projector faults; never touch a production header."""
import pathlib
import subprocess
import sys
import tempfile


def main():
    root = pathlib.Path(sys.argv[1]).resolve(strict=True)
    compiler = pathlib.Path(sys.argv[2]).absolute()
    relative = "luma/render/preview_samples.hpp"
    original = (root / "firmware/components/render/include" / relative).read_text(encoding="utf-8")
    cases = (
        ("zero span misclassified", "if (codes.empty() || admitted_capacity == 0) return R::failure(Status::invalid);",
         "if (codes.empty() || admitted_capacity == 0) return R::failure(Status::unsupported);", 1),
        ("zero capacity misclassified", "if (codes.empty() || admitted_capacity == 0)",
         "if (codes.empty())", 2),
        ("capacity limit relaxed by one", "if (codes.size() > admitted_capacity)",
         "if (codes.size() > std::uint64_t{admitted_capacity} + 1U)", 3),
        ("zero pixel index accepted", "if (pixels == 0 || sample >= preview_sample_count)",
         "if (sample >= preview_sample_count)", 4),
        ("sample upper bound ignored", "if (pixels == 0 || sample >= preview_sample_count)",
         "if (pixels == 0)", 5),
        ("fraction dropped", "((last % intervals) * sample) / intervals", "0U", 6),
        ("channel copy incorrect", "result[sample] = codes[detail::preview_index_unchecked(pixels, sample)];",
         "{auto c = codes[detail::preview_index_unchecked(pixels, sample)]; result[sample] = {c.b,c.g,c.r};}", 8),
        ("exact capacity denied", "if (codes.size() > admitted_capacity)",
         "if (codes.size() >= admitted_capacity)", 8),
    )
    with tempfile.TemporaryDirectory(prefix="luma-preview-mutants-") as temp:
        work = pathlib.Path(temp)
        header = work / relative
        header.parent.mkdir(parents=True)
        binary = work / "preview-probe"
        for label, anchor, replacement, expected in cases:
            if original.count(anchor) != 1:
                raise AssertionError(f"ambiguous/missing mutation: {label}")
            header.write_text(original.replace(anchor, replacement), encoding="utf-8")
            subprocess.run([str(compiler), "-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti",
                            "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion", "-Werror",
                            "-I", str(work),
                            "-I", str(root / "firmware/components/contracts/include"),
                            str(root / "tests/unit/preview_samples_test.cpp"), "-o", str(binary)],
                           check=True, timeout=30)
            actual = subprocess.run([str(binary)], capture_output=True, text=True, timeout=10)
            if actual.returncode != expected or actual.stderr.strip() != f"assertion {expected}":
                raise AssertionError(f"{label}: expected assertion {expected}, got "
                                     f"{actual.returncode}/{actual.stderr!r}")
            print(f"{label}: rejected (exit {expected})")
    print("preview projector: 8 exact-exit mutants PASS")


if __name__ == "__main__":
    main()

