"""Solitary Island instructions in all twelve supported UI languages."""
from pathlib import Path
import json,sys
from author_solitary_guide import CATCH,FEED,REFRESH,RAFT
ROOT=Path(__file__).resolve().parents[1]
WAIT={
'en':(CATCH,'The fastest fish is out of reach. Move closer and face it.'),
'ja':('いちばん速い魚が手の届くところに来るまで待ってください。','いちばん速い魚に手が届きません。近づいて魚の方を向いてください。'),
'fr':('Attendez que le poisson le plus rapide soit à portée.','Le poisson le plus rapide est hors de portée. Approchez-vous et tournez-vous vers lui.'),
'it':('Aspetta che il pesce più veloce sia a portata.','Il pesce più veloce è fuori portata. Avvicinati e voltati verso di lui.'),
'de':('Warte, bis der schnellste Fisch in Reichweite schwimmt.','Der schnellste Fisch ist außer Reichweite. Geh näher heran und wende dich ihm zu.'),
'es':('Espera a que el pez más rápido esté a tu alcance.','El pez más rápido está fuera de alcance. Acércate y ponte de cara a él.'),
'ko':('가장 빠른 물고기가 손이 닿는 곳으로 올 때까지 기다리세요.','가장 빠른 물고기가 손이 닿지 않는 곳에 있습니다. 가까이 다가가 물고기를 바라보세요.'),
'zht':('等最快的魚游進可捕捉的範圍。','最快的魚還在捕捉範圍外。靠近並面向牠。'),
'zhc':('等最快的鱼游进可捕捉的范围。','最快的鱼还在捕捉范围外。靠近并面向它。'),
'ru':('Подождите, пока самая быстрая рыба подплывёт ближе.','Самая быстрая рыба вне досягаемости. Подойдите ближе и повернитесь к ней.'),
'pt':('Espere até o peixe mais rápido ficar ao alcance.','O peixe mais rápido está fora de alcance. Aproxime-se e vire-se para ele.'),
'th':('รอให้ปลาที่ว่ายเร็วที่สุดเข้ามาในระยะจับ','ปลาที่ว่ายเร็วที่สุดอยู่นอกระยะจับ ขยับเข้าไปใกล้แล้วหันหน้าเข้าหาปลา'),
}
TEXT={
'en':('Catch this fish, then return to Cid.','Give Cid every fish you are carrying.','Talk to Cid to refresh the fish.','Board the raft.'),
'ja':('この魚を捕まえてシドのところへ戻ってください。','持っている魚をすべてシドに渡してください。','シドと話して出現する魚を変えてください。','いかだに乗ってください。'),
'fr':('Attrapez ce poisson, puis retournez voir Cid.','Donnez à Cid tous les poissons que vous transportez.','Parlez à Cid pour renouveler les poissons.','Montez sur le radeau.'),
'it':('Cattura questo pesce, poi torna da Cid.','Dai a Cid tutti i pesci che porti con te.','Parla con Cid per far comparire altri pesci.','Sali sulla zattera.'),
'de':('Fange diesen Fisch und kehre zu Cid zurück.','Gib Cid alle Fische, die du bei dir hast.','Sprich mit Cid, damit neue Fische erscheinen.','Steige auf das Floß.'),
'es':('Atrapa este pez y vuelve con Cid.','Dale a Cid todos los peces que llevas.','Habla con Cid para renovar los peces.','Sube a la balsa.'),
'ko':('이 물고기를 잡은 뒤 시드에게 돌아가세요.','가지고 있는 물고기를 모두 시드에게 주세요.','시드와 대화하여 나타나는 물고기를 바꾸세요.','뗏목에 타세요.'),
'zht':('抓住這條魚，然後回到西德身邊。','將身上所有的魚交給西德。','與西德交談以更換出現的魚。','搭上木筏。'),
'zhc':('抓住这条鱼，然后回到西德身边。','将身上所有的鱼交给西德。','与西德交谈以更换出现的鱼。','搭上木筏。'),
'ru':('Поймайте эту рыбу и вернитесь к Сиду.','Отдайте Сиду всю рыбу, которую несёте.','Поговорите с Сидом, чтобы появилась другая рыба.','Садитесь на плот.'),
'pt':('Pegue este peixe e volte para Cid.','Dê a Cid todos os peixes que você carrega.','Fale com Cid para renovar os peixes.','Embarque na jangada.'),
'th':('จับปลาตัวนี้แล้วกลับไปหาซิด','มอบปลาทั้งหมดที่ถืออยู่ให้ซิด','คุยกับซิดเพื่อเปลี่ยนปลาที่ปรากฏ','ขึ้นแพ'),
}
if __name__=='__main__':
 assert len(TEXT)==len(WAIT)==12 and TEXT['en'][1:]==(FEED,REFRESH,RAFT)
 p=ROOT/'data/ff6/mod_text.json';data=json.loads(p.read_text(encoding='utf-8'))
 for i,key in enumerate(TEXT['en']):
  want={lang:values[i]for lang,values in TEXT.items()};assert all(want.values())
  if '--check'in sys.argv:assert data.get(key)==want
  else:assert key not in data or data[key]==want;data.setdefault(key,want)
 for i,key in enumerate(WAIT['en']):
  want={lang:values[i]for lang,values in WAIT.items()};assert all(want.values())
  if '--check'in sys.argv:assert data.get(key)==want
  else:assert key not in data or data[key]==want;data.setdefault(key,want)
 if '--check'not in sys.argv:p.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Solitary: fishing, waiting, feeding and raft instructions in all 12 languages.')
