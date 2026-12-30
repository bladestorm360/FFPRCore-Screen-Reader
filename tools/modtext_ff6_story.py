"""Add FF6 story guidance text to the shared twelve-language catalog.

Translations are keyed by the original English strings in puzzles.json. Running
this module updates only those keys and preserves every other catalog entry.
"""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LANGS = ("en", "ja", "fr", "it", "de", "es", "ko", "zht", "zhc", "ru", "pt", "th")

# Each tuple follows LANGS. Keep the English source text exactly as authored.
ROWS = {
"Defeat {0} to finish the defense.": ("Defeat {0} to finish the defense.","{0}を倒して防衛を完了してください。","Vainquez {0} pour terminer la défense.","Sconfiggi {0} per completare la difesa.","Besiege {0}, um die Verteidigung abzuschließen.","Derrota a {0} para completar la defensa.","{0}을(를) 쓰러뜨려 방어를 마치세요.","擊敗 {0} 以完成防衛。","击败 {0} 以完成防卫。","Победите {0}, чтобы завершить оборону.","Derrote {0} para concluir a defesa.","กำจัด {0} เพื่อป้องกันให้สำเร็จ"),
"Defeat {0}. Contact starts the encounter.": ("Defeat {0}. Contact starts the encounter.","{0}を倒してください。接触すると戦闘が始まります。","Vainquez {0}. Le contact déclenche le combat.","Sconfiggi {0}. Il contatto avvia lo scontro.","Besiege {0}. Bei Berührung beginnt der Kampf.","Derrota a {0}. El contacto inicia el combate.","{0}을(를) 쓰러뜨리세요. 접촉하면 전투가 시작됩니다.","擊敗{0}。接觸即開始戰鬥。","击败{0}。接触即开始战斗。","Победите {0}. При контакте начнётся бой.","Derrote {0}. O contato inicia a batalha.","เอาชนะ {0} เมื่อสัมผัสจะเริ่มการต่อสู้"),
"Enter the stage through {0}. Follow the spoken lyric choices and native performance prompts.": ("Enter the stage through {0}. Follow the spoken lyric choices and native performance prompts.","{0}から舞台に入り、読み上げられる歌詞の選択肢とゲーム本来の演出指示に従ってください。","Entrez sur scène par {0}. Suivez les choix de paroles annoncés et les indications du jeu.","Entra sul palco da {0}. Segui le scelte dei versi lette e le indicazioni di gioco.","Betritt die Bühne durch {0}. Folge den angesagten Textoptionen und den Spielhinweisen.","Entra al escenario por {0}. Sigue las opciones de letra leídas y las indicaciones del juego.","{0}을(를) 통해 무대에 들어가세요. 읽어 주는 가사 선택지와 게임의 공연 안내를 따르세요.","從 {0} 進入舞台。依照語音讀出的歌詞選項和遊戲原有的演出提示操作。","从 {0} 进入舞台。按照语音读出的歌词选项和游戏原有的演出提示操作。","Выйдите на сцену через {0}. Следуйте озвучиваемым вариантам текста песни и подсказкам игры.","Entre no palco por {0}. Siga as opções de letra faladas e as instruções nativas da apresentação.","เข้าสู่เวทีผ่าน {0} ทำตามตัวเลือกเนื้อเพลงที่อ่านให้ฟังและคำแนะนำการแสดงของเกม"),
"Follow the spoken lyric choices and native performance prompts. Use the movement prompts on stage; the game controls the performance timer.": ("Follow the spoken lyric choices and native performance prompts. Use the movement prompts on stage; the game controls the performance timer.","読み上げられる歌詞の選択肢とゲーム本来の演出指示に従ってください。舞台では移動指示を使います。演出のタイマーはゲームが管理します。","Suivez les choix de paroles annoncés et les indications du jeu. Sur scène, suivez les indications de déplacement ; le jeu gère le chronomètre.","Segui le scelte dei versi lette e le indicazioni di gioco. Sul palco usa le indicazioni di movimento; il gioco gestisce il timer.","Folge den angesagten Textoptionen und Spielhinweisen. Nutze auf der Bühne die Bewegungshinweise; das Spiel steuert den Timer.","Sigue las opciones de letra leídas y las indicaciones del juego. Usa las indicaciones de movimiento en el escenario; el juego controla el cronómetro.","읽어 주는 가사 선택지와 게임의 공연 안내를 따르세요. 무대에서는 이동 안내를 사용하세요. 공연 타이머는 게임이 관리합니다.","依照語音讀出的歌詞選項和遊戲原有的演出提示操作。在舞台上使用移動提示；演出計時由遊戲控制。","按照语音读出的歌词选项和游戏原有的演出提示操作。在舞台上使用移动提示；演出计时由游戏控制。","Следуйте озвучиваемым вариантам текста песни и подсказкам игры. На сцене используйте подсказки движения; таймером управляет игра.","Siga as opções de letra faladas e as instruções nativas. Use as indicações de movimento no palco; o jogo controla o cronômetro.","ทำตามตัวเลือกเนื้อเพลงที่อ่านให้ฟังและคำแนะนำการแสดงของเกม ใช้คำแนะนำการเคลื่อนที่บนเวที โดยเกมจะควบคุมเวลาแสดง"),
"Kefka’s Tower uses three parties. Hold the outer switches to open the central route, move clear before dropping weights, then place all three parties on the final switches.": ("Kefka’s Tower uses three parties. Hold the outer switches to open the central route, move clear before dropping weights, then place all three parties on the final switches.","ケフカの塔では3つのパーティを使います。外側のスイッチを押し続けて中央への道を開き、おもりを落とす前に離れてから、最後のスイッチに3パーティすべてを配置してください。","La tour de Kefka nécessite trois équipes. Maintenez les interrupteurs extérieurs pour ouvrir la voie centrale, éloignez-vous avant de lâcher les poids, puis placez les trois équipes sur les interrupteurs finaux.","La torre di Kefka richiede tre gruppi. Tieni premuti gli interruttori esterni per aprire il percorso centrale, allontanati prima di far cadere i pesi, poi metti tutti e tre i gruppi sugli interruttori finali.","Kefkas Turm erfordert drei Gruppen. Halte die äußeren Schalter gedrückt, um den Mittelweg zu öffnen. Gehe vor dem Fallenlassen der Gewichte aus dem Weg und stelle dann alle drei Gruppen auf die letzten Schalter.","La torre de Kefka requiere tres grupos. Mantén pulsados los interruptores exteriores para abrir la ruta central, aléjate antes de soltar los pesos y coloca luego los tres grupos en los interruptores finales.","케프카의 탑에서는 세 파티를 사용합니다. 바깥 스위치를 계속 눌러 중앙 경로를 열고, 추를 떨어뜨리기 전에 비킨 다음 세 파티 모두를 마지막 스위치에 배치하세요.","凱夫卡之塔需要三支隊伍。持續按住外側開關以打開中央路線；落下重物前先移開，然後讓三支隊伍都站上最後的開關。","凯夫卡之塔需要三支队伍。持续按住外侧开关以打开中央路线；落下重物前先移开，然后让三支队伍都站上最后的开关。","В башне Кефки нужны три отряда. Удерживайте внешние переключатели, чтобы открыть центральный путь, отойдите перед сбросом грузов, затем поставьте все три отряда на последние переключатели.","A Torre de Kefka usa três grupos. Mantenha os interruptores externos pressionados para abrir a rota central, afaste-se antes de soltar os pesos e coloque os três grupos nos interruptores finais.","หอคอยเคฟกาต้องใช้สามปาร์ตี้ กดสวิตช์ด้านนอกค้างไว้เพื่อเปิดทางตรงกลาง ถอยให้พ้นก่อนปล่อยตุ้มน้ำหนัก แล้ววางทั้งสามปาร์ตี้บนสวิตช์สุดท้าย"),
"Continue through the opened passage.": ("Continue through the opened passage.","開いた通路を進んでください。","Continuez par le passage ouvert.","Prosegui attraverso il passaggio aperto.","Gehe durch den geöffneten Durchgang weiter.","Continúa por el pasaje abierto.","열린 통로로 계속 이동하세요.","沿打開的通道前進。","沿打开的通道前进。","Продолжайте путь через открывшийся проход.","Siga pela passagem aberta.","ไปต่อผ่านทางที่เปิดแล้ว"),
"Opera guidance follows the current performance and sabotage phase. The timer continues normally.": ("Opera guidance follows the current performance and sabotage phase. The timer continues normally.","オペラの案内は現在の公演および妨害工作の段階に応じます。タイマーは通常どおり進みます。","Les indications de l’opéra suivent la phase actuelle du spectacle ou du sabotage. Le chronomètre continue normalement.","Le indicazioni dell’opera seguono la fase attuale dello spettacolo o del sabotaggio. Il timer continua normalmente.","Die Opernhinweise richten sich nach der aktuellen Aufführungs- und Sabotagephase. Der Timer läuft normal weiter.","Las indicaciones de la ópera siguen la fase actual de la actuación y el sabotaje. El cronómetro sigue avanzando con normalidad.","오페라 안내는 현재 공연 및 방해 공작 단계에 맞춰집니다. 타이머는 정상적으로 계속 진행됩니다.","歌劇指引會依照目前的演出與破壞階段提供。計時器會照常運作。","歌剧指引会根据当前的演出与破坏阶段提供。计时器会照常运行。","Подсказки для оперы учитывают текущий этап представления и саботажа. Таймер работает как обычно.","As orientações da ópera acompanham a fase atual da apresentação e da sabotagem. O cronômetro continua normalmente.","คำแนะนำโอเปร่าจะอิงตามช่วงการแสดงและการก่อวินาศกรรมปัจจุบัน ตัวจับเวลายังคงทำงานตามปกติ"),
"Operate {0} to drain the water and cool the lava.": ("Operate {0} to drain the water and cool the lava.","{0}を操作して水を抜き、溶岩を冷やしてください。","Actionnez {0} pour évacuer l’eau et refroidir la lave.","Aziona {0} per drenare l’acqua e raffreddare la lava.","Betätige {0}, um das Wasser abzulassen und die Lava abzukühlen.","Acciona {0} para drenar el agua y enfriar la lava.","{0}을(를) 조작해 물을 빼고 용암을 식히세요.","操作 {0} 以排出水並冷卻熔岩。","操作 {0} 以排出水并冷却熔岩。","Используйте {0}, чтобы слить воду и остудить лаву.","Acione {0} para escoar a água e resfriar a lava.","ใช้งาน {0} เพื่อระบายน้ำและทำให้ลาวาเย็นลง"),
"Operate {0}.": ("Operate {0}.","{0}を操作してください。","Actionnez {0}.","Aziona {0}.","Betätige {0}.","Activa {0}.","{0}을(를) 조작하세요.","操作{0}。","操作{0}。","Используйте {0}.","Acione {0}.","ใช้งาน{0}"),
"Phoenix Cave uses two parties. Keep a party on pressure switches while the other advances. The guide follows current switch and rock state.": ("Phoenix Cave uses two parties. Keep a party on pressure switches while the other advances. The guide follows current switch and rock state.","フェニックスの洞窟では2つのパーティを使います。一方が進む間、もう一方は感圧スイッチに乗り続けてください。案内は現在のスイッチと岩の状態に従います。","La grotte du Phénix nécessite deux équipes. Gardez-en une sur les dalles de pression pendant que l’autre avance. Les indications tiennent compte de l’état actuel des interrupteurs et des rochers.","La Caverna della Fenice richiede due gruppi. Tieni un gruppo sugli interruttori a pressione mentre l’altro avanza. Le indicazioni considerano lo stato attuale di interruttori e rocce.","Die Phönixhöhle erfordert zwei Gruppen. Lass eine Gruppe auf den Druckschaltern, während die andere vorrückt. Die Hinweise berücksichtigen den aktuellen Schalter- und Felszustand.","La Cueva Fénix requiere dos grupos. Mantén uno sobre los interruptores de presión mientras el otro avanza. Las indicaciones tienen en cuenta el estado actual de interruptores y rocas.","피닉스 동굴에서는 두 파티를 사용합니다. 한 파티가 전진하는 동안 다른 파티는 압력 스위치에 계속 서 있게 하세요. 안내는 현재 스위치와 바위 상태를 따릅니다.","鳳凰洞窟需要兩支隊伍。一支前進時，讓另一支留在壓力開關上。指引會依照目前的開關與岩石狀態提供。","凤凰洞窟需要两支队伍。一支前进时，让另一支留在压力开关上。指引会根据当前的开关与岩石状态提供。","В пещере Феникса нужны два отряда. Оставьте один на нажимных переключателях, пока другой продвигается. Подсказки учитывают текущее состояние переключателей и камней.","A Caverna da Fênix usa dois grupos. Mantenha um nos interruptores de pressão enquanto o outro avança. As orientações acompanham o estado atual dos interruptores e das pedras.","ถ้ำฟีนิกซ์ต้องใช้สองปาร์ตี้ ให้ปาร์ตี้หนึ่งยืนบนสวิตช์แรงกดขณะที่อีกปาร์ตี้เดินหน้า คำแนะนำจะอิงตามสถานะสวิตช์และก้อนหินปัจจุบัน"),
"Protect Terra. Reach an approaching enemy or the commander. You can change between three parties.": ("Protect Terra. Reach an approaching enemy or the commander. You can change between three parties.","ティナを守ってください。接近する敵または指揮官のもとへ向かってください。3つのパーティを切り替えられます。","Protégez Terra. Rejoignez un ennemi qui approche ou le commandant. Vous pouvez changer parmi trois équipes.","Proteggi Terra. Raggiungi un nemico in avvicinamento o il comandante. Puoi passare da un gruppo all’altro tra i tre.","Beschütze Terra. Erreiche einen herannahenden Gegner oder den Kommandanten. Du kannst zwischen drei Gruppen wechseln.","Protege a Terra. Llega hasta un enemigo que se acerca o hasta el comandante. Puedes cambiar entre tres grupos.","티나를 보호하세요. 다가오는 적이나 지휘관에게 도달하세요. 세 파티를 전환할 수 있습니다.","保護蒂娜。前往接近中的敵人或指揮官。你可以在三支隊伍之間切換。","保护蒂娜。前往正在接近的敌人或指挥官。你可以在三支队伍之间切换。","Защитите Терру. Доберитесь до приближающегося врага или командира. Можно переключаться между тремя отрядами.","Proteja Terra. Alcance um inimigo que se aproxima ou o comandante. Você pode alternar entre três grupos.","ปกป้องเทอร์รา ไปให้ถึงศัตรูที่กำลังเข้ามาหรือผู้บัญชาการ คุณสลับระหว่างสามปาร์ตี้ได้"),
"Pull {0}, the far-right lever. The other three levers are traps.": ("Pull {0}, the far-right lever. The other three levers are traps.","一番右のレバーである{0}を引いてください。他の3本は罠です。","Tirez sur {0}, le levier tout à droite. Les trois autres sont des pièges.","Tira {0}, la leva più a destra. Le altre tre leve sono trappole.","Ziehe {0}, den Hebel ganz rechts. Die anderen drei Hebel sind Fallen.","Tira de {0}, la palanca situada más a la derecha. Las otras tres son trampas.","맨 오른쪽 레버인 {0}을(를) 당기세요. 나머지 세 레버는 함정입니다.","拉動最右側的拉桿 {0}。其他三個拉桿都是陷阱。","拉动最右侧的拉杆 {0}。其他三个拉杆都是陷阱。","Потяните за {0}, крайний правый рычаг. Остальные три рычага — ловушки.","Puxe {0}, a alavanca mais à direita. As outras três são armadilhas.","ดึง {0} ซึ่งเป็นคันโยกขวาสุด คันโยกอีกสามอันเป็นกับดัก"),
"Push {0}. First move the party below off its switch; the weight cannot fall onto that party.": ("Push {0}. First move the party below off its switch; the weight cannot fall onto that party.","{0}を押してください。まず下にいるパーティをスイッチから移動させてください。おもりをそのパーティに落とすことはできません。","Poussez {0}. Déplacez d’abord l’équipe en dessous hors de son interrupteur ; le poids ne peut pas tomber sur elle.","Spingi {0}. Prima sposta il gruppo sottostante fuori dall’interruttore: il peso non può cadere su quel gruppo.","Drücke {0}. Bewege zuerst die darunterliegende Gruppe vom Schalter; das Gewicht kann nicht auf diese Gruppe fallen.","Empuja {0}. Primero aparta del interruptor al grupo de abajo; el peso no puede caer sobre ese grupo.","{0}을(를) 미세요. 먼저 아래 파티를 스위치에서 이동시키세요. 추는 그 파티 위로 떨어뜨릴 수 없습니다.","推動 {0}。先讓下方隊伍離開開關；重物不能落在該隊伍身上。","推动 {0}。先让下方队伍离开开关；重物不能落在该队伍身上。","Нажмите на {0}. Сначала уберите нижний отряд с переключателя: груз не может упасть на этот отряд.","Empurre {0}. Primeiro tire o grupo abaixo do interruptor; o peso não pode cair sobre esse grupo.","ผลัก {0} ก่อนอื่นย้ายปาร์ตี้ด้านล่างออกจากสวิตช์ ตุ้มน้ำหนักจะตกใส่ปาร์ตี้นั้นไม่ได้"),
"Reach {0} across the rafters before the timer expires.": ("Reach {0} across the rafters before the timer expires.","制限時間が切れる前に、梁を渡って{0}に到達してください。","Rejoignez {0} en traversant les poutres avant la fin du temps imparti.","Raggiungi {0} attraversando le travi prima che scada il tempo.","Erreiche {0} über die Dachbalken, bevor die Zeit abläuft.","Llega hasta {0} por las vigas antes de que se agote el tiempo.","시간이 끝나기 전에 들보를 건너 {0}에 도달하세요.","在計時結束前，穿越屋樑抵達 {0}。","在计时结束前，穿过屋梁抵达 {0}。","Доберитесь до {0} по балкам до истечения времени.","Alcance {0} pelas vigas antes que o tempo acabe.","ไปให้ถึง {0} โดยข้ามคานก่อนหมดเวลา"),
"Reach {0} and defeat the boss to open this route.": ("Reach {0} and defeat the boss to open this route.","{0}に到達し、ボスを倒してこの道を開いてください。","Rejoignez {0} et battez le boss pour ouvrir cette route.","Raggiungi {0} e sconfiggi il boss per aprire questo percorso.","Erreiche {0} und besiege den Boss, um diesen Weg zu öffnen.","Llega hasta {0} y derrota al jefe para abrir esta ruta.","{0}에 도달해 보스를 쓰러뜨리면 이 경로가 열립니다.","抵達 {0} 並擊敗頭目以開啟此路線。","抵达 {0} 并击败头目以开启此路线。","Доберитесь до {0} и победите босса, чтобы открыть этот путь.","Alcance {0} e derrote o chefe para abrir esta rota.","ไปให้ถึง {0} และกำจัดบอสเพื่อเปิดเส้นทางนี้"),
"Reach {0} to reunite the parties and advance the Phoenix Cave story.": ("Reach {0} to reunite the parties and advance the Phoenix Cave story.","{0}に到達してパーティを合流させ、フェニックスの洞窟の物語を進めてください。","Rejoignez {0} pour réunir les équipes et faire avancer l’histoire de la grotte du Phénix.","Raggiungi {0} per riunire i gruppi e proseguire la storia della Caverna della Fenice.","Erreiche {0}, um die Gruppen zusammenzuführen und die Geschichte der Phönixhöhle fortzusetzen.","Llega hasta {0} para reunir a los grupos y avanzar en la historia de la Cueva Fénix.","{0}에 도달해 파티를 합류시키고 피닉스 동굴 이야기를 진행하세요.","抵達 {0}，讓隊伍會合並推進鳳凰洞窟的劇情。","抵达 {0}，让队伍会合并推进凤凰洞窟的剧情。","Доберитесь до {0}, чтобы объединить отряды и продолжить историю пещеры Феникса.","Alcance {0} para reunir os grupos e avançar na história da Caverna da Fênix.","ไปให้ถึง {0} เพื่อรวมปาร์ตี้และดำเนินเรื่องราวถ้ำฟีนิกซ์ต่อ"),
"Read {0} to discover the sabotage.": ("Read {0} to discover the sabotage.","{0}を読んで妨害工作を突き止めてください。","Lisez {0} pour découvrir le sabotage.","Leggi {0} per scoprire il sabotaggio.","Lies {0}, um den Sabotageakt aufzudecken.","Lee {0} para descubrir el sabotaje.","{0}을(를) 읽고 방해 공작을 알아내세요.","閱讀 {0} 以發現破壞行動。","阅读 {0} 以发现破坏行动。","Прочитайте {0}, чтобы раскрыть саботаж.","Leia {0} para descobrir a sabotagem.","อ่าน {0} เพื่อค้นพบการก่อวินาศกรรม"),
"Speak to {0} in the dressing room.": ("Speak to {0} in the dressing room.","楽屋で{0}に話しかけてください。","Parlez à {0} dans la loge.","Parla con {0} nel camerino.","Sprich in der Garderobe mit {0}.","Habla con {0} en el camerino.","대기실에서 {0}에게 말을 거세요.","在化妝間與 {0} 交談。","在化妆间与 {0} 交谈。","Поговорите с {0} в гримёрной.","Fale com {0} no camarim.","คุยกับ {0} ในห้องแต่งตัว"),
"Speak to {0} to prepare or retry the performance.": ("Speak to {0} to prepare or retry the performance.","公演の準備または再挑戦のため、{0}に話しかけてください。","Parlez à {0} pour préparer ou recommencer le spectacle.","Parla con {0} per preparare o riprovare lo spettacolo.","Sprich mit {0}, um die Aufführung vorzubereiten oder zu wiederholen.","Habla con {0} para preparar o repetir la actuación.","공연을 준비하거나 다시 시도하려면 {0}에게 말을 거세요.","與 {0} 交談以準備或重試演出。","与 {0} 交谈以准备或重试演出。","Поговорите с {0}, чтобы подготовить представление или повторить его.","Fale com {0} para preparar ou tentar novamente a apresentação.","คุยกับ {0} เพื่อเตรียมการแสดงหรือลองใหม่"),
"Speak to {0} to prepare the retry.": ("Speak to {0} to prepare the retry.","再挑戦の準備のため、{0}に話しかけてください。","Parlez à {0} pour préparer la reprise.","Parla con {0} per preparare il nuovo tentativo.","Sprich mit {0}, um den erneuten Versuch vorzubereiten.","Habla con {0} para preparar el nuevo intento.","다시 시도할 준비를 하려면 {0}에게 말을 거세요.","與 {0} 交談以準備重試。","与 {0} 交谈以准备重试。","Поговорите с {0}, чтобы подготовиться к повторной попытке.","Fale com {0} para preparar uma nova tentativa.","คุยกับ {0} เพื่อเตรียมลองใหม่"),
"Stand on {0} to move the rocks. Keep one party on the switch while the other crosses.": ("Stand on {0} to move the rocks. Keep one party on the switch while the other crosses.","{0}に乗って岩を動かしてください。もう一方が渡る間、1つのパーティをスイッチに乗せておきます。","Placez-vous sur {0} pour déplacer les rochers. Gardez une équipe sur l’interrupteur pendant que l’autre traverse.","Sali su {0} per spostare le rocce. Tieni un gruppo sull’interruttore mentre l’altro attraversa.","Stelle dich auf {0}, um die Felsen zu bewegen. Lass eine Gruppe auf dem Schalter, während die andere hinübergeht.","Pisa {0} para mover las rocas. Mantén un grupo en el interruptor mientras el otro cruza.","{0}에 서서 바위를 움직이세요. 다른 파티가 건너는 동안 한 파티는 스위치에 계속 서 있어야 합니다.","站上 {0} 以移動岩石。另一支隊伍通過時，讓一支隊伍留在開關上。","站上 {0} 以移动岩石。另一支队伍通过时，让一支队伍留在开关上。","Встаньте на {0}, чтобы сдвинуть камни. Оставьте один отряд на переключателе, пока другой проходит.","Pise em {0} para mover as pedras. Mantenha um grupo no interruptor enquanto o outro atravessa.","ยืนบน {0} เพื่อขยับก้อนหิน ให้ปาร์ตี้หนึ่งอยู่บนสวิตช์ขณะที่อีกปาร์ตี้ข้ามไป"),
"Stand on {0}. Keep this party here and change parties.": ("Stand on {0}. Keep this party here and change parties.","{0}に乗ってください。このパーティはここに残し、パーティを切り替えてください。","Placez-vous sur {0}. Laissez cette équipe ici et changez d’équipe.","Sali su {0}. Lascia qui questo gruppo e cambia gruppo.","Stelle dich auf {0}. Lass diese Gruppe hier und wechsle die Gruppe.","Pisa {0}. Deja a este grupo aquí y cambia de grupo.","{0}에 서세요. 이 파티는 여기에 두고 파티를 전환하세요.","站上 {0}。讓這支隊伍留在此處，然後切換隊伍。","站上 {0}。让这支队伍留在此处，然后切换队伍。","Встаньте на {0}. Оставьте этот отряд здесь и переключитесь на другой.","Pise em {0}. Deixe este grupo aqui e troque de grupo.","ยืนบน {0} ให้ปาร์ตี้นี้อยู่ที่นี่แล้วเปลี่ยนปาร์ตี้"),
"Stay on this switch. Change parties and guide another party to the remaining switch. Leave only after the shared passage opens.": ("Stay on this switch. Change parties and guide another party to the remaining switch. Leave only after the shared passage opens.","このスイッチに乗り続けてください。パーティを切り替え、別のパーティを残りのスイッチへ導いてください。共有通路が開いてから離れてください。","Restez sur cet interrupteur. Changez d’équipe et guidez-en une autre vers l’interrupteur restant. Ne partez qu’une fois le passage commun ouvert.","Resta su questo interruttore. Cambia gruppo e guida un altro gruppo sull’interruttore rimanente. Allontanati solo dopo l’apertura del passaggio comune.","Bleib auf diesem Schalter. Wechsle die Gruppe und führe eine andere zum übrigen Schalter. Gehe erst, wenn der gemeinsame Durchgang offen ist.","Quédate en este interruptor. Cambia de grupo y guía a otro hasta el interruptor restante. Márchate solo cuando se abra el pasaje común.","이 스위치에 계속 서 있으세요. 파티를 바꾸고 다른 파티를 남은 스위치로 안내하세요. 공용 통로가 열린 뒤에만 떠나세요.","留在此開關上。切換隊伍並引導另一支隊伍前往剩下的開關。共用通道開啟後才能離開。","留在此开关上。切换队伍并引导另一支队伍前往剩下的开关。共用通道打开后才能离开。","Оставайтесь на этом переключателе. Смените отряд и приведите другой к оставшемуся переключателю. Уходите только после открытия общего прохода.","Fique neste interruptor. Troque de grupo e leve outro grupo ao interruptor restante. Saia somente depois que a passagem comum abrir.","อยู่บนสวิตช์นี้ เปลี่ยนปาร์ตี้และนำอีกปาร์ตี้ไปยังสวิตช์ที่เหลือ ออกไปได้เมื่อทางเชื่อมเปิดแล้วเท่านั้น"),
"Step on {0} to extend the bridge.": ("Step on {0} to extend the bridge.","{0}に乗って橋を伸ばしてください。","Marchez sur {0} pour déployer le pont.","Sali su {0} per estendere il ponte.","Tritt auf {0}, um die Brücke auszufahren.","Pisa {0} para extender el puente.","{0}을(를) 밟아 다리를 펼치세요.","踩上 {0} 以延伸橋樑。","踩上 {0} 以延伸桥梁。","Наступите на {0}, чтобы выдвинуть мост.","Pise em {0} para estender a ponte.","เหยียบ {0} เพื่อยืดสะพาน"),
"Step on {0} to raise the stepping stones.": ("Step on {0} to raise the stepping stones.","{0}に乗って飛び石を上げてください。","Marchez sur {0} pour faire monter les pierres de passage.","Sali su {0} per sollevare le pietre di passaggio.","Tritt auf {0}, um die Trittsteine anzuheben.","Pisa {0} para elevar las piedras.","{0}을(를) 밟아 디딤돌을 올리세요.","踩上 {0} 以升起踏石。","踩上 {0} 以升起踏石。","Наступите на {0}, чтобы поднять камни-платформы.","Pise em {0} para erguer as pedras de apoio.","เหยียบ {0} เพื่อยกแท่นหินก้าวข้าม"),
"Story guidance is waiting for current game state.": ("Story guidance is waiting for current game state.","現在のゲーム状態を待っています。","Les indications attendent l’état actuel du jeu.","Le indicazioni attendono lo stato attuale del gioco.","Die Storyhinweise warten auf den aktuellen Spielzustand.","La guía espera el estado actual del juego.","현재 게임 상태를 기다리는 중입니다.","劇情指引正在等待目前的遊戲狀態。","剧情指引正在等待当前游戏状态。","Подсказки ожидают текущего состояния игры.","As orientações aguardam o estado atual do jogo.","คำแนะนำเนื้อเรื่องกำลังรอสถานะเกมปัจจุบัน"),
"This story sequence is complete.": ("This story sequence is complete.","このストーリーは完了しました。","Cette séquence de l’histoire est terminée.","Questa sequenza della storia è completata.","Diese Geschichte ist abgeschlossen.","Esta secuencia de la historia ha terminado.","이 이야기 진행은 완료되었습니다.","此段劇情已完成。","此段剧情已完成。","Эта сюжетная последовательность завершена.","Esta sequência da história foi concluída.","เนื้อเรื่องช่วงนี้เสร็จสมบูรณ์แล้ว"),
"Party {0}": ("Party {0}","パーティ {0}","Équipe {0}","Gruppo {0}","Gruppe {0}","Grupo {0}","파티 {0}","隊伍 {0}","队伍 {0}","Отряд {0}","Grupo {0}","ปาร์ตี้ {0}"),
"Party {0}: {1}": ("Party {0}: {1}","パーティ {0}: {1}","Équipe {0} : {1}","Gruppo {0}: {1}","Gruppe {0}: {1}","Grupo {0}: {1}","파티 {0}: {1}","隊伍 {0}：{1}","队伍 {0}：{1}","Отряд {0}: {1}","Grupo {0}: {1}","ปาร์ตี้ {0}: {1}"),
"Another party may need to operate a switch. Change parties.": ("Another party may need to operate a switch. Change parties.","別のパーティがスイッチを操作する必要があるかもしれません。パーティを切り替えてください。","Une autre équipe devra peut-être actionner un interrupteur. Changez d’équipe.","Un altro gruppo potrebbe dover azionare un interruttore. Cambia gruppo.","Möglicherweise muss eine andere Gruppe den Schalter betätigen. Wechsle die Gruppe.","Puede que otro grupo tenga que accionar un interruptor. Cambia de grupo.","다른 파티가 스위치를 조작해야 할 수 있습니다. 파티를 전환하세요.","可能需要另一支隊伍操作開關。請切換隊伍。","可能需要另一支队伍操作开关。请切换队伍。","Возможно, переключатель должен задействовать другой отряд. Смените отряд.","Outro grupo talvez precise acionar um interruptor. Troque de grupo.","อีกปาร์ตี้อาจต้องใช้งานสวิตช์ เปลี่ยนปาร์ตี้"),
"interact to cross": ("interact to cross","操作して渡る","interagir pour traverser","interagisci per attraversare","interagiere, um zu überqueren","interactúa para cruzar","상호작용하여 건너기","互動以通過","互动以通过","взаимодействуйте, чтобы перейти","interaja para atravessar","โต้ตอบเพื่อข้าม"),
}

ROWS.update({
"The door is open. Move off this switch so another party can push the weight.": (
"The door is open. Move off this switch so another party can push the weight.",
"扉が開きました。別のパーティが重りを押せるよう、このスイッチから離れてください。",
"La porte est ouverte. Quittez cet interrupteur pour qu’une autre équipe puisse pousser le poids.",
"La porta è aperta. Scendi dall’interruttore perché un altro gruppo possa spingere il peso.",
"Die Tür ist offen. Verlasse diesen Schalter, damit eine andere Gruppe das Gewicht schieben kann.",
"La puerta está abierta. Sal de este interruptor para que otro grupo pueda empujar el peso.",
"문이 열렸습니다. 다른 파티가 무게추를 밀 수 있도록 이 스위치에서 내려오세요.",
"門已打開。離開此開關，讓另一支隊伍可以推下重物。",
"门已打开。离开此开关，让另一支队伍可以推下重物。",
"Дверь открыта. Сойдите с переключателя, чтобы другой отряд смог столкнуть груз.",
"A porta está aberta. Saia deste interruptor para que outro grupo possa empurrar o peso.",
"ประตูเปิดแล้ว ออกจากสวิตช์นี้เพื่อให้อีกปาร์ตี้ผลักตุ้มน้ำหนักได้"),
"Opera action: confirm now.": (
"Opera action: confirm now.","オペラの操作：今、決定してください。",
"Action de l’opéra : confirmez maintenant.","Azione dell’opera: conferma ora.",
"Opernaktion: Jetzt bestätigen.","Acción de ópera: confirma ahora.","오페라 동작: 지금 확인하세요.",
"歌劇動作：現在按下確認。","歌剧动作：现在按下确认。","Действие в опере: подтвердите сейчас.",
"Ação da ópera: confirme agora.","จังหวะโอเปร่า: กดยืนยันทันที"),
"Stay on this switch. Change parties and guide the other party across the rocks.": (
"Stay on this switch. Change parties and guide the other party across the rocks.",
"このスイッチに乗り続けてください。パーティを切り替え、もう一方のパーティを岩場の向こうへ導いてください。",
"Restez sur cet interrupteur. Changez d’équipe et guidez l’autre équipe à travers les rochers.",
"Resta su questo interruttore. Cambia gruppo e guida l’altro gruppo oltre le rocce.",
"Bleib auf diesem Schalter. Wechsle die Gruppe und führe die andere Gruppe über die Felsen.",
"Quédate en este interruptor. Cambia de grupo y guía al otro grupo por las rocas.",
"이 스위치에 계속 서 있으세요. 파티를 바꾸고 다른 파티를 바위 너머로 안내하세요.",
"留在此開關上。切換隊伍並引導另一支隊伍穿越岩石。",
"留在此开关上。切换队伍并引导另一支队伍穿过岩石。",
"Оставайтесь на этом переключателе. Смените отряд и проведите другой отряд через камни.",
"Fique neste interruptor. Troque de grupo e guie o outro grupo pelas pedras.",
"อยู่บนสวิตช์นี้ เปลี่ยนปาร์ตี้และนำอีกปาร์ตี้ข้ามก้อนหินไป"),
"Speak to {0} to continue.": (
"Speak to {0} to continue.", "先へ進むには{0}に話しかけてください。",
"Parlez à {0} pour continuer.", "Parla con {0} per proseguire.",
"Sprich mit {0}, um fortzufahren.", "Habla con {0} para continuar.",
"계속하려면 {0}에게 말을 거세요.", "與 {0} 交談以繼續。",
"与 {0} 交谈以继续。", "Поговорите с {0}, чтобы продолжить.",
"Fale com {0} para continuar.", "คุยกับ {0} เพื่อดำเนินเรื่องต่อ")
})

ROWS["Stay on this switch. Change parties and continue through the opened passage."] = (
"Stay on this switch. Change parties and continue through the opened passage.",
"このスイッチに乗り続けてください。パーティを切り替え、開いた通路を進んでください。",
"Restez sur cet interrupteur. Changez d’équipe et continuez par le passage ouvert.",
"Resta su questo interruttore. Cambia gruppo e prosegui per il passaggio aperto.",
"Bleib auf diesem Schalter. Wechsle die Gruppe und gehe durch den geöffneten Durchgang.",
"Quédate en este interruptor. Cambia de grupo y avanza por el paso abierto.",
"이 스위치 위에 머무르세요. 파티를 바꾸고 열린 통로로 진행하세요.",
"留在此開關上。切換隊伍，沿已開啟的通道前進。",
"留在此开关上。切换队伍，沿已开启的通道前进。",
"Оставайтесь на переключателе. Смените отряд и пройдите через открывшийся проход.",
"Fique neste interruptor. Troque de grupo e siga pela passagem aberta.",
"อยู่บนสวิตช์นี้ เปลี่ยนปาร์ตี้แล้วเดินต่อผ่านทางที่เปิดไว้")

def placeholders(text):
    return sorted(re.findall(r"\{\d+\}", text))

def story_keys():
    guides = json.loads((ROOT / "data/ff6/puzzles.json").read_text(encoding="utf-8"))["story_guides"]
    keys = set()
    for guide in guides:
        for value in (guide.get("introduction", ""), guide.get("complete", "")):
            if value: keys.add(value)
        for rule in guide.get("rules", []):
            if rule.get("note"): keys.add(rule["note"])
            for target in rule.get("targets", []):
                if target.get("text"): keys.add(target["text"])
    return keys

def main():
    expected = story_keys() | {"Story guidance is waiting for current game state.", "This story sequence is complete.", "Party {0}", "Party {0}: {1}", "Another party may need to operate a switch. Change parties.", "interact to cross", "Opera action: confirm now."}
    for source, row in ROWS.items():
        if len(row) != len(LANGS): raise ValueError(f"{source!r}: expected 12 translations")
        for lang, translated in zip(LANGS, row):
            if placeholders(source) != placeholders(translated):
                raise ValueError(f"placeholder mismatch for {source!r} in {lang}: {translated!r}")
    path = ROOT / "data/common/mod_text.json"
    original = path.read_text(encoding="utf-8")
    catalog = json.loads(original)
    game_catalog = json.loads((ROOT / "data/ff6/mod_text.json").read_text(encoding="utf-8"))
    additions = {}
    for source, row in ROWS.items():
        # Existing keys are authoritative; adding a key never rewrites or
        # normalizes any pre-existing catalog entry or translation.
        if source not in catalog and source not in game_catalog:
            additions[source] = dict(zip(LANGS, row))
    if additions:
        if '--check' in sys.argv:
            raise ValueError(f"missing authored catalog entries: {sorted(additions)}")
        insertion = json.dumps(additions, ensure_ascii=False, indent=2)[2:-2]
        closing = original.rfind("}")
        prefix = original[:closing].rstrip()
        separator = "," if prefix.endswith("}") else ""
        path.write_text(prefix + separator + "\n" + insertion + "\n}\n", encoding="utf-8")
        catalog.update(additions)
    for source in expected:
        entry = game_catalog.get(source, catalog.get(source))
        if not isinstance(entry, dict): raise ValueError(f"missing catalog entry: {source!r}")
        for lang in LANGS:
            translated = entry.get(lang)
            if not isinstance(translated, str) or not translated.strip():
                raise ValueError(f"empty/missing translation for {source!r} in {lang}")
            if placeholders(source) != placeholders(translated):
                raise ValueError(f"catalog placeholder mismatch for {source!r} in {lang}: {translated!r}")
    print(f"Authored {len(additions)} new FF6 story keys; verified {len(expected)} required entries across {len(LANGS)} locales in {path}")

if __name__ == "__main__": main()
