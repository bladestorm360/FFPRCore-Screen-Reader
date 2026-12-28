"""Verify the Palace story and the independently timed soldier tour."""
from pathlib import Path
import hashlib,json,sys
ROOT=Path(__file__).resolve().parents[1]
identity=lambda r:(r['submap'],r['group'],r['entity'],r['raw'])
REASONS={
 'sc_e_0370':('ordinary earlier story encounter',[], 'Pre-invitation226 palace approach sets181 in the earlier Magitek episode. It is separate from the later timed banquet tour, not a free travel edge or a new switch puzzle.'),
 'sc_e_0469':('ordinary story encounter',[], 'Receipt 226 enables the palace escort. The escort sets receipt 227 and leads to the Emperor through ordinary Storyline routing.'),
 'sc_e_0473':('timed soldier tour',['imperial_palace_tour'], 'Receipt 229 precedes the native 240-second timer. Only the running clock enables routes to unvisited soldiers. The earlier escort and later banquet dialogue keep their native controls.'),
 'sc_e_0504':('ordinary story dialogue',[], 'The banquet choices and optional break use the native dialogue reader. Storyline uses receipts 256 and 257 to select the next contact.'),
 'sc_e_0506':('ordinary story reward scene',[], 'Receipt 258 completes the palace story. Storyline routes to the reward scene once receipt 257 is present.')}
def main():
 proof=json.loads((ROOT/'docs/re/palace_native_20261104.json').read_text(encoding='utf-8'));rows={};facts={};sources=None
 for name in('puzzle_mechanics_inventory_20261031.json','puzzle_mechanics_animation_inventory_20261031.json'):
  d=json.loads((ROOT/'docs/re'/name).read_text(encoding='utf-8'))['games']['ff6'];assert sources is None or sources==d['source_sha256'];sources=d['source_sha256'];facts.update(d['script_facts'])
  for row in d['candidates']:
   if row['area_names_en']==['Imperial Palace']:rows.setdefault(identity(row),[]).append(row)
 assert len(rows)==5 and sum(map(len,rows.values()))==5
 guide=json.loads((ROOT/'data/ff6/puzzles.json').read_text(encoding='utf-8'))
 assert all(g['id']!='imperial_palace'for g in guide['story_guides'])
 tour,=[g for g in guide['story_guides']if g['id']=='imperial_palace_tour']
 assert tour['select_when']==[['scenario',229,'eq',1],['scenario',255,'eq',0]]
 authored={}
 for key,variants in rows.items():
  row=variants[0];kind,guides,reason=REASONS[row['script']];locator=row['submap']+'/'+row['script'];wanted=facts[locator]['sha256'];assert proof['source_script_hashes'][locator]==wanted
  authored[key]=dict(game='ff6',**{k:row[k]for k in('submap','group','entity','raw','script')},script_sha256=wanted,disposition=kind,guides=guides,reason=reason,evidence='docs/re/IMPERIAL_PALACE_GUIDE_20261104.md; palace_native_20261104.json; ordinary Storyline route and guide model checks.')
 for role,name in{'objects':'ff6_objects.jsonl','scripts':'ff6_scripts.jsonl','maps':'ff6_master/map.txt','script_master':'ff6_master/script.txt','areas':'ff6_master/area.txt','english_names':'ff6_master/system_en.txt'}.items():
  with(ROOT.parent/'tools/mapdump'/name).open('rb')as f:assert hashlib.file_digest(f,'sha256').hexdigest()==sources[role]
 p=ROOT/'docs/re/puzzle_semantic_review_20261101.json';old=json.loads(p.read_text(encoding='utf-8'));new=dict(old);seen=set();new['decisions']=[]
 for row in old['decisions']:
  key=identity(row)
  if row['game']=='ff6'and key in authored:new['decisions'].append(authored[key]);seen.add(key)
  else:new['decisions'].append(row)
 new['decisions'].extend(v for k,v in authored.items()if k not in seen)
 if '--check'in sys.argv:assert new==old
 else:p.write_text(json.dumps(new,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Palace: five verified story encounters and one timer-gated soldier guide.')
if __name__=='__main__':main()
