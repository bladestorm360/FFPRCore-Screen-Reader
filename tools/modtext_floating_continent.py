"""Original stay/wait/irreversible-chest guidance, all12 languages."""
from pathlib import Path
import json,sys
from author_floating_continent_guide import MISSED
ROOT=Path(__file__).resolve().parents[1]
ROWS={
 MISSED:dict(en=MISSED,ja='崩壊により、その宝箱には到達できません。{0}へ進んでください。',fr='Ce coffre est inaccessible après l’effondrement. Continuez vers {0}.',it='Quel forziere è irraggiungibile dopo il crollo. Prosegui verso {0}.',de='Diese Truhe ist nach dem Einsturz nicht mehr erreichbar. Gehe weiter zu {0}.',es='Ese cofre queda aislado tras el derrumbe. Continúa hacia {0}.',ko='붕괴 후에는 그 보물 상자에 갈 수 없습니다. {0}(으)로 계속 이동하세요.',zht='崩塌後已無法到達那個寶箱。繼續前往{0}。',zhc='崩塌后已无法到达那个宝箱。继续前往{0}。',ru='После обвала этот сундук недоступен. Продолжайте к {0}.',pt='Esse baú ficou inacessível após o desabamento. Continue até {0}.',th='หลังทางถล่มจะไปถึงหีบใบนั้นไม่ได้แล้ว ไปต่อที่ {0}')}
if __name__=='__main__':
 p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'));langs=set(d['Exit to {0}']);assert len(langs)==12
 for key,row in ROWS.items():
  assert set(row)==langs and all(row.values())
  if'--check'in sys.argv:assert d.get(key)==row,key
  else:assert key not in d or d[key]==row,key;d[key]=row
 if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Floating Continent choices/recovery:chest recovery in all 12 languages.')
