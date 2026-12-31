"""Offline cast regression checks against literal axis-aligned room cubes.
Does not claim full collision validation: loops, cylinders, curved fixtures and
runtime movement are covered separately by Unreal captures/diagnostics.
"""
import json
import math
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
world = (root / 'Source/Snake/SnakeWorld.cpp').read_text()
header = (root / 'Source/Snake/SnakeCastRoster.h').read_text()
roster = json.loads((root.parent / 'character-library/tools/snake_cast_roster.json').read_text())['characters']
number = r'[-+]?(?:\d+(?:\.\d*)?|\.\d+)f?'
vector = rf'({number}),\s*({number}),\s*({number})'
def floats(values):
    return tuple(float(v.removesuffix('f')) for v in values)
placements = {}
for m in re.finditer(rf'\{{(\d+), TEXT\("([^"]+)"\), FVector\({vector}\)', header):
    placements[m[2]] = (int(m[1]), floats(m.groups()[2:]))
assert len(placements) == len(roster) == 15
assert {n for n,(r,_) in placements.items() if r==1} == {'Priya','Ravi'}
assert set(placements) == {p['id'] for p in roster}
assert len({p['preset'] for p in roster}) == len(roster)
assert {room for room, pos in placements.values()} == set(range(9))
assert sum(p['gender'] == 'woman' for p in roster) == 7
assert all(p['age'] >= 18 and 150 <= p['height_cm'] <= 195 for p in roster)

boxes = {i: [] for i in range(9)}
for function in ('BuildFixture', 'DressRoom'):
    text = world.split('void ASnakeWorld::' + function + '(', 1)[1]
    text = text.split('\nvoid ASnakeWorld::', 1)[0]
    room = None
    for chunk in re.split(r'(case \d+:)', text):
        case = re.fullmatch(r'case (\d+):', chunk)
        if case:
            room = int(case[1])
            continue
        if room is None:
            continue
        for call in re.findall(r'MakePart\(Cube,.*?;', chunk, re.S):
            if re.search(r',\s*false\b', call):
                continue
            m = re.search(rf'MakePart\(Cube, C \+ FVector\({vector}\), FRotator::ZeroRotator, FVector\({vector}\)', call)
            if m:
                center = floats(m.groups()[:3])
                half = tuple(abs(v) * 50 for v in floats(m.groups()[3:]))
                boxes[room].append((center, half))

def capsule_box_distance(pos, center, half):
    # Capsule radius30, halfheight86: axial segment extends56cm each side.
    dx = max(abs(pos[0] - center[0]) - half[0], 0)
    dy = max(abs(pos[1] - center[1]) - half[1], 0)
    low, high = pos[2] - 56, pos[2] + 56
    dz = max(center[2] - half[2] - high, low - center[2] - half[2], 0)
    return math.sqrt(dx*dx + dy*dy + dz*dz)

assert sum(map(len, boxes.values())) >= 30, 'Parser coverage unexpectedly fell'
for name, (room, pos) in placements.items():
    floor = 10 if name == 'Elena' else 0
    assert abs(pos[2] - 86 - floor - 2) < 1e-6, (name, 'wrong support clearance')
    assert abs(pos[0]) <= 345 and abs(pos[1]) <= 345
    for center, half in boxes[room]:
        distance = capsule_box_distance(pos, center, half)
        assert distance >= 30 - 1e-5, (name, 'spawn intersects cube', center, half, distance)
# Explicit historical regression: old Diego placement intersected the bench.
assert capsule_box_distance((-150,190,88), (0,150,35), (160,22.5,6)) < 30
assert capsule_box_distance(placements['Diego'][1], (0,150,35), (160,22.5,6)) > 30
print('PASS 15 distinct adult identities, 9 rooms, 7 women/8 men, authored stature range')
print('PASS support clearance and spawn separation from', sum(map(len, boxes.values())), 'literal colliding cubes')
print('PASS Elena tray and Diego bench regression checks')
print('LIMIT: not a replacement for Unreal fixture, cylinder, movement or visual checks')
