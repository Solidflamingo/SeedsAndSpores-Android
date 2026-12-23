"""Unique ElevenLabs foley for every combat entry. Resume without rebilling saved takes."""
import json,time,sys,urllib.error
from concurrent.futures import ThreadPoolExecutor
from attack_foley import request,project,folder
records=json.loads((project/'Content/Data/Gem TD v7.9 data.json').read_text(encoding='utf-8-sig'))['towers']
families=dict(Emerald='oak acorn woody cork ponk',Ruby='poppy pod rattling snap',Diamond='edelweiss silky puff of airborne down',Aquamarine='watermoss bubble bloop',Sapphire='bluebell porcelain petal clink',Amethyst='mushroom cap rubbery boing',Opal='oyster pearl seashell clack',Topaz='sunflower kernels golden fizz')
grades=dict(zip('Chipped Flawed Normal Flawless Perfect Great'.split(),['tiny delicate single tick','light springy double flick','crisp full snap with a little flutter','forceful resonant burst with fluttering echoes','deep punchy layered crack with a glittering tail','majestic bassy release with a brief cascade of bright sparkles']))
prompts=dict(line.split(' ',1) for line in """h015 pair of velvet bat wings flapping sharply
h01O bloodroot cracking earth and sap popping
h01N dark leathery hellebore petals clicking shut
h01B lotus scoop of water thumping up
h018 jade vine unfurls with a leafy whip
h03X green hellebore stem snaps with a drop of resin
h040 passionflower icy filament sweep with frost snap
h017 hydrangea cluster of small petal pops
h029 spider lily hot filaments spring apart sizzling
h01A silver ragwort crisp paper leaf flutter
h016 fire lily snaps open with a punch of hot air and crackling embers
h019 night cactus flower exhales a soft shimmering puff
h014 yellow slipper orchid hollow shoe plonk
h02U ancient bloodroot heavy double ground crack and sap splatter
h04Z sandbox fruit explodes with hard pod clatter
hatw star jasmine five glinting petal flicks
h051 night jasmine cool breathy rustle
h050 white jasmine airy soft pollen swish
h059 titan arum deep rubbery belch of gas
h05E solar blood lily roaring flare ending in three hot sparks
h02L cascading jade vines heavy braided lash with rattling leaves
h04U mistletoe sticky berry slingshot
h056 cattleya springy cupped orchid opens with a papery whump
h05D blue water lily bubbling liquid flute-like pop
h02W sacred lotus broad water surge with a hollow drop
h02V monstera broad perforated leaf flaps like a fan
h04T Andean flower spike shower of hard seeds
e006 flame lily quick fiery whoosh and hiss
h04Y royal bat flower swarm of leather wingbeats with low thump
h058 dahlia petals tumble in a round rustling puff
h02P grand hydrangea bouquet of cascading crunchy pops
h04V pitcher plant hollow gulp followed by acid fizz
h05F king protea thick bracts crack apart with a woody boom
h04S desert leaves scraping sand then a dry rip
h04W bristlecone pine cone cork crack with needle scatter
h035 bamboo hollow paired pole clonk
h05A wax flower sticky snap and glassy tap
h03Z dragon tree resinous bark splits and hisses
h02K golden orchid pouch booms with a pearl clatter
h041 Siberian bugloss little frozen water spray
h02J cockscomb feathery red fan swats air
h02Q cabbage rose layered petals rapidly unroll
h05C ghost pipe hollow icy air chuff
h05G blushing bride soft fabric petals swish then snap
h033 sage dry bristles brush frosty crystals
h02M alpine aster starburst of crunchy ice
h02R black eyed susan sunflower disc seeds rattle out
h02O frosted silver ragwort crystalline leaf shatter and snow rush
h057 giant waterlily broad wet pad slap with bubbles
h052 blue poppy icy pod pops with falling beads
h04X autumn gentian ceramic flower cup flick
h053 Japanese iris silk petals sweep with water snap
h054 larkspur cascade of tiny glass petals
h055 clematis climbing tendril plucks then springs
h05B cosmos star dust scatters in a warm shimmering puff
h02N paper lantern husk crackles and ignites
h03Y peacock plant striped leaves spread like a fan
h04A rafflesia fleshy bloom plops with gas puff
n00H gardener shovel flicks a clod of dirt
n000 bird of paradise feather slap underfoot
n00C crown of thorns sharp bramble snap
n002 purple passionflower filaments vibrate and fizz
n004 bearded iris brushy pollen puff
n008 monkshood toxic spore hiss
n00E trumpet creeper hollow trumpet shaped pod puff
n001 sundew sticky suction plop
n009 moonflower cool air pulse
n003 magnolia thick leaf crunch
n00A elderflower spray of frothy bubbles
n00F viper bugloss thorny hiss and snap
n005 ghost orchid transparent icy shimmer""".splitlines())
for k,v in records.items():
 if v['family']:prompts[k]=families[v['family']]+', '+grades[v['grade']]
assert set(prompts)==set(records)
def take(k):
 for wait in [2,6,15]:
  try:
   request(('Cast109_'+k,prompts[k]))
   return
  except urllib.error.HTTPError as e:
   if e.code not in (429,500,502,503):raise
  except TimeoutError:pass
  time.sleep(wait)
 raise RuntimeError(k)
if __name__=='__main__':
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(take,sys.argv[1:] or sorted(prompts)))
 print(len(prompts),'entries')
