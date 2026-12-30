"""Original FFIII instructions and exact official terms in all twelve languages."""
from pathlib import Path
import hashlib,json,re,sys
from modtext_opera_guide import LOCALES
ROOT=Path(__file__).resolve().parents[1];P=ROOT/'data/common/mod_text.json'
ROWS={
'Collect the item.':('Collect the item.','アイテムを拾ってください。',"Ramassez l’objet.",'Raccogli l’oggetto.','Sammle den Gegenstand ein.','Recoge el objeto.','아이템을 획득하세요.','拾取物品。','拾取物品。','Подберите предмет.','Pegue o item.','เก็บไอเทม'),
'Cast {0} only on members who do not yet have its effect.':('Cast {0} only on members who do not yet have its effect.','まだ効果を受けていない仲間だけに{0}を唱えてください。',"Lancez {0} uniquement sur les membres qui n’en ont pas encore l’effet.",'Lancia {0} solo sui membri che non ne hanno ancora l’effetto.','Wirke {0} nur auf Mitglieder, die den Effekt noch nicht haben.','Lanza {0} solo sobre quienes aún no tienen su efecto.','아직 효과가 없는 파티원에게만 {0}을 시전하세요.','只對尚未受到效果的隊員施放{0}。','只对尚未受到效果的队员施放{0}。','Примените {0} только к тем, на кого эффект ещё не действует.','Lance {0} apenas nos membros que ainda não têm o efeito.','ร่าย {0} เฉพาะสมาชิกที่ยังไม่ได้รับผล'),
'Cast {0} only on members who still have its effect.':('Cast {0} only on members who still have its effect.','まだ効果を受けている仲間だけに{0}を唱えてください。',"Lancez {0} uniquement sur les membres qui en ont encore l’effet.",'Lancia {0} solo sui membri che ne hanno ancora l’effetto.','Wirke {0} nur auf Mitglieder, die den Effekt noch haben.','Lanza {0} solo sobre quienes aún tienen su efecto.','아직 효과가 남아 있는 파티원에게만 {0}을 시전하세요.','只對仍受到效果的隊員施放{0}。','只对仍受到效果的队员施放{0}。','Примените {0} только к тем, на кого эффект ещё действует.','Lance {0} apenas nos membros que ainda têm o efeito.','ร่าย {0} เฉพาะสมาชิกที่ยังมีผลอยู่'),
'Use {0} to heal the patient.':('Use {0} to heal the patient.','{0}を使って病人を治してください。','Utilisez {0} pour soigner le malade.','Usa {0} per curare il malato.','Benutze {0}, um den Kranken zu heilen.','Usa {0} para curar al enfermo.','{0}을 사용해 환자를 치료하세요.','使用{0}治療病人。','使用{0}治疗病人。','Используйте {0}, чтобы вылечить больного.','Use {0} para curar o doente.','ใช้ {0} เพื่อรักษาผู้ป่วย'),
'Speak to the soldier.':('Speak to the soldier.','兵士に話しかけてください。','Parlez au soldat.','Parla con il soldato.','Sprich mit dem Soldaten.','Habla con el soldado.','병사에게 말을 거세요.','與士兵交談。','与士兵交谈。','Поговорите с солдатом.','Fale com o soldado.','พูดคุยกับทหาร'),
'Speak to the dwarf.':('Speak to the dwarf.','ドワーフに話しかけてください。','Parlez au nain.','Parla con il nano.','Sprich mit dem Zwerg.','Habla con el enano.','드워프에게 말을 거세요.','與矮人交談。','与矮人交谈。','Поговорите с гномом.','Fale com o anão.','พูดคุยกับคนแคระ'),
'Use {0} at the altar.':('Use {0} at the altar.','祭壇で{0}を使ってください。',"Utilisez {0} sur l'autel.",'Usa {0} all’altare.','Benutze {0} am Altar.','Usa {0} en el altar.','제단에서 {0}을 사용하세요.','在祭壇使用{0}。','在祭坛使用{0}。','Используйте {0} у алтаря.','Use {0} no altar.','ใช้ {0} ที่แท่นบูชา'),
'Go to the waterway.':('Go to the waterway.','水路へ進んでください。',"Allez au passage d'eau.",'Raggiungi il passaggio acquatico.','Gehe zum Wasserweg.','Ve al paso de agua.','수로로 이동하세요.','前往水道。','前往水道。','Идите к водному проходу.','Vá até a passagem de água.','ไปที่ทางน้ำ'),
'Approach the magic circle and wait for the scene to finish.':('Approach the magic circle and wait for the scene to finish.','魔法陣に近づき、イベントが終わるまで待ってください。','Approchez du cercle magique et attendez la fin de la scène.','Avvicinati al cerchio magico e aspetta la fine della scena.','Gehe zum magischen Kreis und warte, bis die Szene endet.','Acércate al círculo mágico y espera a que termine la escena.','마법진에 다가간 뒤 장면이 끝날 때까지 기다리세요.','靠近魔法陣並等待事件結束。','靠近魔法阵并等待事件结束。','Подойдите к магическому кругу и дождитесь конца сцены.','Aproxime-se do círculo mágico e espere a cena terminar.','เข้าใกล้วงเวทแล้วรอจนฉากจบ'),
'Cast {0} on every party member.':('Cast {0} on every party member.','仲間全員に{0}を唱えてください。','Lancez {0} sur chaque membre du groupe.','Lancia {0} su tutti i membri del gruppo.','Wirke {0} auf jedes Gruppenmitglied.','Lanza {0} sobre todos los miembros del grupo.','파티원 모두에게 {0}을 시전하세요.','對所有隊員施放{0}。','对所有队员施放{0}。','Примените {0} ко всем членам отряда.','Lance {0} em todos os membros do grupo.','ร่าย {0} ให้สมาชิกทุกคนในกลุ่ม'),
'Cast {0} on every party member again to return to normal.':('Cast {0} on every party member again to return to normal.','仲間全員にもう一度{0}を唱えて元に戻してください。','Lancez de nouveau {0} sur chaque membre pour retrouver sa forme normale.','Lancia di nuovo {0} su tutti per tornare normali.','Wirke erneut {0} auf jedes Gruppenmitglied, um alle zurückzuverwandeln.','Vuelve a lanzar {0} sobre todos para recuperar la forma normal.','파티원 모두에게 {0}을 다시 시전해 원래 모습으로 돌아오세요.','再次對所有隊員施放{0}以恢復原形。','再次对所有队员施放{0}以恢复原形。','Снова примените {0} ко всем членам отряда, чтобы вернуть обычный облик.','Lance {0} novamente em todos para voltar ao normal.','ร่าย {0} ให้สมาชิกทุกคนอีกครั้งเพื่อกลับร่างปกติ'),
'Examine the small opening.':('Examine the small opening.','小さな穴を調べてください。','Examinez la petite ouverture.','Esamina la piccola apertura.','Untersuche die kleine Öffnung.','Examina la pequeña abertura.','작은 구멍을 조사하세요.','調查小洞。','调查小洞。','Осмотрите маленькое отверстие.','Examine a pequena abertura.','สำรวจช่องเล็ก'),
'Examine the waterway.':('Examine the waterway.','水路を調べてください。',"Examinez le passage d'eau.",'Esamina il passaggio acquatico.','Untersuche den Wasserweg.','Examina el paso de agua.','수로를 조사하세요.','調查水道。','调查水道。','Осмотрите водный проход.','Examine a passagem de água.','สำรวจทางน้ำ'),
'Follow the passage and listen to the voice.':('Follow the passage and listen to the voice.','通路を進み、声を聞いてください。','Suivez le passage et écoutez la voix.','Segui il passaggio e ascolta la voce.','Folge dem Gang und höre auf die Stimme.','Sigue el pasaje y escucha la voz.','통로를 따라가 목소리를 들으세요.','沿通道前進並聽取聲音。','沿通道前进并听取声音。','Идите по проходу и выслушайте голос.','Siga a passagem e ouça a voz.','เดินตามทางแล้วฟังเสียง'),
'Examine the mechanism and wait for the escape.':('Examine the mechanism and wait for the escape.','装置を調べ、脱出が終わるまで待ってください。',"Examinez le mécanisme et attendez la fin de l'évasion.",'Esamina il meccanismo e aspetta la fine della fuga.','Untersuche den Mechanismus und warte auf die Flucht.','Examina el mecanismo y espera a que termine la huida.','장치를 조사한 뒤 탈출이 끝날 때까지 기다리세요.','調查機關並等待逃脫完成。','调查机关并等待逃脱完成。','Осмотрите механизм и дождитесь завершения побега.','Examine o mecanismo e espere a fuga terminar.','สำรวจกลไกแล้วรอจนหลบหนีเสร็จสิ้น'),
"Party form is unavailable.":("Party form is unavailable.",'現在の仲間の姿を確認できません。',"La forme actuelle du groupe est indisponible.",'La forma attuale del gruppo non è disponibile.','Die aktuelle Gestalt der Gruppe ist nicht verfügbar.','La forma actual del grupo no está disponible.','현재 파티의 모습을 확인할 수 없습니다.','目前無法確認隊伍的形態。','目前无法确认队伍的形态。','Текущий облик отряда недоступен.','A forma atual do grupo está indisponível.','ไม่สามารถตรวจสอบร่างปัจจุบันของกลุ่มได้'),
}
TERMS={'FF3 spell Mini':'MSG_MAGIC_NAME_06','FF3 spell Toad':'MSG_MAGIC_NAME_05',
 'FF3 item Nepto Eye':'MSG_KEY_NAME_02','FF3 item Eureka Key':'MSG_KEY_NAME_06','FF3 item Syrcus Key':'MSG_KEY_NAME_07',
 'FF3 item Antidote':'MSG_ITEM_NAME_03','FF3 item Horn of Ice':'MSG_KEY_NAME_03'}
def main():
 sys.path.insert(0,str(ROOT.parent/'tools'));import dump_map_objects as archive
 bundles=list(Path(archive.aa_path('ff3')).glob('message_assets_*.bundle'));assert len(bundles)==1
 _,assets=archive.load_texts(str(bundles[0]));rows={key:dict(zip(LOCALES,values)) for key,values in ROWS.items()}
 assert all(len(values)==12 and values[0]==key and all(values) for key,values in ROWS.items())
 for key,message in TERMS.items():
  rows[key]={}
  for locale in LOCALES:
   texts=assets['system_'+locale];assert len(texts)==1
   terms=dict(line.rstrip('\r\n').split('\t',1) for line in texts[0].splitlines() if '\t' in line)
   rows[key][locale]=re.sub(r'<[^>]*>','',terms[message]).strip();assert rows[key][locale] and '<' not in rows[key][locale]
 original=P.read_text(encoding='utf-8');catalog=json.loads(original)
 additions={key:value for key,value in rows.items() if key not in catalog}
 if '--check' in sys.argv:assert not additions,'Missing FFIII puzzle translations'
 if additions:
  insertion=json.dumps(additions,ensure_ascii=False,indent=2)[2:-2]
  P.write_text(original[:original.rfind('}')].rstrip()+',\n'+insertion+'\n}\n',encoding='utf-8');catalog.update(additions)
 for key,value in rows.items():assert catalog[key]==value,('FFIII puzzle translation differs',key)
 (ROOT/'build_check/ff3_puzzle_locales.json').write_text(json.dumps(dict(instructions=len(ROWS),terms=TERMS,locales=LOCALES,
  bundle=bundles[0].name,bundle_sha256=hashlib.sha256(bundles[0].read_bytes()).hexdigest()),indent=2)+'\n',encoding='utf-8')
 print('FFIII puzzles:',len(ROWS),'instructions and',len(TERMS),'exact official terms in twelve languages;',len(additions),'added')
if __name__=='__main__':main()
