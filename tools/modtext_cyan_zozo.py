"""Concise choice and optional-mechanic guidance in all twelve game locales."""
from pathlib import Path
import json,sys
from author_cyan_zozo import LETTER, DRAGON
ROOT=Path(__file__).resolve().parents[1]
TEXT={
'en':(LETTER, DRAGON),
'ja':('マランダでローラの返事を伝書鳩に渡し、ゾゾに戻ってください。', '任意：このスイッチでドラゴンを放ち、戦闘に勝ってください。'),
'fr':('Remettez la réponse de Lola au pigeon à Maranda, puis revenez à Zozo.', 'Facultatif : actionnez cet interrupteur pour libérer le dragon, puis gagnez le combat.'),
'it':('Consegna la risposta di Lola al piccione a Maranda, poi torna a Zozo.', 'Facoltativo: aziona questo interruttore per liberare il drago, poi vinci la battaglia.'),
'de':('Gib Lolas Antwort der Taube in Maranda und kehre dann nach Zozo zurück.', 'Optional: Betätige diesen Schalter, um den Drachen freizulassen, und gewinne dann den Kampf.'),
'es':('Entrega la respuesta de Lola a la paloma en Maranda y vuelve a Zozo.', 'Opcional: activa este interruptor para liberar al dragón y gana la batalla.'),
'ko':('마란다에서 로라의 답장을 비둘기에게 전한 뒤 조조로 돌아오세요.', '선택 사항: 이 스위치로 드래곤을 풀어 준 뒤 전투에서 승리하세요.'),
'zht':('在瑪蘭達把蘿拉的回信交給信鴿，再回到佐佐。', '非必要：操作此開關釋放巨龍，再贏得戰鬥。'),
'zhc':('在玛兰达把萝拉的回信交给信鸽，再回到佐佐。', '非必要：操作此开关释放巨龙，再赢得战斗。'),
'ru':('Передайте ответ Лолы голубю в Маранде, затем вернитесь в Зозо.', 'По желанию: нажмите этот переключатель, чтобы выпустить дракона, затем победите в бою.'),
'pt':('Entregue a resposta de Lola ao pombo em Maranda e volte a Zozo.', 'Opcional: acione este interruptor para soltar o dragão e vença a batalha.'),
'th':('ส่งจดหมายตอบกลับของโลลาให้นกพิราบที่มารันดา แล้วกลับไปโซโซ', 'ทำหรือไม่ก็ได้: ใช้สวิตช์นี้เพื่อปล่อยมังกร แล้วชนะการต่อสู้'),
}
if __name__=='__main__':
 assert len(TEXT)==12
 p=ROOT/'data/ff6/mod_text.json';data=json.loads(p.read_text(encoding='utf-8'))
 for index,key in enumerate(TEXT['en']):
  want={lang:values[index]for lang,values in TEXT.items()};assert all(want.values())
  if '--check'in sys.argv:assert data.get(key)==want
  else:assert key not in data or data[key]==want;data[key]=want
 if '--check'not in sys.argv:p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Cyan/Zozo: letter delivery and dragon guidance in all 12 locales.')
