"""Source registrations and game functions deliberately left in the original exe."""
import re


# Registrations are statements, not mentions in comments describing disabled hooks.
REPLACEMENT_RE = re.compile(
    r"^[ \t]*RT3_REPLACE\(\s*0x([0-9a-fA-F]+)\s*,\s*(\w+)\s*\)",
    re.MULTILINE,
)

# Every registration, also those through a local macro (RT3_NETFWD(0x..., name),
# RT3_LEDGER(0x440700, 1), ...: 103 functions). Group 2 is not always the
# function's name there, so tools that need names use REPLACEMENT_RE; tools that
# count functions by address use this.
REGISTRATION_RE = re.compile(r"^[ \t]*RT3_[A-Z0-9_]+\(\s*0x([0-9a-fA-F]+)\s*,\s*(\w+)", re.MULTILINE)
# Until 2026-11-29 the original runs of simcheck / mpcheck switched off only the
# RT3_REPLACE names, so the macro-registered functions ran as the rewrite there:
# coverage files written before this time do not count for them.
MACRO_COVERAGE_SINCE = 1795959400  # 2026-11-29, when the fix went in

# These implementations remain callable at their exe addresses. They are valid
# dependencies for new rewrites, but must never count as installed replacements.
ORIGINAL_ONLY = frozenset({
    # Empty: every game function is installed. The ones whose original reads a
    # local it never wrote (a stack leftover) start that local at 0 and count
    # the path (g_unwrittenReads, src/game/Train.cpp).
})
