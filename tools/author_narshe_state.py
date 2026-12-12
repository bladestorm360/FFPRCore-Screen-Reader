"""Only the source-qualified scenery display rows become projection no-ops."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
def expected(room):
 import author_ff6_story_guides as o,bake_maps,bake_map_state
 infos=json.loads((o.DUMP/'ff6_submaps.json').read_text(encoding='utf-8'))
 region=bake_maps.map_bounds(infos[room],[a for a in o.OBJECTS if a['submap']==room])
 return bake_map_state.initializer_code(o.SCRIPTS[room,'sc_'+room.lower()],'ff6',region)
if __name__=='__main__':
 p=ROOT/'data/ff6/mapstate.json';d=json.loads(p.read_text(encoding='utf-8'))
 for room,index in (('Map_20010',21),('Map_20020',37)):
  old=d[room]['code'];code=expected(room)
  assert len(old)==len(code);diff=[i for i,(a,b)in enumerate(zip(old,code))if a!=b]
  assert not diff or diff==[index],(room,diff)
  if diff:assert old[index]==[9]and code[index]==[0]
  if '--check' in sys.argv:assert old==code
  else:d[room]['code']=code
  print(f'{room}: exact CloseView1 projection correction {diff}. Other fields preserved.')
 if '--check' not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,separators=(',',':'))+'\n',encoding='utf-8')
