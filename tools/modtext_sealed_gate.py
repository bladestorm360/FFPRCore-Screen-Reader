"""Sealed Gate contact instructions in all twelve supported languages."""
from pathlib import Path
import json,sys
ROOT=Path(__file__).resolve().parents[1]
ROWS=[
dict(en='Examine {0}.',ja='{0}を調べてください。',fr='Examinez {0}.',it='Esamina {0}.',de='Untersuche {0}.',es='Examina {0}.',ko='{0}을 조사하세요.',zht='調查{0}。',zhc='调查{0}。',ru='Осмотрите {0}.',pt='Examine {0}.',th='สำรวจ {0}'),
dict(en='Open the Treasure Chest.',ja='宝箱を開けてください。',fr='Ouvrez le coffre.',it='Apri lo scrigno.',de='Öffne die Schatztruhe.',es='Abre el cofre.',ko='보물 상자를 여세요.',zht='打開寶箱。',zhc='打开宝箱。',ru='Откройте сундук.',pt='Abra o baú.',th='เปิดหีบสมบัติ'),
dict(en='Step on {0} to open the passage.',ja='{0}を踏んで通路を開いてください。',fr='Marchez sur {0} pour ouvrir le passage.',it='Sali su {0} per aprire il passaggio.',de='Tritt auf {0}, um den Durchgang zu öffnen.',es='Pisa {0} para abrir el pasadizo.',ko='{0}을 밟아 통로를 여세요.',zht='踩下{0}開啟通道。',zhc='踩下{0}打开通道。',ru='Наступите на {0}, чтобы открыть проход.',pt='Pise em {0} para abrir a passagem.',th='เหยียบ {0} เพื่อเปิดทางผ่าน')]
if __name__=='__main__':
 p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'))
 for row in ROWS:
  assert len(row)==12
  if'--check'in sys.argv:assert d.get(row['en'])==row
  else:assert row['en']not in d or d[row['en']]==row;d[row['en']]=row
 if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Sealed Gate contact instructions verified in all 12 languages.')
