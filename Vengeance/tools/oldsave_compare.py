"""Compares what the game made of old V:R saves with the saves themselves, without starting the game.

usage: python Vengeance/tools/oldsave_compare.py <folder with the logs of the oldsave_*.txt tests> [<folder with the saves>]
Run in the root of the source. Quests and facts (moved to today's numbers by the tables of VROldSaveStory.cpp), and per
merc the slot, the name and how many of his places hold an item, are read from each old save (oldsave_reader.py) and
from the first "oldsave report" of the test's log. Exit code 0: nothing differs.
"""
import sys,re,glob
sys.path.insert(0,'Vengeance/tools')
import oldsave_reader as o
if len(sys.argv)<2: sys.exit(__doc__)
D=sys.argv[1]
SAVES=sys.argv[2] if len(sys.argv)>2 else 'C:/Vengeance/stock-test/oldsaves'
bad=False
src=''.join(open(f,encoding='latin1').read() for f in glob.glob('Vengeance/VR*.h')+glob.glob('Strategic/Quests.h')+glob.glob('Ja2/*.h'))
st=open('Vengeance/VROldSaveStory.cpp',encoding='latin1').read()
def const(n):
    m=re.search(r'\b'+n+r'\b\s*(?:=\s*|\s+)(\d+)',src); 
    return int(m.group(1)) if m else None
def table(name):
    b=re.search(name+r'\[\] = \{(.*?)\n\};',st,re.S).group(1)
    return {int(a):const(n) for a,n in re.findall(r'\{ (\d+), (\w+) \}',b)}
Q=table('gVROldQuestCopies'); F=table('gVROldFactCopies')
runs={'oldsave_strategic':'AutoSaveGame02','oldsave_strategic_old_inventory':'SaveGame04','oldsave_sector':'SaveGame02'}
for n in 'AutoSaveGame01 AutoSaveGame03 AutoSaveGame04 AutoSaveGame05 QuickSave SaveGame01 SaveGame03 SaveGame11 SaveGame12'.split(): runs['oldsave_all_'+n.lower()]=n
for run,save in runs.items():
    d=open(SAVES+'/'+save+'.sav','rb').read()
    b,e,s=o.walk(d); at={x[0]:x[1] for x in b}
    q0=at['Quests and facts']; q={k:d[q0+k] for k in range(255)}; f={k:d[q0+255+k] for k in range(700)}
    for m,t in((Q,q),(F,f)):
        old={k:t[k] for k in m}
        for k in m: t[k]=0
        for k,v in m.items():
            if old[k] or v is not None: t[v]=old[k]
    q={k:v for k,v in q.items() if v}; f={k:v for k,v in f.items() if v}
    r=o.Reader(d,at['Soldiers']); team={}
    for slot in range(254):
        if not r.u8(): continue
        nm=d[r.o+2:r.o+22].decode('utf-16le','replace').split('\0')[0]; r.skip(1416)
        n=r.i32(); c=0
        for _ in range(n):
            if o.read_object(r): c+=1
            r.skip(8)
        r.skip(o.SOLDIER_AFTER_INV); r.skip(20*r.u32()); 
        if r.u8(): r.skip(128)
        if slot<38: team[slot]=(nm,c)
    log=open(f'{D}/VengeanceTest-{run}.out',encoding='latin1').read()
    rep=log[log.index('OLDSAVE report'):]; 
    lq=dict((int(a),int(b_)) for a,b_ in re.findall(r'(\d+)=(\d+)',re.search(r'  quests:(.*)',rep).group(1)))
    lf=dict((int(a),int(b_)) for a,b_ in re.findall(r'(\d+)=(\d+)',re.search(r'\d+ facts:(.*)',rep).group(1)))
    first=rep[:rep.index("of the player's team")]
    lt={int(a):(n,int(c)) for a,n,c in re.findall(r'slot (\d+): (.*?), profile .*? items (\d+),',first)}
    dq={k:(q.get(k),lq.get(k)) for k in set(q)|set(lq) if q.get(k)!=lq.get(k)}
    df={k:(f.get(k),lf.get(k)) for k in set(f)|set(lf) if f.get(k)!=lf.get(k)}
    dt={k:(team.get(k),lt.get(k)) for k in set(team)|set(lt) if team.get(k)!=lt.get(k)}
    print(save,'mercs',len(lt),'items',sum(c for _,c in team.values()),'| quests',len(q),'facts',len(f),'| differ: quests',dq,'facts',df,'team',dt)
    bad=bad or bool(dq or df or dt)
sys.exit(1 if bad else 0)
