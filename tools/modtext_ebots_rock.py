"""Coral guide instructions in all twelve game-supported languages."""
from pathlib import Path
import json,sys
from author_ebots_rock_guide import PARTY,WARP
ROOT=Path(__file__).resolve().parents[1]
ROWS={
 PARTY:dict(en=PARTY,ja='宝箱にサンゴを渡す前にストラゴスを現在のパーティに入れてください。',fr='Placez Strago dans l’équipe active avant de nourrir le coffre.',it='Metti Strago nel gruppo attivo prima di nutrire il forziere.',de='Nimm Strago in die aktive Gruppe auf, bevor du die Truhe fütterst.',es='Incluye a Strago en el grupo activo antes de alimentar al cofre.',ko='상자에 산호를 주기 전에 스트라고스를 현재 파티에 넣으세요.',zht='餵食寶箱前，請將斯特拉格斯加入目前隊伍。',zhc='喂食宝箱前，请将斯特拉格斯加入当前队伍。',ru='Добавьте Страго в активный отряд, прежде чем кормить сундук.',pt='Coloque Strago no grupo ativo antes de alimentar o baú.',th='ให้สตราโกอยู่ในปาร์ตี้ที่ใช้งานก่อนป้อนปะการังให้หีบ'),
 WARP:dict(en=WARP,ja='転送床で別の部屋へ移動してください。',fr='Utilisez le téléporteur pour essayer une autre salle.',it='Usa il teletrasporto per provare un’altra stanza.',de='Nutze den Teleporter, um einen anderen Raum zu erreichen.',es='Usa el teletransporte para probar otra sala.',ko='워프로 다른 방에 가 보세요.',zht='使用傳送點前往另一個房間。',zhc='使用传送点前往另一个房间。',ru='Воспользуйтесь телепортом, чтобы попасть в другую комнату.',pt='Use o teletransporte para tentar outra sala.',th='ใช้จุดวาร์ปเพื่อลองไปห้องอื่น')}
ROWS['Random warp required']=dict(en='Random warp required',ja='ランダム転送が必要',fr='Téléportation aléatoire requise',it='Teletrasporto casuale richiesto',de='Zufallsteleport erforderlich',es='Requiere teletransporte aleatorio',ko='무작위 워프 필요',zht='需要隨機傳送',zhc='需要随机传送',ru='Нужен случайный телепорт',pt='Teletransporte aleatório necessário',th='ต้องใช้จุดวาร์ปสุ่ม')
if __name__=='__main__':
 p=ROOT/'data/common/mod_text.json';d=json.loads(p.read_text(encoding='utf-8'));langs=set(d['Exit to {0}']);assert len(langs)==12
 for key,row in ROWS.items():
  assert set(row)==langs and all(row.values())
  if'--check'in sys.argv:assert d.get(key)==row,key
  else:assert key not in d or d[key]==row,key;d[key]=row
 if'--check'not in sys.argv:p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
 print('Ebot: two navigation instructions and random-route label/all12 languages.')
