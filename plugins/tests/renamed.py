# The baseline (commit 3051426) was captured before the plug-ins got their names Plates, Frings and
# Frings FX and new class IDs (owner, 2026-12-21: "Change names of. plaits to plates, and rings to
# frings", "Frings FX", "Everything, IDs too"). Both bit-identity harnesses compare against it
# through this map and nothing else: names, slugs, case IDs, file names and class IDs. Never a
# value, a state's bytes or a sample.
#
#   renamed.py old              stdin -> stdout: current names -> the baseline's (case IDs,
#                               bundle and file names)
#   renamed.py new              stdin -> stdout: the baseline's names -> the current ones
#   renamed.py text <file>      prints a baseline text file (case list, parameter dump,
#                               moduleinfo.json, a state's .show) with the baseline's names and
#                               class IDs replaced by the current ones
import re
import sys

# (baseline, current): bundle / host names first, then slugs and case-ID prefixes.
NAMES = [('Plaits', 'Plates'), ('Rings', 'Frings'), ('plaits', 'plates'), ('rings', 'frings')]
# Class IDs as the parameter dump and moduleinfo.json print them (the four FUID words in hex).
CIDS = [('3E9A5C217B4D4F189C02A6E351D7B941', '3764A824E8032515942DABFE84FAF0F9'),   # Plates
        ('5B07D2E9C3414A6EB58F0D7219AE64C4', '4125B49B7D7223113908C08D69BA4291'),   # Frings
        ('A4C81F372E6B4D958F13B7C06D29E5A2', 'E7E29D7A73AFB38F32908553326625A4')]   # Frings FX


def swap(text, pairs):
    # whole names only: not inside another word ("strings"), but "RingsFX", "Rings-std" and
    # "rings-fx" are names
    for a, b in pairs:
        text = re.sub(r'(?<![A-Za-z])%s(?![a-z])' % a, b, text)
    return text


if sys.argv[1] == 'old':
    sys.stdout.write(swap(sys.stdin.read(), [(b, a) for a, b in NAMES]))
elif sys.argv[1] == 'new':
    sys.stdout.write(swap(sys.stdin.read(), NAMES))
elif sys.argv[1] == 'text':
    text = open(sys.argv[2], encoding='utf-8').read()
    for a, b in CIDS:
        text = text.replace(a, b)
    sys.stdout.write(swap(text, NAMES))
else:
    sys.exit('usage: renamed.py old | new | text <file>')
