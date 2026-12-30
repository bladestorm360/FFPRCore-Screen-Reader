"""One concise source-qualified recovery instruction in all twelve languages."""
from pathlib import Path
import json,sys
R=Path(__file__).resolve().parents[1]
KEY='Take this exit.'
TEXT=dict(en=KEY,ja='この出口から出てください。',fr='Prenez cette sortie.',it='Prendi questa uscita.',de='Nimm diesen Ausgang.',es='Toma esta salida.',ko='이 출구로 나가세요.',zht='從這個出口離開。',zhc='从这个出口离开。',ru='Воспользуйтесь этим выходом.',pt='Use esta saída.',th='ออกทางนี้')
if __name__=='__main__':
 p=R/'data/ff5/mod_text.json';data=json.loads(p.read_text(encoding='utf-8'));assert len(TEXT)==12 and all(TEXT.values())
 if '--check'in sys.argv:assert data.get(KEY)==TEXT
 else:
  assert KEY not in data or data[KEY]==TEXT;data[KEY]=TEXT;p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Istory recovery instruction:all12 supported languages.')
