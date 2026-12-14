"""Verify the native Vargas placement used by navigation and Storyline."""
from pathlib import Path
import hashlib,json,sys
R=Path(__file__).resolve().parents[1]
def verify_source(o):
 proof=json.loads((R/'docs/re/mt_kolts_native_20261104.json').read_text(encoding='utf-8'));assert proof['scope_tag']=='ff6_Mt_Kolts'
 for locator,wanted in proof['source_script_hashes'].items():
  room,name=locator.split('/');assert hashlib.sha256(json.dumps(o.SCRIPTS[room,name]['mnemonics'],sort_keys=True,separators=(',',':'),ensure_ascii=False).encode()).hexdigest()==wanted,locator
 assert proof['facts']['Map_30360/sc_e_0054']['flags']==[[4,'ScenarioFlag1',40,1]]
 assert proof['facts']['Map_30360/sc_e_0055']['encounters']==[[23,436,22,32,'sc_e_0055_1']]
 assert proof['facts']['Map_30360/sc_e_0055_1']['flags']==[[43,'ScenarioFlag1',41,1]]
 assert proof['battle_references']['436']['script']=='sc_b_0055'
if __name__=='__main__':
 import author_ff6_story_guides as o
 verify_source(o)
 # Only the known native branch gets the final boss pose;all other state
 # records and every original native actor/geometry byte are retained.
 import bake_map_state as b
 source=o.SCRIPTS['Map_30360','sc_map_30360'];objects=[a for a in o.OBJECTS if a['submap']=='Map_30360'];info=json.loads((o.DUMP/'ff6_submaps.json').read_text(encoding='utf-8'));region=b.bake_maps.map_bounds(info['Map_30360'],objects)
 wanted=b.initializer_code(source,'ff6',region);p=R/'data/ff6/mapstate.json';data=json.loads(p.read_text(encoding='utf-8'));old=data['Map_30360']['code'];assert len(old)==len(wanted)==34
 if '--check'in sys.argv:assert old==wanted
 else:
  assert old==wanted or old[20]==[10,0,2,1,-2147483648,-2147483648]and old[:20]==wanted[:20]and old[21:]==wanted[21:]
  data['Map_30360']['code']=wanted;p.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':'))+'\n',encoding='utf-8')
 print('Mt. Kolts: exact native Vargas placement after the sightings and before recruitment.')
