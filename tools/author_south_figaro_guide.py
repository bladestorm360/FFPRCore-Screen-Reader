"""Complete infiltration objectives from native costumes, choices and receipts."""
from pathlib import Path
import json,hashlib,sys
ROOT=Path(__file__).resolve().parents[1]
CONTACT='Talk to {0}.'
def author(o):
 manifest=json.loads((ROOT/'docs/re/south_figaro_native_20261104.json').read_text(encoding='utf-8'))
 for locator,wanted in manifest['source_script_hashes'].items():
  room,name=locator.split('/');body=o.SCRIPTS[room,name]['mnemonics']
  assert hashlib.sha256(json.dumps(body,sort_keys=True,separators=(',',':'),ensure_ascii=False).encode()).hexdigest()==wanted,locator
 for name,row in manifest['battle_scripts'].items():
  p=ROOT.parent/'tools/puzzle_audit_20261030/broader_audit_20261104/ff6_South_Figaro/battle_scripts'/(name+'.json')
  assert hashlib.sha256(p.read_bytes()).hexdigest()==row['asset_sha256'],name
 c=o.condition;f=o.flag;r=o.rule;t=o.target;rules=[]
 opening=[f(57),f(56),f(55),f(54)]
 # The merchant's fallen pose is current-room local1. Observe the real room
 # before selecting him; leaving via its native return resets that local and
 # permits another Steal attempt if the first battle ended without a costume.
 rules.append(r([*opening,f(52),f(53),c('map',0,62,'ne')],o.entrance(62,1)))
 rules.append(r([*opening,f(52),f(53),c('map',0,62),c('local',1,1)],o.entrance(38,12)))
 rules.append(r([*opening,f(52),f(53),c('map',0,62),c('local',1)],t(62,8,CONTACT,'ev_e_0065')))
 # A merchant can reach the old man's outside entrance directly from the
 # Item Shop's side of town. If already in the boy's house, use its passage.
 clue=[f(57),f(56),f(55),f(52,1),c('south_figaro_cider_clue',0)]
 rules.append(r([*clue,c('map',0,60,'ne'),c('map',0,61,'ne')],o.entrance(61,1)))
 rules.append(r([*clue,c('map',0,60),c('local',1)],t(60,8,CONTACT,'ev_e_0069')))
 rules.append(r([*clue,c('map',0,60),c('local',1,1)],o.entrance(61,2)))
 rules.append(r([*clue,c('map',0,61)],t(61,0,CONTACT,'ev_e_0063')))
 rules.append(r([*opening,f(52,1),f(53),c('map',0,61)],o.entrance(60,2)))
 rules.append(r([*opening,f(52,1),f(53),c('map',0,60),c('local',1)],t(60,8,'Talk to {0}.','ev_e_0069')))
 # Soldier defeat locals belong to the loaded town, while the boy's blocking
 # pose belongs to his loaded room. Observe each through its real entrance.
 # From the town prefer a reachable green soldier; otherwise approach the boy
 # through the house's southern entrance, rather than his blocked northern side.
 rules.append(r([*opening,f(52,1),f(53),c('map',0,38)],*[t(38,i,CONTACT,'ev_e_0065')for i in(103,105)],o.entrance(60,3)))
 rules.append(r([*opening,f(52,1),f(53),c('map',0,60,'ne'),c('map',0,38,'ne')],o.entrance(60,3)))
 rules.append(r([*opening,f(52,1),f(53),c('map',0,60),c('local',1,1)],o.entrance(38,11)))
 rules.append(r([*opening,f(53,1)],t(38,108,'Talk to {0}.','ev_e_0072')))
 # Keep the actual fall/reset of the alternative merchant. A resumed
 # soldier outfit can recover before the clue or after securing cider.
 assert any(x['submap']==o.MAPS[41]['map_name']and x['type_name']=='GotoMap'and x['props'].get('map_id')==42 and x['props'].get('point_id')==3 for x in o.OBJECTS)
 for conditions in ([f(55,1)], [f(55),f(54,1),f(53,1),c('south_figaro_cider_clue',0)]):
  recovery=[f(57),f(56),f(52),*conditions]
  rules.append(r([*recovery,c('map',0,41,'ne')],o.entrance(41,1)))
  rules.append(r([*recovery,c('map',0,41),c('local',1,1)],o.entrance(42,3)))
  rules.append(r([*recovery,c('map',0,41),c('local',1)],t(41,12,CONTACT,'ev_e_0074')))
 # The cider contact uses the same merchant44 battle. When a recovered
 # merchant outfit is already on, the native battle still awards cider.
 rules.append(r([f(57),f(56),f(55),f(54,1),c('south_figaro_cider_clue',0,1)],t(43,7,CONTACT,'ev_e_0073')))
 # The return to the old man passes through the boy's house. Selecting
 # the old man's exterior doorway too early can send the current route
 # back into the occupied street before the boy moves.
 rules.append(r([f(57),f(56),f(55,1),f(52,1),c('map',0,60,'ne'),c('map',0,61,'ne')],o.entrance(60,3)))
 rules.append(r([f(57),f(56),f(55,1),f(52,1),c('map',0,60),c('local',1)],t(60,8,'Talk to {0}.','ev_e_0069')))
 rules.append(r([f(57),f(56),f(55,1),f(52,1),c('map',0,60),c('local',1,1)],o.entrance(61,2)))
 rules.append(r([f(57),f(56),f(55,1),c('map',0,61,'ne')],o.entrance(61,1)))
 rules.append(r([f(57),f(56),f(55,1),c('map',0,61)],t(61,1,'Talk to {0}.','ev_e_0075')))
 rules.append(r([f(57),f(56,1)],t(60,1,'Choose Courage.','ev_e_0076')))
 # The password's purpose is the basement passage into the northern town
 # pocket. Use its actual arrivals before approaching the mansion; a shorter
 # hypothetical town route can stop at an imperial guard instead.
 rules.append(r([f(57,1),f(58),c('map',0,38),c('player_y',0,20,'ge')],o.entrance(58,2)))
 for map_id in [60,61,*range(39,44),*range(53,57),*range(59,66)]:
  rules.append(r([f(57,1),f(58),c('map',0,map_id)],o.entrance(58,2)))
 for map_id in (58,57):rules.append(r([f(57,1),f(58),c('map',0,map_id)],o.entrance(38,7)))
 for map_id in (38,44,45):rules.append(r([f(57,1),f(58),c('map',0,map_id)],o.entrance(46,1)))
 rules.append(r([f(57,1),f(58),c('map',0,46),c('local',1)],*[t(46,i,'Continue to {0}, then request guidance again.','ev_e_0038_1')for i in(7,8,9,10)]))
 # The mansion corridor's costume-removal choice is a real blocking operation
 # before the Celes sighting, distinct from freeing Celes after that scene.
 for disguise in (52,53):rules.append(r([f(57,1),f(58),f(disguise,1)],t(48,19,'Choose Remove disguise.','ev_e_0077')))
 rules.append(r([f(57,1),f(58)],*[t(48,i,'Continue to {0}, then request guidance again.','ev_e_0078')for i in(1,21)]))
 rules.append(r([f(58,1),f(59)],t(50,11,'Choose Remove her bindings.','ev_e_0079')))
 rules.append(r([f(59,1),f(60)],t(50,6,'Choose Take it.','ev_e_0082')))
 rules.append(r([f(60,1),f(61)],t(52,1,'Choose Wind the clock.','entity_default')))
 rules.append(r([f(61,1),f(62)],t(55,1,'Continue to {0}, then request guidance again.','ev_e_0084')))
 rules.append(r([f(62,1),c('map',0,55)],o.entrance(38,14)))
 rules.append(r([f(62,1),c('map',0,38)],o.entrance(1,5)))
 # Native51 switches interior links to aliases626..629. The world initializer
 # selects the physical333/630 entry variant; the planner proves the active
 # native edge. Observe the world before asking for that cave continuation.
 # Warning582 enables583, then the final warning63
 # suppresses both earlier regions; a saved63 goes straight to Tunnel Armor.
 for map_id in range(38,66):rules.append(r([f(62,1),c('map',0,map_id)],o.entrance(1,5)))
 rules.append(r([f(62,1),c('map',0,1)],o.entrance(630,2),o.entrance(333,2)))
 rules.append(r([f(62,1),c('map',0,328)],o.entrance(626,1)))
 rules.append(dict(when=[f(62,1),f(63,1)],targets=[t(626,3,'Fight {0}.','ev_e_0086')],finish_on_scenario=64))
 rules.append(r([f(62,1),f(63),c('map',0,626)],t(626,2,'Continue to {0}, then request guidance again.','ev_e_0085')))
 rules.append(r([f(62,1),f(63),f(582)],t(629,7,'Continue to {0}, then request guidance again.','ev_e_0085_1')))
 rules.append(r([f(62,1),f(63),f(582,1),f(583)],t(627,21,'Continue to {0}, then request guidance again.','ev_e_0085_2')))
 rules.append(r([f(62,1),f(63),f(582,1),f(583,1)],t(626,2,'Continue to {0}, then request guidance again.','ev_e_0085')))
 for rule in rules:
  for goal in rule.get('targets',[]):
   world=goal['map']in(1,333,630) and goal.get('entity',-1)<0
   # The existing strict event-avoidance planner is indoor-only. Opt into the
   # ordinary walking-world policy only for the reviewed town-to-cave leg.
   goal.update(avoid_other_events=not world,allow_scripted_crossings=True,allow_world_transit=world)
 g=o.guide('south_figaro_infiltration',[1,*range(38,66),328,333,*range(626,631)],'',rules,[f(50,1),f(51,1),f(64),f(297)])
 g.update(first_match=True,select_when=[f(50,1),f(51,1),f(64),f(297)],complete_scenario=64,inactive='No puzzle guide for this map',source_script_hashes=manifest['source_script_hashes'],evidence='docs/re/SOUTH_FIGARO_INFILTRATION_20261104.md')
 return g
if __name__=='__main__':
 import author_ff6_story_guides as o
 p=ROOT/'data/ff6/puzzles.json';d=json.loads(p.read_text(encoding='utf-8'));g=author(o)
 if'--check'in sys.argv:assert[row for row in d['story_guides']if row['id']==g['id']]==[g]
 else:
  d['story_guides']=[row for row in d['story_guides']if row['id']!=g['id']]+[g]
  p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('South Figaro: full costume/cider/password/Celes/key/clock/escape/cave/boss sequence; old guides preserved.')
