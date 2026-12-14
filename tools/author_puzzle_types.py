"""Explicit purpose classifications; never infer a solution's type from wording.

Metadata is independent of the source-qualified guide recipes. New recipes must
be classified here before the canonical check can pass. Mixed episodes keep
their native receipt order; disabling a type never skips its unsolved operation.
"""
from pathlib import Path
import json,sys
from ordinary_interaction_fixtures import retired_recipes
ROOT=Path(__file__).resolve().parents[1]
NAV={
1:'citadel_of_trials',
2:'deist_safe_stairs mysidia_masks dreadnought_escape',
3:'',
4:'troia_castle_treasury',
5:'library_policy ghido_stone_chests gohn_city_search exdeath_castle_crossing karnak_escape ship_graveyard_jumps trench_chest_switches catapult_clues surgate_books',
6:'ancient_castle_hidden_stairs phoenix_cave kefkas_tower opera narshe_chase burning_house phantom_train narshe_light_path dream_train zone_eater_roof zone_eater_bridges zone_eater_stepping_stones darills_tomb owzers_mansion sealed_gate floating_continent ebots_rock zozo_clock zozo_clock_reward south_figaro_infiltration gerad_passage imperial_palace',
}
OTHER={
1:'earth_rod_slab',
2:'fynn_incantation kashuan_sunfire coliseum_escape',
3:'',4:'magnetic_cave',5:'',
6:'mobliz_letters terra_defense narshe_battle lola_reply cyan_zozo solitary_island esper_cave dream_armor dream_doma late_opera_dragon',
}
OVERRIDES={
'nepto_forms':['Defeat the guardian.'],
'owen_forms':['Defeat the guardian.'],
'lake_forms':['Defeat the guardian.','Speak to the dwarf.'],
'yeti_cave':['Defeat {0}. Contact starts this encounter; request guidance again after battle.','Choose the first option to take the magicite, then win the battle.','Bring Mog in the active party before talking to the yeti.'],
'dream_reunion':['Defeat {0}. Contact starts this encounter; request guidance again after battle.'],
'imperial_palace':['Talk to {0}. Request guidance at each choice.','Continue to {0}. Request guidance at each choice.'],
'opera':['Follow performance cues.','Talk to {0}.','Read {0}.','Enter the stage.','Fight {0}.'],
'ebots_rock':['Fight {0}.'],
'south_figaro_infiltration':['Choose the first option.','Choose the second option.','Choose the second option. Use Steal against {0} to take the merchant disguise, then request guidance after battle.','Use Steal against {0} to take the merchant disguise, then request guidance after battle.','Use Steal against {0} to take the soldier disguise, then request guidance after battle.','Fight {0}.'],
'kefkas_tower':['Fight {0}.'],
'burning_house':['Fight {0}.'],
'phantom_train':['Fight {0}.'],
'owzers_mansion':['Fight {0}.'],
'gerad_passage':['Fight {0}.'],
'narshe_chase':['Open the Treasure Chest.','Talk to {0} to rescue Mog.'],
}
def recipe_rows(data):
 for section in ('puzzles','form_guides','story_guides'):
  for row in data.get(section,[]):yield row['id'],row
 for section in ('library_policy','catapult_guide','stone_guide','book_guide','pyramid_guide','jachol_guide','fire_ship_guide'):
  if section in data:yield data[section].get('id',section),data[section]
def expected(n,data):
 rows=dict(recipe_rows(data));nav=set(NAV[n].split());other=set(OTHER[n].split())
 if n==6:nav.add('lethe_river')
 if n==5:nav.update(('pyramid_of_moore','jachol_cave','istory_flowers','fire_ship_passages','desert_crossing','gogo_sunken_tower'));other.add('desert_sandworm')
 if n==6:nav.update(('mobliz_hidden_passage','crescent_serpent_trench','vector_infiltration','dream_reunion','yeti_cave','tzen_rescue'))
 if n==3:nav.update(row['id']for row in data.get('form_guides',[]))
 assert not nav&other
 assert set(rows)==nav|other,dict(game=n,unclassified=sorted(set(rows)-nav-other),stale=sorted((nav|other)-set(rows)))
 result={}
 for name,row in rows.items():
  value=dict(kind='navigation'if name in nav else'other')
  if name in OVERRIDES:
   encoded=json.dumps(row,ensure_ascii=False)
   for key in OVERRIDES[name]:assert key in encoded,(name,key)
   value['other']=OVERRIDES[name]
  maps=row.get('maps')
  if name=='library_policy':maps=list(range(272,284))
  if maps:value['maps']=maps
  result[name]=value
 if n==3:result['chocobo_circuit']=dict(kind='navigation',maps=[1])
 return result
def main():
 check='--check'in sys.argv;total=0
 for n in range(1,7):
  p=ROOT/f'data/ff{n}/puzzles.json';data=json.loads(p.read_text(encoding='utf-8'));want=expected(n,data)
  retired={row['id'] for section in ('puzzles','story_guides') for row in retired_recipes(ROOT,f'ff{n}',section)}
  assert not retired.intersection(want),(n,'ordinary interaction republished')
  assert all(len(row['steps'])>=2 for row in data['puzzles']),(n,'standalone puzzle needs multiple steps')
  if check:assert data.get('guidance_types')==want,p
  else:data['guidance_types']=want;p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
  total+=len(want)
 print(f'Puzzle purpose classifications: {total} explicit recipes/native policies, all six games.')
if __name__=='__main__':main()
