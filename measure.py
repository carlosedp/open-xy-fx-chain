"""Live per-stage CPU from stock's DSP stage report, while you play. Listens only: plays nothing, changes no setting.

    python measure.py [seconds] [page] [label]
Needs a --profiling on build running and python-rtmidi. Appends each run to measurements.jsonl beside this file.
"""
import json, re, struct, sys, time
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent / 'open-xy'  # the SDK checkout beside this one
sys.path[:0] = [str(ROOT), str(ROOT / 'tools')]
import rtmidi
import benchmark as b            # tools/benchmark.py: the framing
from tooling import late_blocks as lb

seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 6
page = int(sys.argv[2]) if len(sys.argv) > 2 else 0
label = sys.argv[3] if len(sys.argv) > 3 else ''
first = 20 * page
i, o = rtmidi.MidiIn(queue_size_limit=8192), rtmidi.MidiOut()
pick = lambda names: next(n for n, x in enumerate(names) if re.search(r'OP[\s_-]*XY', x, re.I))
i.ignore_types(sysex=False, timing=True, active_sense=True)
i.open_port(pick(i.get_ports())); o.open_port(pick(o.get_ports()))
seq, pending, rows, late, errors, ident = 0, bytearray(), [], [], [], ''
def send(route, command, payload=b''):
    global seq
    o.send_message(list(b.frame(route, command, seq, payload))); seq = seq + 1 & 255
def listen(t):
    global ident
    end = time.monotonic() + t
    while time.monotonic() < end:
        m = i.get_message()
        if not m: time.sleep(.002); continue
        x = bytes(m[0])
        if not x.startswith(b.HEAD) or x[-1] != 0xf7: continue
        try: pending.extend(b.unpack(x[len(b.HEAD):-1]))
        except ValueError as e: errors.append(str(e)); continue
        for f in b.frames(pending):
            if isinstance(f, str): errors.append(f); continue
            route, _, command, payload = f
            if command == 10: ident = payload.decode('utf-8', 'replace').strip('\0 ')
            elif command == 0x94 and route >> 4 == lb.DSP: rows.append(struct.unpack('>%dH' % (len(payload) // 2), payload))
            elif command == lb.COMMAND:
                try: late.append(lb.received(route, payload))
                except ValueError as e: errors.append(str(e))
try:
    send(b.VERIFIED_BENCHMARK_ROUTE, 5); listen(.5); send(b.VERIFIED_BENCHMARK_ROUTE, 9); listen(1)
    if 'mode:normal' not in ident or 'os_version:1.2.1' not in ident: raise SystemExit('normal OS 1.2.1 not confirmed: %r' % ident)
    send(lb.SUBSCRIBE_ROUTE, lb.SUBSCRIBE, bytes([1, page | lb.RESET_PAGE])); listen(.6)
    rows.clear(); late.clear()               # the first windows straddle the subscription
    listen(seconds)
finally:
    r, c, p = lb.subscription(False); send(r, c, p); time.sleep(.3); o.close_port(); i.close_port()
if not rows: raise SystemExit('no DSP stage reports; errors: %r' % errors[:5])
pc = lambda v: 100 * v / 65535
out = {}
for m in range(len(rows[0]) // 3):
    cols = [[r[3 * m + k] for r in rows] for k in range(3)]
    out[first + m] = [[round(pc(f(c)), 3) for f in (min, lambda x: sum(x) / len(x), max)] for c in cols]
print(label, len(rows), 'reports, page', page, '| each field: lowest / mean / highest window, % of a block')
for m, v in out.items():
    if any(x[2] for x in v): print('%3d ' % m, '   '.join('%7.3f/%7.3f/%7.3f' % tuple(x) for x in v))
if len(late) > 1: print(lb.line(lb.since(late[-1], late[0])))
if errors: print('errors', len(errors), errors[:3])
with (Path(__file__).parent / 'measurements.jsonl').open('a') as f:
    f.write(json.dumps(dict(at=time.strftime('%F %T'), label=label, page=page, ident=ident, rows=rows, late=late[-1:])) + '\n')
