"""Four original navigation/party/choice instructions in all twelve locales."""
from pathlib import Path
import json,sys
from author_yeti_guide import ENTRY,FALL,SKULL,MOG
ROOT=Path(__file__).resolve().parents[1]
TEXT={
'en':(ENTRY,FALL,SKULL,MOG),
'ja':('「はい」を選んでください。','スイッチを操作して下の部屋へ落ちてください。','「はい」を選んでください。 戦闘に勝ってください。','雪男と話す前に、モグをパーティーに加えてください。'),
'fr':('Choisissez « Oui ».','Actionnez l’interrupteur pour tomber dans la salle en dessous.','Choisissez « Oui ». Remportez le combat.','Placez Mog dans l’équipe active avant de parler au yéti.'),
'it':('Scegli «Sì».','Aziona l’interruttore per cadere nella stanza sottostante.','Scegli «Sì». Vinci la battaglia.','Metti Mog nel gruppo attivo prima di parlare con lo yeti.'),
'de':('Wähle „Ja“.','Betätige den Schalter, um in die Kammer darunter zu fallen.','Wähle „Ja“. Gewinne den Kampf.','Nimm Mog in die aktive Gruppe auf, bevor du mit dem Yeti sprichst.'),
'es':('Elige «Sí».','Acciona el interruptor para caer a la cámara inferior.','Elige «Sí». Gana el combate.','Incluye a Mog en el grupo activo antes de hablar con el yeti.'),
'ko':('‘예’을(를) 고르세요.','스위치를 조작해 아래 방으로 떨어지세요.','‘예’을(를) 고르세요. 전투에서 이기세요.','설인과 대화하기 전에 모그를 전투 파티에 넣으세요.'),
'zht':('選擇「是」。','操作開關，落入下方的房間。','選擇「是」。 贏得戰鬥。','與雪人交談前，請讓莫古加入出戰隊伍。'),
'zhc':('选择“是”。','操作开关，落入下方的房间。','选择“是”。 赢得战斗。','与雪人交谈前，请让莫古加入出战队伍。'),
'ru':('Выберите «Да».','Нажмите переключатель, чтобы упасть в комнату внизу.','Выберите «Да». Выиграйте бой.','Возьмите Мога в действующую группу, прежде чем говорить с йети.'),
'pt':('Escolha “Sim”.','Acione o interruptor para cair na câmara abaixo.','Escolha “Sim”. Vença a batalha.','Coloque Mog no grupo ativo antes de falar com o yeti.'),
'th':('เลือก “ต้องการ”','ใช้สวิตช์เพื่อร่วงลงสู่ห้องด้านล่าง','เลือก “ต้องการ” ชนะการต่อสู้','ให้ม็อกอยู่ในกลุ่มต่อสู้ก่อนคุยกับเยติ'),
}
if __name__=='__main__':
 assert len(TEXT)==12
 p=ROOT/'data/ff6/mod_text.json';data=json.loads(p.read_text(encoding='utf-8'))
 for index,key in enumerate(TEXT['en']):
  wanted={lang:values[index]for lang,values in TEXT.items()};assert all(wanted.values())
  if '--check'in sys.argv:assert data.get(key)==wanted
  else:assert key not in data or data[key]==wanted;data[key]=wanted
 if '--check'not in sys.argv:p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Yeti:four instructions/all12 locales;Navigation entrance/fall and Other magicite choice/Mog setup.')
