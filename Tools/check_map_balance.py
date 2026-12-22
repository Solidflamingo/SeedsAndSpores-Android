"""Compare genuine map object records and every lane's draft branches to the import.
Run after reading war3map.w3u, war3map.w3a, war3map.w3q and war3map.j into Saved/MapRead.
Only parses the specific roll predicates. Never executes map code.
"""
import csv, hashlib, json, re, struct, math, sys
from pathlib import Path
from collections import Counter
project=Path(__file__).resolve().parents[1]
folder=project/'Saved'/'MapRead'
data=json.loads((project/'Content/Data/Gem TD v7.9 data.json').read_text('utf-8-sig'))
if len(sys.argv)>1:
    assert hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest().upper()==data['sha256']
towers=data['towers']
raw=data['raw_object_overrides']
def objects(ext):
    buf=(folder/('war3map.'+ext)).read_bytes()
    p=0
    def take(fmt):
        nonlocal p
        item,=struct.unpack_from('<'+fmt,buf,p)
        p+=struct.calcsize('<'+fmt)
        return item
    def code():
        return take('4s').decode('latin1')
    assert take('i')==2
    table={}
    for custom in range(2):
        for n in range(take('i')):
            base,ident=code(),code()
            obj={'base':base}
            table[ident if custom else base]=obj
            for _ in range(take('i')):
                key,kind=code(),take('i')
                if ext!='w3u':
                    level,column=take('i'),take('i')
                    if level>1:key+='_'+str(level)
                if kind==3:
                    end=buf.index(b'\0',p)
                    val=buf[p:end].decode('utf8','replace')
                    p=end+1
                else:val=take(['i','f','f'][kind])
                obj[key]=val
                code()
    assert p==len(buf)
    return table

units=objects('w3u')
abilities=objects('w3a')
research=objects('w3q')
def same(a,b):
    return a==b or (isinstance(a,(int,float)) and isinstance(b,(int,float)) and math.isclose(a,b,abs_tol=.00001,rel_tol=1e-6))
used={z for row in towers.values() for z in row['abilities']}
checked=0
for table,kind,ids in [(units,'units',towers),(abilities,'abilities',used),(research,'research',['R000','R001'])]:
    for key in sorted(ids):
        obj=table[key]
        for field,value in obj.items():
            if isinstance(value,str) and field not in ['base','uabi','ua1t','ua1g','ua1p','ua2g','ua2t','atar']:continue
            imported=raw[kind][key].get(field)
            assert same(value,imported),(key,field,value,imported)
            checked+=1
for key,row in towers.items():
    obj=units[key]
    for name,field in dict(attack_enabled='uaen',attack_type='ua1t',targets='ua1g',base_damage='ua1b',dice='ua1d',sides='ua1s',cooldown='ua1c',range='ua1r').items():
        assert same(row.get(name),obj.get(field)),(key,name,row.get(name),obj.get(field))
    assert row['abilities']==list(filter(None,obj.get('uabi','').split(','))),key
print(len(towers),'towers',len(used),'abilities',checked,'map fields verified')

j=(folder/'war3map.j').read_bytes().decode('utf8','replace').splitlines()
pred={l.split()[1]:j[i+1][6:].strip() for i,l in enumerate(j) if l.startswith('function ') and l.endswith('returns boolean') and j[i+1].startswith('return')}
def condition(name,q,n):
    expr=pred[name]
    pair=re.fullmatch(r'GetBoolean(And|Or)\((\w+)\(\),(\w+)\(\)\)',expr)
    if pair:
        op,a,b=pair.groups()
        return (all if op=='And' else any)([condition(a,q,n),condition(b,q,n)])
    def atom(expr):
        expr=expr.replace("GetPlayerTechCountSimple('R000',GetTriggerPlayer())",'q').replace('rv[1]','n')
        m=re.fullmatch(r'\(([qn])(>=|==|<=|>|<)(\$\w+|\d+)\)',expr)
        assert m,(expr,name)
        left,op,right=m.groups()
        a=q if left=='q' else n
        b=int(right[1:],16) if right.startswith('$') else int(right)
        return {'>=':a>=b,'==':a==b,'<=':a<=b,'>':a>b,'<':a<b}[op]
    return all(atom(s) for s in expr.split('and'))
starts=[i for i,s in enumerate(j) if s=='set rv[1]=GetRandomInt(1,80)']
assert len(starts)==8
assert 'set lx[i]=83' in j and 'set lx[bj_forLoopAIndex]=(lx[bj_forLoopAIndex]+1)' in j
assert len(data['extra_chance'])==research['R001']['glvl']+1
assert len(data['quality'])==research['R000']['glvl']+1
for i,odds in enumerate(data['extra_chance']):
    assert odds['eligible_outcomes']==3+i and odds['roll_count']==83+i
for lane,start in enumerate(starts,1):
    assert 'set rv[1]=GetRandomInt($B,80)' in j[start:start+7]
    assert f'set rv[1]=GetRandomInt(1,lx[{lane}])' in j[start:start+7]
    rules=[]
    for line in j[start+7:start+280]:
        m=re.match(r'if\((\w+)\(\)\)then',line)
        if m:rules.append(('if',m[1]))
        elif line=='endif':rules.append(('end',''))
        elif 'De[' in line:break
        elif line.startswith("call SetUnitAbilityLevelSwapped('S008',"):
            assert rules.pop()[0]=='if'
            rules.append(('if',None))
        else:
            m=re.fullmatch(r"call ReplaceUnitBJ\((?:GetTriggerUnit\(\)|bj_lastReplacedUnit),'(\w+)',3\)",line)
            assert m,line
            rules.append(('tower',m[1]))
    assert rules[-1][0]=='if' and pred[rules[-1][1]]=='(rv[1]>=81)'
    for q,grade in enumerate(data['quality']):
        assert grade['gold_to_reach']==(research['R000']['gglb']+(q-1)*research['R000']['gglm'] if q else 0)
        result=[]
        for n in range(1,81):
            active=[True]
            key=None
            for action,value in rules[:-1]:
                if action=='if':active.append(active[-1] and (value is None or condition(value,q,n)))
                elif action=='end':active.pop()
                elif active[-1]:key=value
            result.append(key)
        assert result==grade['ordinary_outcomes_1_to_80'],(lane,q,[(i+1,a,b) for i,(a,b) in enumerate(zip(result,grade['ordinary_outcomes_1_to_80'])) if a!=b][:5])
        counts=Counter(towers[key]['grade'] for key in result)
        assert all(counts[k]*1.25==p for k,p in grade['percent'].items())
print('Verified all 5760 ordinary draws in 8 lane scripts, 9 rarity levels and 6 bonus levels')


# Inspect actual spawned actors, including second weapons and intentional differences.
runtime=project/'Saved/TowerBalance.psv'
if not runtime.exists():
    print('Run GardenAudit for live actor comparisons.')
    sys.exit(0)
with runtime.open(encoding='utf-8-sig') as f:
    stats={row['id']:row for row in csv.DictReader(f,delimiter='|')}
assert stats.keys()==towers.keys()
labels=dict(zip(('Chipped','Flawed','Normal','Flawless','Perfect','Great'),('Tiny','Fertile','Verdant','Exalted','Ancient','Primordial')))
out=project.parent/'Previews/Tower balance.csv'
with out.open('w',encoding='utf-8-sig',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(['Seed or plant','Map tower','ID','Map cooldown','Base weapon interval','Base damage','Damage dice','Range','Attack','Target filter','Poison DPS','Slow %','Seconds','Crit chances (%)','Corresponding multipliers','Max direct targets','Extra shot power','Auras','Burn DPS','Armor penalty','Map abilities','Differences and estimates','Map script notes'])
    for key,v in sorted(stats.items(),key=lambda row:row[1]['plant']):
        o=units[key]
        row=towers[key]
        if row['family']:assert v['plant'].startswith(labels[row['grade']]+' '),key
        prefix='ua2' if o.get('uaen')==2 else 'ua1'
        notes=[]
        assert bool(int(v['enabled']))==(o.get('uaen',1)!=0)
        for field,suffix in dict(base='b',dice='d',sides='s',cooldown='c',range='r',attack='t',targets='g').items():
            value=o.get(prefix+suffix)
            if value is None:continue
            actual=v[field] if isinstance(value,str) else float(v[field])
            if same(value,actual):continue
            if field=='cooldown' and key=='h005' and actual==1:
                notes.append('Requested Poppy adjustment')
            elif field=='cooldown' and value==0 and actual==.05:
                notes.append('Game minimum 0.05 s')
            elif key=='n000' and field in ('range','targets'):
                assert float(v['range'])==o['ua2r'] and v['targets']=='ground,air'
            else:raise ValueError((key,field,value,actual))
        if key=='n000':notes.append('Ground 130 and air 850')
        if 'ua1r' not in o and 'uacq' not in o:notes.append('Range estimated')
        if 'ua1d' not in o and int(v['dice']):notes.append('Dice count inherited or estimated')
        if not v['targets']:notes.append('Default target filter')
        if 'ua1t' not in o:notes.append('Default damage type')
        for z in row['abilities']:
            ab=abilities[z]
            if ab['base']=='Aspo':assert same(float(v['poison']),ab['Spo1'])
            if ab['base']=='Aroc':
                if 'Efk3' in ab:assert int(v['maxTargets'])==ab['Efk3']+1
                else:notes.append('Barrage cap unspecified')
                if 'Efk1' in ab:assert same(float(v['extraDamage']),ab['Efk1'])
                else:notes.append('Extra power estimated')
        crits=[abilities[z] for z in row['abilities'] if abilities[z]['base']=='ACct']
        assert [float(s) for s in v['crit'].split(' + ') if s]==[ab.get('Ocr1',20) for ab in crits],key
        assert [float(s) for s in v['critScale'].split(' + ') if s]==[ab.get('Ocr2',2) for ab in crits],key
        if len(crits)>1:notes.append('Independent rolls, strongest hit wins')
        if key=='n005':notes.append('Incineration implemented with stacking damage and death blast')
        pauses={'n008':0.30,'n00C':1.00,'n002':3.52,'n003':5.02}
        if key in pauses:notes.append('Effective action interval %g seconds'%pauses[key])
        if key in ['h040','h041','n009','n00A','h02U']:notes.append('Inherited spell geometry uses estimated values where absent')
        script=data['attack_notes'].get('h01N' if key=='h02V' else key,{}).get('effect','')
        writer.writerow([v['plant'],row['name'],key,o.get(prefix+'c',''),v['cooldown'],v['base'],v['dice']+'d'+v['sides'],v['range'],v['attack'],v['targets'],v['poison'],round(100*float(v['slow']),2),v['duration'],v['crit'],v['critScale'],'All in range' if int(v['maxTargets'])>1000 else v['maxTargets'],v['extraDamage'],v['auras'],v['burn'],v['armorHit'],' '.join(row['abilities']),'. '.join(notes),script])
print('Verified runtime stats and labels for',len(stats),'towers. Report:',out)
