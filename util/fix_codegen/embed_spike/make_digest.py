"""Spike only: shrink OrchestraFIXLatest.xml to a line-based digest, to measure what #embed + consteval costs on it.
Lines: F id name type | S id name type (codeSet) | C setid value name | M id name msgtype | R kind id presence (refs, in order) | G/K id name (group/component)."""
import sys, xml.etree.ElementTree as ET
src, out = sys.argv[1], sys.argv[2]
def local(t): return t.rsplit('}', 1)[-1]
root = ET.parse(src).getroot()
lines = []
for el in root.iter():
    n = local(el.tag); a = el.attrib
    if n == 'field': lines.append(f"F {a['id']} {a['name']} {a.get('type','')}")
    elif n == 'codeSet': lines.append(f"S {a['id']} {a['name']} {a.get('type','')}")
    elif n == 'code': lines.append(f"C {a['value']} {a['name']}")
    elif n in ('message',): lines.append(f"M {a['id']} {a['name']} {a.get('msgType','')}")
    elif n in ('group', 'component'): lines.append(f"{'G' if n=='group' else 'K'} {a['id']} {a['name']}")
    elif n in ('fieldRef', 'componentRef', 'groupRef', 'numInGroup'): lines.append(f"R {n[0]} {a['id']} {a.get('presence','optional')[0]}")
open(out, 'w').write('\n'.join(lines) + '\n')
print(len(lines), 'lines')
