"""Offline Sidewinder balance probe. Run python Tools/probe_sidewinder.py [seed_count].
A greedy five-roll player buys quality and merges within the draft. Compare paired
wave 34 HP on the identical board. Continue after defeat for stress data only.

This is a sensitivity model. Idealised fixed lanes and free tower siting approximate
maze exposure, without checking build legality or modelling rocks. Shots land
instantly with expected dice/crit, first-in-range targeting, barrage and speed aura.
Excludes slow, splash, poison, recipes except Damage Slate, tests, shop boosts and player actions.
Never interpret survival counts as player win rates.
"""
import json
import math
import random
import sys
from collections import Counter
from functools import lru_cache
from heapq import heappop, heappush
from pathlib import Path

DATA = json.loads((Path(__file__).resolve().parents[1] /
                   'Content/Data/Gem TD v7.9 data.json').read_text('utf-8-sig'))
TOWERS = DATA['towers']
QUALITY = DATA['quality']
CELL = 128 * 1.323 * 1.05 * 1.15 * 1.10 * 1.20
DIRECT = ((-17,-7),(4,-7),(4,10),(-12,10),(-12,-1),(15,-1),(15,9))
# Route the two inner legs through parallel channels around the crossing.
FOLDED = ((-17,-7),(4,-7),(4,-4),(-7,-4),(-7,-2),(4,-2),
          (4,10),(-12,10),(-12,-1),(1,-1),(1,7),(3,7),(3,-1),(15,-1),(15,9))


@lru_cache(None)
def weapon(key):
    if key=='n00C':
        return 600,1,1,0,0,0,0,'normal'
    row = TOWERS[key]
    raw = DATA['raw_object_overrides']['units'][key]
    radius = row['range'] or raw.get('uacq', 800)
    interval = 1 if key == 'h005' else row['cooldown'] or 1
    sides = row['sides'] or 0
    hit = row['base_damage'] + ((row['dice'] or 1)*(1+sides)/2 if sides else 0)
    extra = power = speed = reach = 0
    for code in row['abilities']:
        a = DATA['raw_object_overrides']['abilities'][code]
        if a['base'] == 'ACct':
            hit *= 1 + a.get('Ocr1', 0)/100*(a.get('Ocr2', 2)-1)
        elif a['base'] == 'Aroc':
            extra, power = a.get('Efk3') or 10, a.get('Efk1') or hit
        elif a['base'] == 'SCae':
            speed, reach = a.get('Oae2', 0), a.get('aare', 600)
    kind = row['attack_type'] or ('pierce' if row['family']=='Amethyst' else 'normal')
    return radius, interval, hit, extra, power, speed, reach, kind


@lru_cache(None)
def windows(path, site, radius):
    """Distances along each axis-aligned leg inside the attack circle."""
    distance = 0
    spans = []
    for (x,y),(u,v) in zip(path,path[1:]):
        length = abs(u-x)+abs(v-y)
        along = ((site[0]-x)*(u-x)+(site[1]-y)*(v-y))/length
        square = (radius/CELL)**2 - ((site[0]-x) if u==x else (site[1]-y))**2
        if square > 0:
            low, high = max(0,along-math.sqrt(square)), min(length,along+math.sqrt(square))
            if high > low:
                spans.append(((distance+low)*CELL,(distance+high)*CELL))
        distance += length
    return spans


def draft(rng, level, n, path, board):
    bag = QUALITY[level]['ordinary_outcomes_1_to_80']
    rolls = Counter()
    for _ in range(5):
        key = rng.choice(bag[10:] if n==1 else bag)
        if level==8 and TOWERS[key]['grade']=='Perfect' and rng.random()<.1:
            key = DATA['equal_gem_merges']['pair'][key]
        rolls[key] += 1
    options = []
    for key, count in rolls.items():
        options.append(key)
        for size, name in [(2,'pair'),(4,'four')]:
            if count>=size and key in DATA['equal_gem_merges'][name]:
                options.append(DATA['equal_gem_merges'][name][key])
    if rolls['h00I'] and (rolls['h00B'] or rolls['h00A']):
        options.append('n00C')
    taken = {site for _,site,_ in board}
    def value(key):
        r, cooldown, hit, extra, power, speed, _, _ = weapon(key)
        if key=='n00C':
            hit = 20*n
        targets = TOWERS[key]['targets']
        coverage = (0.65*('ground' in targets)+0.35*('air' in targets))
        return (hit + min(extra,2)*power*.55)*r/cooldown*coverage*(1+speed)
    key = max(options,key=value)
    r = weapon(key)[0]
    def exposure(site):
        return sum(b-a for a,b in windows(path,site,r)) + sum(b-a for a,b in windows(DIRECT,site,r))
    sites = [(x,y) for x in range(-15,16) for y in range(-8,12)
             if (x,y) not in taken and not windows(path,(x,y),.5*CELL)]
    board.append([key,max(sites,key=exposure),0])


def fight(board, path, unit, air, count, delay, hp, wave, lap=0):
    armor = unit['armor']
    if armor is None:
        armor = 2 if unit['base_id']=='hfoo' else 0
    armor -= 8 + min(lap,19)*10 + 2*(unit['id'] in ('h01S','h039'))
    multiplier = 1/(1+.06*armor) if armor>=0 else 2-.94**(-armor)
    kind = unit['armor_type'] or ('large' if unit['base_id']=='hfoo' else 'normal')
    speed = min(unit['max_speed'] or 522, max(unit['speed'],unit['min_speed'] or 0))
    life = [hp]*count
    buffs = [(s,*weapon(k)[5:7]) for k,s,_ in board if weapon(k)[5]]
    queue, attacks = [], {}
    for i,(key,site,_) in enumerate(board):
        if ('air' if air else 'ground') not in TOWERS[key]['targets']:
            continue
        radius, interval, hit, extra, power, _, _, attack = weapon(key)
        spans = windows(DIRECT if air else path,site,radius)
        if not spans:
            continue
        haste = max((boost for s,boost,r in buffs if math.dist(s,site)*CELL<=r),default=0)
        if key=='n00C':
            hit = 20*wave
            haste = 0
        factor = multiplier*DATA['damage_multipliers'][attack][kind]
        periods = sorted((a/speed+j*delay,b/speed+j*delay,j)
                         for a,b in spans for j in range(count))
        attacks[i] = periods, interval/(1+haste), hit*factor, extra, power*factor
        heappush(queue,(periods[0][0],i))
    while queue:
        time,i = heappop(queue)
        periods, interval, hit, extra, power = attacks[i]
        targets = set()
        for start,end,j in periods:
            if life[j]<=0 or end<time:
                continue
            if start>time:
                if not targets:
                    heappush(queue,(start,i))
                break
            targets.add(j)
        if targets:
            for pos,j in enumerate(sorted(targets)[:1+extra]):
                if board[i][0]=='n00C':
                    life[j] -= hit*(1+board[i][2]/(2*wave))
                else:
                    life[j] -= power if pos else hit*(1+.1*min(board[i][2]//10,10))
                if life[j]<=0:
                    board[i][2] += 1
            heappush(queue,(time+interval,i))
    return [x for x in life if x>0]


def run(seed, mode, path):
    rng = random.Random(seed)
    board = []
    lives, gold, level = 25,10,0
    defeat = None
    leaks = {}
    for wave in DATA['waves'][:40 if mode=='Race' else 50]:
        n,unit = wave['wave'],wave['standard']
        while level<8 and gold>=QUALITY[level+1]['gold_to_reach']:
            level += 1
            gold -= QUALITY[level]['gold_to_reach']
        draft(rng,level,n,path,board)
        boss = mode=='Race' and n%8==0
        air = n==16 if boss else unit['flies']
        count = wave['per_active_lane']
        hp = unit['base_hp']+unit['flat_hp_abilities_sum']
        hp *= {'h01J':.88,'h01C':.8,'h01R':.8,'h01S':.85,'h039':.85}.get(unit['id'],1)
        if mode=='Easy':
            hp *= .85 * (.85 if n==14 else 1)
        if boss:
            hp *= count*(1+.05*(n//8))
            count = 1
        args = path,unit,air,count,wave['spawn_wait_seconds']
        if n==34:
            prior = len(fight([row[:] for row in board],*args,hp,n))
            hp *= .7
        remaining = fight(board,*args,hp,n)
        if defeat is not None and boss:
            lives = 25  # give an isolated stress boss a fresh lap budget
        lap = 0
        while boss and remaining and lives>5:
            lives -= 5
            lap += 1
            remaining = fight(board,*args,min(hp,remaining[0]+(.1*hp if lap<=4 else 0)),n,lap)
        leaks[n] = len(remaining)+lap
        lives -= len(remaining)*(5 if boss else unit['leak_points'])
        if lives<=0 and defeat is None:
            defeat = n
        bounty = 5 if unit['id']=='h01C' else unit['gold_base']+unit['gold_dice']*(1+unit['gold_sides'])/2
        gold += (count-len(remaining))*bounty
    return defeat,prior,leaks


if __name__=='__main__':
    for mode in ('Easy','Medium','Race'):
        for path in (DIRECT,FOLDED):
            runs = [run(i,mode,path) for i in range(int(sys.argv[1]) if len(sys.argv)>1 else 16)]
            print(mode,'direct' if path==DIRECT else 'folded','first defeat',Counter(d for d,_,_ in runs),
                  'wave 34 leaks old/new (incl. stress)',sum(p for _,p,_ in runs),sum(l[34] for _,_,l in runs),
                  'leaks by wave (incl. stress)',{n:sum(l[n] for _,_,l in runs) for n in runs[0][2]
                                                 if any(l[n] for _,_,l in runs)},flush=True)
