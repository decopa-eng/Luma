#!/usr/bin/env python3
"""EV162B paired Xtensa relocatable object comparison. Never link or execute."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys

BASELINE = "8b7fedbd0469febe291a6add5a0668cc3e1285eb"
BASELINE_TREE = "336e5bcc8cf61d7ddb1d304ce76f3f26bbc0fb36"
SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
SDK_TREE = "798452144f9675ca32cd3700eac2f0b961da279a"
COMPILER_SHA256 = "f556eb8b42ff8c0bb748243afa391a216b3482b7d3724e5c2aa6870952b76b74"
EXPECTED = {
    "baseline": {
        "luma/domain/strip_mapping.hpp": "7e208cc8fe54f76fa51be3e3f62605f8c1110165",
        "luma/effects/basic_effects.hpp": "65dce77cf5a3148384e5a440c1efb3a7fa5ad547",
    },
    "candidate": {
        "luma/domain/strip_mapping.hpp": "1a1a5477a68528fc5b9aed9e72cdb79903ced00a",
        "luma/effects/basic_effects.hpp": "1565c940666d5066bf5d0ddfadb333220a73a8c7",
    },
}
PROBE_BLOB = "a3e120bd34bb54fa3fabe7db7cf6902a9fa16c82"
WRAPPERS = ("luma_static_gradient_positions", "luma_static_prepared_gradient")
FLAGS = ("-std=c++20", "-Os", "-mlongcalls", "-ffunction-sections", "-fdata-sections", "-fstack-usage",
         "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion",
         "-Werror", "-pedantic", "-DLUMA_TARGET_STATIC")

# Exact libgcc 64-bit div/mod spellings. Report relocation records as emitted,
# not counts of calls or a call-graph/target-time claim.
HELPER = re.compile(r"(?<![\w])__(?:u?divmod|u?div|u?mod)di[34](?![\w])")
SECTION = re.compile(r"^RELOCATION RECORDS FOR \[(.+)\]:$")
RELOCATION = re.compile(r"^([0-9a-fA-F]+)\s+(\S+)\s+(.+)$")
DECIMAL = re.compile(r"[0-9]+")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def git_blob(path):
    raw = path.read_bytes()
    return hashlib.sha1(f"blob {len(raw)}\0".encode()+raw).hexdigest()


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def section_sizes(raw):
    out = {}
    for line in raw.splitlines():
        fields = line.split()
        if not fields or not fields[0].startswith((".text",".literal")):
            continue
        require(len(fields)==3 and DECIMAL.fullmatch(fields[1]) is not None and
                DECIMAL.fullmatch(fields[2]) is not None, "Invalid size table row")
        require(fields[0] not in out, "Duplicate code/literal section")
        out[fields[0]] = int(fields[1])
    require(out and sum(v for k,v in out.items() if k.startswith(".text"))>0,
            "Missing nonzero .text sections")
    return {"sections":out,
            "text_bytes":sum(v for k,v in out.items() if k.startswith(".text")),
            "literal_bytes":sum(v for k,v in out.items() if k.startswith(".literal"))}


def retained_wrappers(raw):
    out = {}
    for line in raw.splitlines():
        fields = line.split(maxsplit=3)
        if len(fields)!=4 or fields[3] not in WRAPPERS:
            continue
        address,size,kind,name = fields
        require(name not in out and kind=="T" and int(size,16)>0, "Invalid wrapper symbol")
        out[name] = {"address":int(address,16),"bytes":int(size,16),"type":kind}
    require(out.keys()==set(WRAPPERS), "Missing exact retained wrapper symbols")
    return out


def stack_records(raw):
    out = []
    for line in raw.splitlines():
        fields=line.rsplit("\t",2)
        require(len(fields)==3 and DECIMAL.fullmatch(fields[1]) is not None and
                fields[2] in ("static","dynamic","dynamic,bounded"),
                "Unexpected per-function stack record format")
        out.append({"function":fields[0],"bytes":int(fields[1]),"classification":fields[2]})
    require(out,"Missing stack records")
    return out


def wrapper_stack(records):
    out = {}
    for row in records:
        # GCC's .su contains lambda/helper records as well as the C wrappers.
        # A similarly named lambda or a template-instantiation record cannot
        # substitute for the actual source-located wrapper declaration.
        declaration = re.fullmatch(r".*target_probe\.cpp:[0-9]+:[0-9]+:(.+)",row["function"])
        if not declaration:
            continue
        for name in WRAPPERS:
            if re.fullmatch(r"(?:std::uint64_t|uint64_t|unsigned long long|long long unsigned int) "+
                            re.escape(name)+r"\([^()]*\)(?: noexcept)?",declaration[1]):
                require(name not in out,"Duplicate wrapper stack record")
                out[name]=row
    require(out.keys()==set(WRAPPERS),"Missing exact wrapper stack record")
    return out


def helper_relocations(raw):
    sections=set()
    matches=[]
    section=None
    for line in raw.splitlines():
        line=line.strip()
        marker=SECTION.fullmatch(line)
        if marker:
            section=marker[1]
            sections.add(section)
            continue
        row=RELOCATION.fullmatch(line)
        if row is None or section is None:
            continue
        for helper in HELPER.findall(row[3]):
            matches.append({"section":section,"offset":row[1],"relocation":row[2],
                            "symbol":helper,"value":row[3]})
    require(sections, "Relocation section table missing")
    # Longcall helper references may live in .literal.<function>, not .text.
    return {"relocation_sections":sorted(sections),"matches":matches,
            "wrapper_named_section_matches":{
                name:[r for r in matches if r["section"] in (".text."+name,".literal."+name)]
                for name in WRAPPERS}}


def main():
    require(len(sys.argv)==2,"Expected ephemeral work directory")
    work=Path(sys.argv[1]).resolve(strict=True)
    experiment=work/"experiment"
    baseline=work/"baseline"
    sdk=work/"esp-idf"
    sys.path.insert(0,str(experiment/"tools"))
    import run_host_qualification as h
    commit=os.environ["GITHUB_SHA"]
    erows,etree=h.checkout(experiment,commit)
    brows,btree=h.checkout(baseline,BASELINE)
    require(btree==BASELINE_TREE,"Baseline tree identity mismatch")
    h.copy_verified(experiment,None,erows)
    h.copy_verified(baseline,None,brows)
    exp=experiment/"qualification/gradient-position-comparison"
    evidence=work/"evidence"
    evidence.mkdir(exist_ok=False)
    steps=[]
    report={}
    status="FAIL"
    error=None
    tools={}
    env=h.environment()

    def step(name,argv):
        row=h.run([str(v) for v in argv],experiment,env,evidence/(name+".log"),120)
        steps.append(row)
        print(name,row["status"],flush=True)
        require(row["status"]=="PASS",name+" command failed")

    try:
        for variant,entries in EXPECTED.items():
            for rel,digest in entries.items():
                selected=exp/variant/"include"/rel
                require(git_blob(selected)==digest,"Overlay Git blob mismatch: "+str(selected))
                if variant=="baseline":
                    module=rel.split("/")[1]
                    original=baseline/"firmware/components"/module/"include"/rel
                    require(git_blob(original)==digest,"Baseline primary header mismatch: "+str(original))
        require(git_blob(exp/"target_probe.cpp")==PROBE_BLOB,"Probe Git blob mismatch")
        step("sdk-commit",["git","-C",sdk,"rev-parse","HEAD"])
        step("sdk-tree",["git","-C",sdk,"rev-parse","HEAD^{tree}"])
        require((evidence/"sdk-commit.log").read_text().strip()==SDK,"SDK commit mismatch")
        require((evidence/"sdk-tree.log").read_text().strip()==SDK_TREE,"SDK tree mismatch")
        for name in ("g++","size","nm","objdump"):
            tools[name]=shutil.which("xtensa-esp32-elf-"+name)
            require(tools[name] is not None,"Missing Xtensa "+name)
        step("version",[tools["g++"],"--version"])
        step("version-number",[tools["g++"],"-dumpfullversion"])
        step("machine",[tools["g++"],"-dumpmachine"])
        require((evidence/"version-number.log").read_text().strip()=="15.2.0","Compiler version mismatch")
        # The verified ESP32-specific executable reports the generic triplet.
        require((evidence/"machine.log").read_text().strip()=="xtensa-esp-elf","Compiler machine mismatch")
        require(sha256(Path(tools["g++"]))==COMPILER_SHA256,"Compiler SHA-256 mismatch")
        for variant in ("baseline","candidate"):
            dst=work/("compile-"+variant)
            dst.mkdir()
            obj=dst/"target_probe.o"
            deps=dst/"target_probe.d"
            inc=exp/variant/"include"
            flags=list(FLAGS)
            if variant=="candidate":
                flags.append("-DLUMA_CANDIDATE")
            includes=["-I",str(inc)]
            for module in ("contracts","domain","effects"):
                includes+=["-I",str(baseline/"firmware/components"/module/"include")]
            step(variant+"-build",[tools["g++"],*flags,*includes,"-MMD","-MF",deps,
                                   "-c",exp/"target_probe.cpp","-o",obj])
            require(deps.is_file() and not deps.is_symlink(),"Missing dependency witness")
            # Paths here are fixed ephemeral Linux paths without spaces.
            dependency=(deps.read_text().replace("\\\n"," ").split())
            for rel in EXPECTED[variant]:
                require(str(inc/rel) in dependency,"Expected overlay dependency not used: "+rel)
                module=rel.split("/")[1]
                require(str(baseline/"firmware/components"/module/"include"/rel) not in dependency,
                        "Primary header shadowed overlay: "+rel)
            shutil.copyfile(deps,evidence/(variant+"-dependencies.txt"))
            step(variant+"-format",[tools["objdump"],"-f",obj])
            fmt=(evidence/(variant+"-format.log")).read_text().lower()
            require("file format elf32-xtensa-le" in fmt and "architecture: xtensa" in fmt and
                    "has_reloc" in fmt,"Wrong or nonrelocatable ELF object")
            step(variant+"-size",[tools["size"],"-A",obj])
            step(variant+"-symbols",[tools["nm"],"-S","--size-sort","--demangle",obj])
            step(variant+"-undefined",[tools["nm"],"-u",obj])
            step(variant+"-relocations",[tools["objdump"],"-r",obj])
            step(variant+"-disassembly",[tools["objdump"],"-drC",obj])
            stack=list(dst.glob("*.su"))
            require(len(stack)==1 and stack[0].is_file() and not stack[0].is_symlink(),
                    "Missing/ambiguous compiler stack-usage report")
            shutil.copyfile(stack[0],evidence/(variant+"-stack.txt"))
            stack_rows=stack_records(stack[0].read_text())
            report[variant]={
                "object_sha256":sha256(obj),
                "section_sizes":section_sizes((evidence/(variant+"-size.log")).read_text()),
                "retained_wrappers":retained_wrappers((evidence/(variant+"-symbols.log")).read_text()),
                "stack_records":stack_rows,
                "wrapper_stack":wrapper_stack(stack_rows),
                "division_helper_relocations":helper_relocations((evidence/(variant+"-relocations.log")).read_text()),
            }
        status="PASS"
    except (OSError,ValueError,RuntimeError) as exc:
        error=repr(exc)
    unchanged=(h.checkout(experiment,commit)==(erows,etree) and h.checkout(baseline,BASELINE)==(brows,btree))
    h.copy_verified(experiment,None,erows)
    h.copy_verified(baseline,None,brows)
    if not unchanged:
        status="FAIL"
    receipt={"schema":1,"kind":"isolated-xtensa-gradient-coordinate-object-comparison",
        "status":status,"commit":commit,"tree":etree,"baseline_commit":BASELINE,"baseline_tree":btree,
        "source_unchanged":unchanged,"overlay_headers":EXPECTED,"probe":PROBE_BLOB,"compiler_sha256":
        sha256(Path(tools["g++"])) if tools.get("g++") else None,"sdk_commit":SDK,"sdk_tree":SDK_TREE,
        "flags":FLAGS,"steps":steps,"variants":report,"error":error,
        "result_scope":"paired relocatable object compilation, section/symbol/stack and helper relocation observations only",
        "linked":"NOT RUN","executed":"NOT RUN","target_time":"NOT RUN","physical":"NOT RUN",
        "product":"NOT RUN","candidate_adopted":False,"flash_authorized":False}
    (evidence/"receipt.json").write_text(json.dumps(receipt,indent=2,sort_keys=True)+"\n",encoding="utf-8")
    h.evidence_zip(evidence,work/"native-evidence.zip")
    # Keep normal job output bounded; all detailed records are in the evidence ZIP.
    print(json.dumps({"status":status,"commit":commit,"error":error,
        "text_bytes":{k:v["section_sizes"]["text_bytes"] for k,v in report.items()},
        "literal_bytes":{k:v["section_sizes"]["literal_bytes"] for k,v in report.items()},
        "division_helper_relocations":{k:len(v["division_helper_relocations"]["matches"]) for k,v in report.items()},
        "candidate_adopted":False}),flush=True)
    raise SystemExit(0 if status=="PASS" else 1)


if __name__=="__main__":
    main()
