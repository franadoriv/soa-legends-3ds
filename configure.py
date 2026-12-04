#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import json
import sys
from pathlib import Path

from tools.unit_status import game_units, is_matching

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GEAE8P",  # 0: USA, revision 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
# Reuse the phase 0 tools when present; otherwise download the pinned releases.
# Native binaries are platform-specific, but the compiler pack works with wibo too.
local_dtk = Path("tools/bin/dtk-windows-x86_64.exe")
local_binutils = Path("tools/bin/binutils")
local_compilers = Path("tools/bin/compilers")
config.dtk_path = args.dtk or (
    local_dtk if is_windows() and local_dtk.is_file() else None
)
local_objdiff = config.build_dir / "tools/objdiff-cli.exe"
config.objdiff_path = args.objdiff or (local_objdiff if local_objdiff.is_file() else None)
config.binutils_path = args.binutils or (
    local_binutils if is_windows() and local_binutils.is_dir() else None
)
config.compilers_path = args.compilers or (
    local_compilers if local_compilers.is_dir() else None
)
config.generate_map = args.map
config.non_matching = args.non_matching
local_sjiswrap = config.build_dir / "tools/sjiswrap.exe"
config.sjiswrap_path = args.sjiswrap or (local_sjiswrap if local_sjiswrap.is_file() else None)
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.4"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.build_rels = False  # [V] GEAE8P contains no RELs (docs/recon.md section 2).
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I {config.out_path()}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
game_splits = Path("config") / config.version / "splits.txt"
game_sources = [Path("src") / name for name in game_units(game_splits)]
config.reconfig_deps = [
    game_splits, Path("tools/unit_status.py"), Path("src/game"),
    *(source for source in game_sources if source.is_file()),
]

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# [V] These flags matched the phase 0 game-code probes (docs/recon.md section 3).
# They do not establish the flags of every original translation unit.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-O4,p",
]

# [I] Template defaults and build conveniences; revisit per object in phase 2.
cflags_base += [
    "-align powerpc",
    "-enum int",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i {config.out_path()}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# [V] Game code uses lmw/stmw.
cflags_game = [*cflags_base, "-use_lmw_stmw on"]

# [I] Working compiler/linker choice within the matching candidates from phase 0.
config.linker_version = "GC/1.3.2"


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
# Every declared game unit owns its status in C. Partial or absent C retains
# the generated assembly fallback. See docs/phase4.md for the exact marker.
config.libs = [
    {
        "lib": "game",
        "mw_version": "GC/1.3.2",
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(
                is_matching(source), source.relative_to("src").as_posix(),
                asm_dir=config.out_path() / "asm",
            )
            for source in game_sources
        ],
    },
]

# BEGIN library import (generated by tools/import_libs.py)
# Library code borrowed from other decomp projects; see extern/*/README.md for sources
# and licenses. Taken from vetusmagnus's configure.py; the DOL hash is the check.
config.libs += [
    {
        "lib": "os",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/pad/PadClamp.c", extra_cflags=["-fp_contract", "off"]),
            Object(Matching, "dolphin/tpl/tpl.c"),
            Object(Matching, "dolphin/os/OSLink.c"),
            Object(Matching, "dolphin/os/OSAlloc.c", mw_version="GC/1.3", extra_cflags=["-inline deferred", "-str reuse,readonly"]),
            Object(Matching, "dolphin/os/__start.c"),
            Object(Matching, "dolphin/ar/arq.c"),
            Object(Matching, "dolphin/ar/ar.c"),
            Object(Matching, "dolphin/ai.c"),
            Object(Matching, "dolphin/vi.c"),
            Object(Matching, "dolphin/mtx/mtx44.c", extra_cflags=["-DSKIES_FLOAT_MATH_EXTERN"]),
            Object(Matching, "dolphin/mtx/vec.c", extra_cflags=["-DSKIES_FLOAT_MATH_EXTERN"]),
            Object(Matching, "dolphin/mtx/mtxvec.c", extra_cflags=["-DSKIES_FLOAT_MATH_EXTERN"]),
            Object(Matching, "dolphin/mtx/mtx.c", extra_cflags=["-DSKIES_FLOAT_MATH_EXTERN"]),
            Object(Matching, "dolphin/mtx/quat.c", extra_cflags=["-fp_contract off", "-DSKIES_FLOAT_MATH_EXTERN"]),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(Matching, "dolphin/os/OSFatal.c"),
            Object(Matching, "dolphin/os/OSFont.c"),
            Object(Matching, "dolphin/os/OSReboot.c"),
            Object(Matching, "dolphin/os/OSThread.c"),
            Object(Matching, "dolphin/os/__ppc_eabi_init.cpp"),
            Object(Matching, "dolphin/PPCArch.c"),
            Object(Matching, "dolphin/os/OS.c"),
            Object(Matching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSInterrupt.c"),
            Object(Matching, "dolphin/os/OSMutex.c"),
            Object(Matching, "dolphin/os/OSReset.c"),
            Object(Matching, "dolphin/os/OSResetSW.c"),
            Object(Matching, "dolphin/os/OSRtc.c"),
            Object(Matching, "dolphin/os/OSSync.c"),
            Object(Matching, "dolphin/os/OSTime.c"),
        ],
    },
    {
        "lib": "musyx",
        "mw_version": "GC/1.3.2",
        "cflags": ["-proc gekko", "-nodefaults", "-nosyspath", "-i extern/include", "-i extern/include/compat", "-i extern/sdk/include", "-i extern/musyx/include", "-i extern/sdk/libc", "-inline auto,depth=4", "-O4,p", "-fp hard", "-enum int", "-sym on", "-Cpp_exceptions off", "-str reuse,pool,readonly", "-fp_contract off", "-DMUSY_TARGET=MUSY_TARGET_DOLPHIN", "-DMUSY_VERSION_MAJOR=2", "-DMUSY_VERSION_MINOR=0", "-DMUSY_VERSION_PATCH=0"],
        "progress_category": "middleware",
        "src_dir": "extern/musyx/src",
        "objects": [
            Object(Matching, "musyx/runtime/seq.c"),
            Object(Matching, "musyx/runtime/synth.c"),
            Object(Matching, "musyx/runtime/seq_api.c"),
            Object(Matching, "musyx/runtime/snd_synthapi.c"),
            Object(Matching, "musyx/runtime/stream.c"),
            Object(Matching, "musyx/runtime/synthdata.c"),
            Object(Matching, "musyx/runtime/synthmacros.c"),
            Object(Matching, "musyx/runtime/synthvoice.c"),
            Object(Matching, "musyx/runtime/synth_ac.c"),
            Object(Matching, "musyx/runtime/synth_adsr.c"),
            Object(Matching, "musyx/runtime/synth_vsamples.c"),
            Object(Matching, "musyx/runtime/s_data.c"),
            Object(Matching, "musyx/runtime/hw_dspctrl.c"),
            Object(Matching, "musyx/runtime/hw_volconv.c"),
            Object(Matching, "musyx/runtime/snd3d.c"),
            Object(Matching, "musyx/runtime/snd_init.c"),
            Object(Matching, "musyx/runtime/snd_math.c"),
            Object(Matching, "musyx/runtime/snd_midictrl.c"),
            Object(Matching, "musyx/runtime/snd_service.c"),
            Object(Matching, "musyx/runtime/hardware.c"),
            Object(Matching, "musyx/runtime/hw_aramdma.c"),
            Object(Matching, "musyx/runtime/hw_dolphin.c"),
            Object(Matching, "musyx/runtime/hw_memory.c"),
            Object(Matching, "musyx/runtime/StdReverb/reverb_fx.c"),
            Object(Matching, "musyx/runtime/StdReverb/reverb.c"),
            Object(Matching, "musyx/runtime/Chorus/chorus_fx.c"),
            Object(Matching, "musyx/runtime/synth_dbtab.c"),
        ],
    },
    {
        "lib": "tww_sdk_2",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-str reuse", "-DNDEBUG=1", "-D__GEKKO__", "-fp_contract off", "-i extern/tww/include", "-i extern/tww/src", "-ir extern/tww/src/dolphin", "-i extern/tww/src/PowerPC_EABI_Support/MetroTRK", "-i extern/tww/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include", "-i extern/tww/src/PowerPC_EABI_Support/Runtime/Inc", "-DVERSION=0"],
        "progress_category": "sdk",
        "src_dir": "extern/tww",
        "objects": [
            Object(Matching, "src/dolphin/os/OSMemory.c"),
        ],
    },
    {
        "lib": "db",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/odemuexi2/DebuggerDriver.c", extra_cflags=["-inline", "deferred"]),
            Object(Matching, "dolphin/odenotstub/odenotstub.c"),
            Object(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
            Object(Matching, "dolphin/db.c"),
        ],
    },
    {
        "lib": "dvd",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/dvd/dvdfatal.c"),
            Object(Matching, "dolphin/dvd/dvd.c"),
            Object(Matching, "dolphin/dvd/dvdfs.c"),
            Object(Matching, "dolphin/dvd/dvdlow.c"),
            Object(Matching, "dolphin/dvd/dvdqueue.c"),
            Object(Matching, "dolphin/dvd/dvderror.c"),
            Object(Matching, "dolphin/dvd/dvdidutils.c"),
            Object(Matching, "dolphin/dvd/fstload.c"),
        ],
    },
    {
        "lib": "tww_sdk_3",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-str reuse", "-DNDEBUG=1", "-D__GEKKO__", "-fp_contract off", "-i extern/tww/include", "-i extern/tww/src", "-ir extern/tww/src/dolphin", "-i extern/tww/src/PowerPC_EABI_Support/MetroTRK", "-i extern/tww/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include", "-i extern/tww/src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include", "-i extern/tww/src/PowerPC_EABI_Support/Runtime/Inc", "-DVERSION=0"],
        "progress_category": "sdk",
        "src_dir": "extern/tww",
        "objects": [
            Object(Matching, "src/dolphin/pad/Pad.c"),
        ],
    },
    {
        "lib": "ffcc_sdk_1",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-str reuse", "-DNDEBUG=1", "-D__GEKKO__", "-fp_contract off", "-i extern/ffcc/include", "-i extern/ffcc/include/dolphin", "-i extern/ffcc/src", "-i extern/ffcc/include/TRK_MINNOW_DOLPHIN", "-ir extern/ffcc/src", "-i extern/ffcc/Include", "-DBUILD_VERSION=0", "-DVERSION_GCCE6W"],
        "progress_category": "sdk",
        "src_dir": "extern/ffcc",
        "objects": [
            Object(Matching, "src/dsp/dsp.c"),
            Object(Matching, "src/card/CARDRdwr.c"),
            Object(Matching, "src/gx/GXDisplayList.c"),
            Object(Matching, "src/gx/GXTransform.c"),
        ],
    },
    {
        "lib": "dsp",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    },
    {
        "lib": "card",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/card/CARDStatEx.c"),
            Object(Matching, "dolphin/card/CARDMount.c"),
            Object(Matching, "dolphin/card/CARDBios.c"),
            Object(Matching, "dolphin/card/CARDUnlock.c"),
            Object(Matching, "dolphin/card/CARDBlock.c"),
            Object(Matching, "dolphin/card/CARDDir.c"),
            Object(Matching, "dolphin/card/CARDCheck.c"),
            Object(Matching, "dolphin/card/CARDFormat.c"),
            Object(Matching, "dolphin/card/CARDOpen.c"),
            Object(Matching, "dolphin/card/CARDCreate.c"),
            Object(Matching, "dolphin/card/CARDRead.c"),
            Object(Matching, "dolphin/card/CARDWrite.c"),
            Object(Matching, "dolphin/card/CARDDelete.c"),
            Object(Matching, "dolphin/card/CARDStat.c"),
        ],
    },
    {
        "lib": "gx",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/gx/GXBump.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXInit.c"),
            Object(Matching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(Matching, "dolphin/gx/GXStubs.c"),
            Object(Matching, "dolphin/gx/GXPerf.c"),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": "GC/1.3.2",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-w off", "-O4,p", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-multibyte", "-i extern/trk/include", "-i extern/trk/include/stl", "-DVERSION_GPVE01", "-use_lmw_stmw on", "-common off", "-inline auto", "-inline deferred", "-sdata 0", "-sdata2 0", "-rostr"],
        "progress_category": "sdk",
        "src_dir": "extern/trk",
        "objects": [
            Object(Matching, "MetroTRK/msgbuf.c", mw_version="GC/1.3"),
            Object(Matching, "MetroTRK/msg.c"),
            Object(Matching, "MetroTRK/dolphin_trk_glue.c", mw_version="GC/1.3"),
            Object(Matching, "MetroTRK/mem_TRK.c", mw_version="GC/1.3"),
            Object(Matching, "MetroTRK/mutex_TRK.c"),
            Object(Matching, "MetroTRK/support.c"),
            Object(Matching, "MetroTRK/serpoll.c"),
            Object(Matching, "MetroTRK/nubinit.c"),
            Object(Matching, "MetroTRK/dispatch.c"),
            Object(Matching, "MetroTRK/main_TRK.c"),
            Object(Matching, "MetroTRK/dolphin_trk.c"),
            Object(Matching, "MetroTRK/targsupp.s"),
            Object(Matching, "MetroTRK/__exception.s"),
            Object(Matching, "MetroTRK/targimpl.c"),
            Object(Matching, "MetroTRK/notify.c"),
            Object(Matching, "MetroTRK/msghndlr.c"),
            Object(Matching, "MetroTRK/nubevent.c"),
            Object(Matching, "MetroTRK/mainloop.c"),
            Object(Matching, "MetroTRK/usr_put.c"),
            Object(Matching, "MetroTRK/flush_cache.c"),
            Object(Matching, "MetroTRK/mpc_7xx_603e.c"),
            Object(Matching, "MetroTRK/targcont.c"),
            Object(Matching, "MetroTRK/target_options.c"),
            Object(Matching, "MetroTRK/mslsupp.c"),
        ],
    },
    {
        "lib": "MSL_C.PPCEABI.bare.H",
        "mw_version": "GC/1.3",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-gccinc", "-common off", "-char signed", "-inline deferred,auto"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "runtime/__mem.c"),
            Object(Matching, "runtime/s_ceil.c"),
            Object(Matching, "runtime/s_atan.c"),
            Object(Matching, "runtime/e_pow.c"),
            Object(Matching, "runtime/uart_console_io.c"),
            Object(Matching, "runtime/strtoul.c"),
            Object(Matching, "runtime/string.c"),
            Object(Matching, "runtime/sscanf.c"),
            Object(Matching, "runtime/rand.c"),
            Object(Matching, "runtime/qsort.c"),
            Object(Matching, "runtime/printf.c"),
            Object(Matching, "runtime/mem_funcs.c"),
            Object(Matching, "runtime/mbstring.c"),
            Object(Matching, "runtime/ctype.c"),
            Object(Matching, "runtime/ansi_fp.c"),
            Object(Matching, "runtime/ansi_files.c"),
            Object(Matching, "runtime/alloc.c"),
            Object(Matching, "runtime/abort_exit.c"),
            Object(Matching, "runtime/sys_alloc.c"),
            Object(Matching, "runtime/runtime.c"),
            Object(Matching, "runtime/global_destructor_chain.c"),
            Object(Matching, "runtime/mathf.c"),
            Object(Matching, "runtime/__va_arg.c"),
            Object(Matching, "runtime/buffer_io.c"),
            Object(Matching, "runtime/FILE_POS.c"),
            Object(Matching, "runtime/mem.c"),
            Object(Matching, "runtime/misc_io.c"),
            Object(Matching, "runtime/wchar_io.c"),
            Object(Matching, "runtime/e_acos.c"),
            Object(Matching, "runtime/e_atan2.c"),
            Object(Matching, "runtime/e_fmod.c"),
            Object(Matching, "runtime/e_rem_pio2.c"),
            Object(Matching, "runtime/k_cos.c"),
            Object(Matching, "runtime/k_rem_pio2.c"),
            Object(Matching, "runtime/k_sin.c"),
            Object(Matching, "runtime/k_tan.c"),
            Object(Matching, "runtime/s_copysign.c"),
            Object(Matching, "runtime/s_cos.c"),
            Object(Matching, "runtime/s_floor.c"),
            Object(Matching, "runtime/s_frexp.c"),
            Object(Matching, "runtime/s_ldexp.c"),
            Object(Matching, "runtime/s_modf.c"),
            Object(Matching, "runtime/s_sin.c"),
            Object(Matching, "runtime/s_tan.c"),
            Object(Matching, "runtime/w_acos.c"),
            Object(Matching, "runtime/w_atan2.c"),
            Object(Matching, "runtime/w_fmod.c"),
            Object(Matching, "runtime/w_pow.c"),
            Object(Matching, "runtime/errno.c"),
        ],
    },
    {
        "lib": "ffcc_sdk_0",
        "mw_version": "GC/1.3.2",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-str reuse", "-DNDEBUG=1", "-D__GEKKO__", "-fp_contract on", "-use_lmw_stmw on", "-str reuse,pool,readonly", "-common off", "-inline deferred,auto", "-char signed", "-i extern/ffcc/include", "-i extern/ffcc/include/dolphin", "-i extern/ffcc/src", "-i extern/ffcc/include/TRK_MINNOW_DOLPHIN", "-ir extern/ffcc/src", "-i extern/ffcc/Include", "-DBUILD_VERSION=0", "-DVERSION_GCCE6W"],
        "progress_category": "sdk",
        "src_dir": "extern/ffcc",
        "objects": [
            Object(Matching, "src/MSL_C/PPCEABI/bare/H/direct_io.c"),
            Object(Matching, "src/MSL_C/PPCEABI/bare/H/file_io.c"),
        ],
    },
    {
        "lib": "exi",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/exi/EXIBios.c"),
            Object(Matching, "dolphin/exi/EXIUart.c"),
        ],
    },
    {
        "lib": "si",
        "mw_version": "GC/1.2.5n",
        "cflags": ["-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware", "-Cpp_exceptions off", "-O4,p", "-inline auto", "-pragma \"cats off\"", "-pragma \"warn_notinlined off\"", "-maxerrors 1", "-nosyspath", "-RTTI off", "-fp_contract on", "-str reuse", "-i extern/include", "-i extern/sdk/include", "-i extern/sdk/libc", "-i build/GEAE8P/include", "-DVERSION=0", "-DCARD_PATCH_2003=0"],
        "progress_category": "sdk",
        "src_dir": "extern/sdk",
        "objects": [
            Object(Matching, "dolphin/si/SIBios.c"),
            Object(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    },
]
# END library import

# BEGIN ninja import (generated by tools/import_libs.py --ninja)
# vetusmagnus's decompilation of Sega's Ninja library (extern/README.md, docs/sdk.md), built
# with the stock compiler. Only the objects marked Matching link from C.
config.libs += [
    {
        "lib": "ninja",
        "mw_version": "GC/1.3.2",
        "cflags": ['-nodefaults', '-proc gekko', '-align powerpc', '-enum int', '-fp hardware', '-Cpp_exceptions off', '-O4,p', '-inline auto', '-pragma "cats off"', '-pragma "warn_notinlined off"', '-maxerrors 1', '-nosyspath', '-RTTI off', '-fp_contract on', '-str reuse', '-multibyte', '-i extern/ninja/include', '-i extern/include', '-DNDEBUG=1', '-use_lmw_stmw on', '-i extern/sdk/include', '-i extern/sdk/libc', '-inline noauto', f"-i {config.out_path()}/include", f"-DBUILD_VERSION={version_num}", f"-DVERSION_{config.version}"],
        "progress_category": "ninja",
        "src_dir": "extern/ninja/src",
        "objects": [
            Object(NonMatching, "ninja/ninja.c"),
            Object(NonMatching, "ninja/ninja_8029D010.c"),
            Object(NonMatching, "ninja/ninja_8029DCD0.c"),
            Object(NonMatching, "ninja/ninja_8029DEDC.c"),
            Object(NonMatching, "ninja/ninja_8029E40C.c"),
            Object(NonMatching, "ninja/ninja_8029E5CC.c"),
            Object(NonMatching, "ninja/ninja_8029EA5C.c"),
            Object(NonMatching, "ninja/ninja_8029EC1C.c"),
            Object(NonMatching, "ninja/ninja_8029EE28.c"),
            Object(NonMatching, "ninja/ninja_802A1160.c"),
            Object(Matching, "ninja/ninja_802A20DC.c"),
            Object(NonMatching, "ninja/ninja_802A21C4.c"),
            Object(NonMatching, "ninja/ninja_802A3D08.c"),
            Object(NonMatching, "ninja/ninja_802A3EDC.c"),
            Object(NonMatching, "ninja/ninja_802A44F0.c"),
            Object(NonMatching, "ninja/ninja_802A4C20.c"),
            Object(NonMatching, "ninja/ninja_802A4E4C.c"),
            Object(NonMatching, "ninja/ninja_802A5530.c"),
            Object(Matching, "ninja/ninja_802A5A58.c"),
            Object(NonMatching, "ninja/ninja_802A6184.c"),
            Object(Matching, "ninja/ninja_802A7598.c"),
            Object(NonMatching, "ninja/ninja_802A7680.c"),
            Object(Matching, "ninja/osreport.c", mw_version="GC/1.2.5n"),
        ],
    },
]
# END ninja import

# Assemble every automatically generated unit with GNU as. Keep these objects
# non-matching in progress reports: generated assembly is not decompiled C.
# The first configure runs before dtk creates config.json; Ninja reconfigures
# after the split, at which point every generated assembly file is available.
generated_config = config.out_path() / "config.json"
if generated_config.is_file():
    with generated_config.open(encoding="utf-8") as f:
        generated_units = json.load(f)["units"]
    config.libs.append(
        {
            "lib": "dtk assembly",
            "mw_version": config.linker_version,
            "cflags": cflags_base,
            "objects": [
                Object(
                    NonMatching,
                    unit["name"],
                    asm_dir=config.out_path() / "asm",
                )
                for unit in generated_units
                if unit["autogenerated"]
            ],
        }
    )


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("middleware", "Middleware"),
    ProgressCategory("ninja", "Ninja (Sega graphics library)"),
]
# Only named source units are classified; generated units remain unclassified.
config.print_progress_categories = False
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
