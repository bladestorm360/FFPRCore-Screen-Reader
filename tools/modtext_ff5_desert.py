"""Original current/encounter instructions in every supported game language."""
from pathlib import Path
import json,sys
from author_ff5_desert import RIDE,STEP,FIGHT,RETRY
R=Path(__file__).resolve().parents[1];CUE='Ride the current'
TEXT={
'en':(CUE,RIDE,STEP,FIGHT,RETRY),
'ja':('流砂に乗る','流砂に身を任せてください。','南へ一歩進んでください。','「はい」を選んでください。 戦闘に勝ってください。','調べてください。'),
'fr':('Suivez le courant','Laissez le courant vous emporter.','Faites un pas vers le sud.','Choisissez « Oui ». Remportez le combat.','Interagissez.'),
'it':('Segui la corrente','Lasciati trasportare dalla corrente.','Fai un passo a sud.','Scegli «Sì». Vinci la battaglia.','Interagisci.'),
'de':('Lass dich treiben','Lass dich von der Strömung treiben.','Geh einen Schritt nach Süden.','Wähle „Ja“. Gewinne den Kampf.','Interagiere.'),
'es':('Sigue la corriente','Deja que la corriente te arrastre.','Da un paso al sur.','Elige «Sí». Gana el combate.','Interactúa.'),
'ko':('흐름을 타세요','흐름에 몸을 맡기세요.','남쪽으로 한 칸 이동하세요.','‘예’을(를) 고르세요. 전투에서 이기세요.','상호작용하세요.'),
'zht':('順著流沙移動','讓流沙帶著你前進。','向南走一步。','選擇「是」。 贏得戰鬥。','進行互動。'),
'zhc':('顺着流沙移动','让流沙带着你前进。','向南走一步。','选择“是”。 赢得战斗。','进行互动。'),
'ru':('Двигайтесь по течению','Позвольте течению нести вас.','Сделайте шаг на юг.','Выберите «Да». Выиграйте бой.','Взаимодействуйте.'),
'pt':('Siga a corrente','Deixe a corrente levar você.','Dê um passo ao sul.','Escolha “Sim”. Vença a batalha.','Interaja.'),
'th':('เคลื่อนตามกระแส','ปล่อยให้กระแสพัดพาไป','ก้าวไปทางใต้หนึ่งก้าว','เลือก “ใช่” ชนะการต่อสู้','โต้ตอบ'),
}
def main():
 check='--check'in sys.argv;assert len(TEXT)==12 and all(len(v)==5 for v in TEXT.values())
 for path,keys in((R/'data/common/mod_text.json',[CUE]),(R/'data/ff5/mod_text.json',[RIDE,STEP,FIGHT,RETRY])):
  d=json.loads(path.read_text(encoding='utf-8'))
  for key in keys:
   i=TEXT['en'].index(key);wanted={lang:values[i]for lang,values in TEXT.items()}
   if check:assert d.get(key)==wanted,key
   else:assert key not in d or d[key]==wanted;d[key]=wanted
  if not check:path.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Desert:five concise current/encounter keys in all12 supported languages.')
if __name__=='__main__':main()
