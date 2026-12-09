// The launcher's texts (launcher_uwp.cpp), one row per Text in its order, the columns in Lang's: English, Spanish,
// Portuguese (Brazil), Italian, German, French, Polish, Japanese, Korean, Traditional Chinese. Many are the Xbox 360
// port's (nativo/app/src/nfsmw_textos_uwp.cpp); like those, the translations are Claude's, not reviewed by native
// speakers. printf's arguments keep their order in every language. UTF-8 (clang reads and writes it so).

// French puts a no-break space before : ; ? ! and inside guillemets (ImGui does not wrap there)
#define NB " "

const char* const kTexts[kTextCount][kLangCount] = {
    // kTitle
    {"NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition",
     "NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition",
     "NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition", "NFS Most Wanted Black Edition",
     "NFS Most Wanted Black Edition"},
    // kSubtitle
    {"Recompiled  ·  Direct3D 12  ·  version %s", "Recompilado  ·  Direct3D 12  ·  versión %s",
     "Recompilado  ·  Direct3D 12  ·  versão %s", "Ricompilato  ·  Direct3D 12  ·  versione %s",
     "Rekompiliert  ·  Direct3D 12  ·  Version %s", "Recompilé  ·  Direct3D 12  ·  version %s",
     "Zrekompilowany  ·  Direct3D 12  ·  wersja %s", "再コンパイル版  ·  Direct3D 12  ·  バージョン %s",
     "재컴파일  ·  Direct3D 12  ·  버전 %s", "重新編譯  ·  Direct3D 12  ·  版本 %s"},
    // kLanguage
    {"Language", "Idioma", "Idioma", "Lingua", "Sprache", "Langue", "Język", "言語", "언어", "語言"},
    // kLangAuto
    {"Automatic (console language)", "Automático (idioma de la consola)", "Automático (idioma do console)",
     "Automatica (lingua della console)", "Automatisch (Sprache der Konsole)", "Automatique (langue de la console)",
     "Automatyczny (język konsoli)", "自動（本体の言語）", "자동 (본체 언어)", "自動（主機語言）"},
    // kGame
    {"GAME", "JUEGO", "JOGO", "GIOCO", "SPIEL", "JEU", "GRA", "ゲーム", "게임", "遊戲"},
    // kNoGame
    {"None chosen: look for it below, on a USB drive or in the app's folder.",
     "Ninguno elegido: búscalo abajo, en un USB o en la carpeta de la app.",
     "Nenhum escolhido: procure abaixo, em um USB ou na pasta do app.",
     "Nessuno scelto: cercalo qui sotto, su una chiavetta USB o nella cartella dell'app.",
     "Keins ausgewählt: Suche es unten, auf einem USB-Laufwerk oder im Ordner der App.",
     "Aucun choisi" NB ": cherchez-le ci-dessous, sur une clé USB ou dans le dossier de l'appli.",
     "Nic nie wybrano: znajdź grę poniżej, na dysku USB lub w folderze aplikacji.",
     "未選択です。下の一覧の USB またはアプリのフォルダーから探してください。",
     "선택된 게임이 없습니다. 아래에서 USB나 앱 폴더를 찾아보세요.",
     "尚未選擇：請在下方的 USB 或應用程式資料夾中尋找。"},
    // kChecking
    {"Checking...", "Comprobando...", "Verificando...", "Controllo...", "Wird geprüft...", "Vérification...",
     "Sprawdzanie...", "確認しています...", "확인하는 중...", "正在檢查..."},
    // kPlay
    {"PLAY", "JUGAR", "JOGAR", "GIOCA", "SPIELEN", "JOUER", "GRAJ", "プレイ", "플레이", "開始遊戲"},
    // kBrowse
    {"Browse...", "Examinar...", "Procurar...", "Sfoglia...", "Durchsuchen...", "Parcourir...", "Przeglądaj...",
     "参照...", "찾아보기...", "瀏覽..."},
    // kDirect
    {"Start straight away next time", "Arrancar directamente la próxima vez", "Iniciar direto da próxima vez",
     "Avvia direttamente la prossima volta", "Beim nächsten Mal direkt starten",
     "Démarrer directement la prochaine fois", "Następnym razem uruchom od razu", "次回はすぐに起動する",
     "다음에는 바로 시작", "下次直接啟動"},
    // kStartingIn
    {"Starting in %d s... press any button to stay here.",
     "Arrancando en %d s... pulsa cualquier botón para quedarte aquí.",
     "Iniciando em %d s... pressione qualquer botão para ficar aqui.",
     "Avvio tra %d s... premi un pulsante qualsiasi per restare qui.",
     "Start in %d s... drücke eine beliebige Taste, um hierzubleiben.",
     "Démarrage dans %d s... appuyez sur n'importe quel bouton pour rester ici.",
     "Uruchamianie za %d s... naciśnij dowolny przycisk, aby tu zostać.",
     "%d 秒後に起動します... ここに留まるには、いずれかのボタンを押してください。",
     "%d초 후 시작합니다... 여기 머무르려면 아무 버튼이나 누르세요.",
     "%d 秒後啟動... 按任意按鈕即可留在此處。"},
    // kInfoNotFound
    {"not found, or no permission to read it", "no se encuentra o no hay permiso para leerlo",
     "não encontrado, ou sem permissão para lê-lo", "non trovato, o nessun permesso per leggerlo",
     "nicht gefunden oder keine Leseberechtigung", "introuvable, ou pas d'autorisation pour le lire",
     "nie znaleziono lub brak uprawnień do odczytu", "見つからないか、読み取る権限がありません",
     "찾을 수 없거나 읽을 권한이 없습니다", "找不到，或沒有讀取權限"},
    // kInfoFolder
    {"folder with the extracted game (USA Black Edition)", "carpeta con el juego extraído (USA Black Edition)",
     "pasta com o jogo extraído (USA Black Edition)", "cartella con il gioco estratto (USA Black Edition)",
     "Ordner mit dem entpackten Spiel (USA Black Edition)", "dossier avec le jeu extrait (USA Black Edition)",
     "folder z rozpakowaną grą (USA Black Edition)", "展開済みのゲームのフォルダー (USA Black Edition)",
     "압축을 푼 게임 폴더 (USA Black Edition)", "含已解壓遊戲的資料夾 (USA Black Edition)"},
    // kInfoFolderOther
    {"folder with another release of the game: it will most likely crash",
     "carpeta con otra versión del juego: lo más probable es que falle",
     "pasta com outra versão do jogo: o mais provável é que falhe",
     "cartella con un'altra versione del gioco: molto probabilmente si bloccherà",
     "Ordner mit einer anderen Version des Spiels: Es wird sehr wahrscheinlich abstürzen",
     "dossier avec une autre version du jeu" NB ": il plantera très probablement",
     "folder z inną wersją gry: najpewniej się zawiesi",
     "別バージョンのゲームのフォルダー: おそらくクラッシュします",
     "다른 버전의 게임 폴더: 충돌할 가능성이 높습니다", "其他版本遊戲的資料夾：很可能會當機"},
    // kInfoNoXbe
    {"this folder has no default.xbe beside an NFS folder", "esta carpeta no tiene default.xbe junto a una carpeta NFS",
     "esta pasta não tem default.xbe junto a uma pasta NFS",
     "questa cartella non ha default.xbe accanto a una cartella NFS",
     "dieser Ordner hat keine default.xbe neben einem NFS-Ordner",
     "ce dossier n'a pas de default.xbe à côté d'un dossier NFS",
     "ten folder nie ma pliku default.xbe obok folderu NFS",
     "このフォルダーには NFS フォルダーと並ぶ default.xbe がありません",
     "이 폴더에는 NFS 폴더 옆에 default.xbe가 없습니다", "此資料夾中沒有與 NFS 資料夾並列的 default.xbe"},
    // kInfoImage
    {"USA Black Edition disc image, %s", "imagen de disco USA Black Edition, %s", "imagem de disco USA Black Edition, %s",
     "immagine disco USA Black Edition, %s", "Disc-Image USA Black Edition, %s", "image disque USA Black Edition, %s",
     "obraz płyty USA Black Edition, %s", "USA Black Edition のディスクイメージ、%s",
     "USA Black Edition 디스크 이미지, %s", "USA Black Edition 光碟映像，%s"},
    // kInfoImageOther
    {"disc image of another release, %s: it will most likely crash",
     "imagen de disco de otra versión, %s: lo más probable es que falle",
     "imagem de disco de outra versão, %s: o mais provável é que falhe",
     "immagine disco di un'altra versione, %s: molto probabilmente si bloccherà",
     "Disc-Image einer anderen Version, %s: Es wird sehr wahrscheinlich abstürzen",
     "image disque d'une autre version, %s" NB ": elle plantera très probablement",
     "obraz płyty innej wersji, %s: najpewniej się zawiesi", "別バージョンのディスクイメージ、%s: おそらくクラッシュします",
     "다른 버전의 디스크 이미지, %s: 충돌할 가능성이 높습니다", "其他版本的光碟映像，%s：很可能會當機"},
    // kInfoNotImage
    {"not a disc image of the game (no default.xbe)", "no es una imagen de disco del juego (sin default.xbe)",
     "não é uma imagem de disco do jogo (sem default.xbe)", "non è un'immagine disco del gioco (manca default.xbe)",
     "kein Disc-Image des Spiels (keine default.xbe)", "ce n'est pas une image disque du jeu (pas de default.xbe)",
     "to nie jest obraz płyty gry (brak default.xbe)", "ゲームのディスクイメージではありません (default.xbe がありません)",
     "게임의 디스크 이미지가 아닙니다 (default.xbe 없음)", "不是本遊戲的光碟映像（沒有 default.xbe）"},
    // kTabGame
    {"Choose game", "Elegir juego", "Escolher jogo", "Scegli gioco", "Spiel wählen", "Choisir le jeu", "Wybierz grę",
     "ゲームを選択", "게임 선택", "選擇遊戲"},
    // kTabGraphics
    {"Graphics", "Gráficos", "Gráficos", "Grafica", "Grafik", "Graphismes", "Grafika", "グラフィック", "그래픽", "圖形"},
    // kTabSaves
    {"Saves", "Partidas", "Jogos salvos", "Salvataggi", "Spielstände", "Sauvegardes", "Zapisy", "セーブデータ",
     "저장 데이터", "存檔"},
    // kFooter
    {"Controller: D-pad and A; B back; LB/RB switch tabs; Menu plays.   Keyboard: arrows, Space, Esc.   The game on "
     "USB: an .iso on an NTFS or exFAT drive.",
     "Mando: cruceta y A; B atrás; LB/RB cambian de pestaña; Menú juega.   Teclado: flechas, Espacio, Esc.   El juego "
     "en USB: .iso en una unidad NTFS o exFAT.",
     "Controle: direcional e A; B volta; LB/RB trocam de aba; Menu joga.   Teclado: setas, Espaço, Esc.   O jogo no "
     "USB: .iso em uma unidade NTFS ou exFAT.",
     "Controller: croce direzionale e A; B indietro; LB/RB cambiano scheda; Menu gioca.   Tastiera: frecce, Spazio, "
     "Esc.   Il gioco su USB: .iso su un'unità NTFS o exFAT.",
     "Controller: Steuerkreuz und A; B zurück; LB/RB wechseln den Tab; Menü spielt.   Tastatur: Pfeiltasten, "
     "Leertaste, Esc.   Das Spiel auf USB: .iso auf einem NTFS- oder exFAT-Laufwerk.",
     "Manette" NB ": croix et A" NB "; B retour" NB "; LB/RB changent d'onglet" NB "; Menu lance le jeu.   Clavier" NB
     ": flèches, Espace, Échap.   Le jeu sur USB" NB ": .iso sur un lecteur NTFS ou exFAT.",
     "Kontroler: krzyżak i A; B wstecz; LB/RB zmieniają kartę; Menu uruchamia grę.   Klawiatura: strzałki, Spacja, "
     "Esc.   Gra na USB: plik .iso na dysku NTFS lub exFAT.",
     "コントローラー: 方向パッドと A、B で戻る、LB/RB でタブ切り替え、メニューでプレイ。   キーボード: 矢印、Space、"
     "Esc。   USB のゲーム: NTFS または exFAT ドライブ上の .iso。",
     "컨트롤러: 방향 패드와 A, B 뒤로, LB/RB 탭 전환, 메뉴 플레이.   키보드: 화살표, Space, Esc.   USB의 게임: "
     "NTFS 또는 exFAT 드라이브의 .iso.",
     "控制器：方向鍵與 A；B 返回；LB/RB 切換分頁；選單鍵開始遊戲。   鍵盤：方向鍵、Space、Esc。   USB 上的遊戲："
     "NTFS 或 exFAT 磁碟上的 .iso。"},
    // kDrives
    {"Drives", "Unidades", "Unidades", "Unità", "Laufwerke", "Lecteurs", "Dyski", "ドライブ", "드라이브", "磁碟機"},
    // kUp
    {"< Up", "< Subir", "< Subir", "< Su", "< Nach oben", "< Haut", "< W górę", "< 上へ", "< 위로", "< 上一層"},
    // kChooseDrive
    {"Choose a drive", "Elige una unidad", "Escolha uma unidade", "Scegli un'unità", "Wähle ein Laufwerk",
     "Choisissez un lecteur", "Wybierz dysk", "ドライブを選択してください", "드라이브를 선택하세요", "請選擇磁碟機"},
    // kUseFolder
    {"Use this folder (extracted game)", "Usar esta carpeta (juego extraído)", "Usar esta pasta (jogo extraído)",
     "Usa questa cartella (gioco estratto)", "Diesen Ordner verwenden (entpacktes Spiel)",
     "Utiliser ce dossier (jeu extrait)", "Użyj tego folderu (rozpakowana gra)", "このフォルダーを使う (展開済みのゲーム)",
     "이 폴더 사용 (압축을 푼 게임)", "使用此資料夾（已解壓的遊戲）"},
    // kReading
    {"Reading...", "Leyendo...", "Lendo...", "Lettura...", "Wird gelesen...", "Lecture...", "Odczytywanie...",
     "読み込んでいます...", "읽는 중...", "正在讀取..."},
    // kEmpty
    {"No folders or .iso images here.", "No hay carpetas ni imágenes .iso aquí.", "Não há pastas nem imagens .iso aqui.",
     "Nessuna cartella o immagine .iso qui.", "Hier gibt es keine Ordner oder .iso-Images.",
     "Aucun dossier ni image .iso ici.", "Brak tu folderów i obrazów .iso.", "フォルダーも .iso イメージもありません。",
     "폴더나 .iso 이미지가 없습니다.", "這裡沒有資料夾或 .iso 映像。"},
    // kTagDrive
    {"[drive]", "[unidad]", "[unidade]", "[unità]", "[Laufwerk]", "[lecteur]", "[dysk]", "[ドライブ]", "[드라이브]",
     "[磁碟機]"},
    // kTagFolder
    {"[folder]", "[carpeta]", "[pasta]", "[cartella]", "[Ordner]", "[dossier]", "[folder]", "[フォルダー]", "[폴더]",
     "[資料夾]"},
    // kAppFolder
    {"The app's folder (LocalState)", "Carpeta de la app (LocalState)", "Pasta do app (LocalState)",
     "Cartella dell'app (LocalState)", "Ordner der App (LocalState)", "Dossier de l'appli (LocalState)",
     "Folder aplikacji (LocalState)", "アプリのフォルダー (LocalState)", "앱 폴더 (LocalState)",
     "應用程式資料夾 (LocalState)"},
    // kDriveLetter
    {"Drive %s", "Unidad %s", "Unidade %s", "Unità %s", "Laufwerk %s", "Lecteur %s", "Dysk %s", "ドライブ %s",
     "드라이브 %s", "磁碟機 %s"},
    // kNoRead
    {"Couldn't read the folder (error %08X).", "No se pudo leer la carpeta (error %08X).",
     "Não foi possível ler a pasta (erro %08X).", "Impossibile leggere la cartella (errore %08X).",
     "Der Ordner konnte nicht gelesen werden (Fehler %08X).", "Impossible de lire le dossier (erreur %08X).",
     "Nie udało się odczytać folderu (błąd %08X).", "フォルダーを読み取れませんでした (エラー %08X)。",
     "폴더를 읽을 수 없습니다 (오류 %08X).", "無法讀取資料夾（錯誤 %08X）。"},
    // kNoPermission
    {"No permission to read this folder. On a PC: Settings > Privacy & security > File system, allow this app. On the "
     "Xbox: go in through the USB drive in the list (not its letter) or use \"Browse\".",
     "Sin permiso para leer esta carpeta. En el PC: Configuración > Privacidad y seguridad > Sistema de archivos, "
     "permitir a esta app. En la Xbox: entra por la unidad USB de la lista (no por la letra) o usa «Examinar».",
     "Sem permissão para ler esta pasta. No PC: Configurações > Privacidade e segurança > Sistema de arquivos, permita "
     "este app. No Xbox: entre pela unidade USB da lista (não pela letra) ou use \"Procurar\".",
     "Nessun permesso per leggere questa cartella. Su PC: Impostazioni > Privacy e sicurezza > File system, consenti "
     "questa app. Su Xbox: entra dall'unità USB nell'elenco (non dalla lettera) o usa \"Sfoglia\".",
     "Keine Berechtigung, diesen Ordner zu lesen. Auf dem PC: Einstellungen > Datenschutz und Sicherheit > "
     "Dateisystem, diese App zulassen. Auf der Xbox: über das USB-Laufwerk in der Liste gehen (nicht über seinen "
     "Buchstaben) oder „Durchsuchen“ verwenden.",
     "Pas d'autorisation pour lire ce dossier. Sur PC" NB ": Paramètres > Confidentialité et sécurité > Système de "
     "fichiers, autorisez cette appli. Sur Xbox" NB ": passez par la clé USB de la liste (pas par sa lettre) ou "
     "utilisez «" NB "Parcourir" NB "».",
     "Brak uprawnień do odczytu tego folderu. Na PC: Ustawienia > Prywatność i zabezpieczenia > System plików, zezwól "
     "tej aplikacji. Na Xbox: wejdź przez dysk USB z listy (nie przez jego literę) lub użyj „Przeglądaj”.",
     "このフォルダーを読み取る権限がありません。PC の場合: 設定 > プライバシーとセキュリティ > ファイル システム で"
     "このアプリを許可してください。Xbox の場合: 一覧の USB ドライブから入るか (ドライブ文字ではなく)、「参照」を"
     "使ってください。",
     "이 폴더를 읽을 권한이 없습니다. PC: 설정 > 개인 정보 및 보안 > 파일 시스템에서 이 앱을 허용하세요. Xbox: "
     "목록의 USB 드라이브로 들어가거나(드라이브 문자가 아니라) \"찾아보기\"를 사용하세요.",
     "沒有讀取此資料夾的權限。在 PC 上：設定 > 隱私權與安全性 > 檔案系統，允許此應用程式。在 Xbox 上：從清單中的 "
     "USB 磁碟機進入（而非其磁碟代號），或使用「瀏覽」。"},
    // kNoPicker
    {"The file picker isn't available (%08X).", "El selector de archivos no está disponible (%08X).",
     "O seletor de arquivos não está disponível (%08X).", "Il selettore di file non è disponibile (%08X).",
     "Die Dateiauswahl ist nicht verfügbar (%08X).", "Le sélecteur de fichiers n'est pas disponible (%08X).",
     "Okno wyboru plików jest niedostępne (%08X).", "ファイル ピッカーを使用できません (%08X)。",
     "파일 선택기를 사용할 수 없습니다 (%08X).", "無法使用檔案選擇器（%08X）。"},
    // kResolution
    {"Resolution", "Resolución", "Resolução", "Risoluzione", "Auflösung", "Résolution", "Rozdzielczość", "解像度",
     "해상도", "解析度"},
    // kResolutionHelp
    {"The size the game is drawn at and sent to the screen. Automatic = the screen's. A shape other than the screen's "
     "is shown whole, with bars (21:9 and 32:9 are for ultrawide and curved monitors). The Xbox One is best at 1080p or "
     "less.",
     "El tamaño al que se dibuja el juego y se manda a la pantalla. Automática = la de la pantalla. Una forma distinta "
     "de la de la pantalla se ve entera, con bandas (21:9 y 32:9 son para monitores ultrapanorámicos y curvos). En Xbox "
     "One mejor 1080p o menos.",
     "O tamanho em que o jogo é desenhado e enviado à tela. Automática = a da tela. Um formato diferente do da tela "
     "aparece inteiro, com barras (21:9 e 32:9 são para monitores ultrawide e curvos). No Xbox One, melhor 1080p ou "
     "menos.",
     "La dimensione a cui il gioco viene disegnato e inviato allo schermo. Automatica = quella dello schermo. Un "
     "formato diverso da quello dello schermo si vede intero, con bande (21:9 e 32:9 sono per monitor ultrawide e "
     "curvi). Su Xbox One meglio 1080p o meno.",
     "Die Größe, in der das Spiel gezeichnet und an den Bildschirm gesendet wird. Automatisch = die des Bildschirms. "
     "Ein anderes Format als das des Bildschirms wird vollständig mit Balken gezeigt (21:9 und 32:9 sind für "
     "Ultrawide- und gebogene Monitore). Auf der Xbox One am besten 1080p oder weniger.",
     "La taille à laquelle le jeu est dessiné et envoyé à l'écran. Automatique = celle de l'écran. Un format différent "
     "de celui de l'écran s'affiche en entier, avec des bandes (21:9 et 32:9 sont pour les écrans ultralarges et "
     "incurvés). Sur Xbox One, mieux vaut 1080p ou moins.",
     "Rozmiar, w jakim gra jest rysowana i wysyłana na ekran. Automatyczna = rozdzielczość ekranu. Inne proporcje niż "
     "ekranu są pokazywane w całości, z pasami (21:9 i 32:9 są dla monitorów ultrapanoramicznych i zakrzywionych). Na "
     "Xbox One najlepiej 1080p lub mniej.",
     "ゲームを描画して画面に送るサイズです。自動 = 画面のサイズ。画面と異なる比率は帯付きで全体が表示されます "
     "(21:9 と 32:9 はウルトラワイドや湾曲モニター用)。Xbox One では 1080p 以下がおすすめです。",
     "게임을 그려서 화면으로 보내는 크기입니다. 자동 = 화면의 크기. 화면과 다른 비율은 띠와 함께 전체가 표시됩니다 "
     "(21:9와 32:9는 울트라와이드 및 곡면 모니터용). Xbox One에서는 1080p 이하가 좋습니다.",
     "遊戲繪製並送到螢幕的尺寸。自動 = 螢幕的尺寸。與螢幕不同的比例會加上黑邊完整顯示（21:9 與 32:9 適用於超寬與"
     "曲面螢幕）。Xbox One 建議 1080p 或以下。"},
    // kAuto
    {"Automatic (%ux%u)", "Automática (%ux%u)", "Automática (%ux%u)", "Automatica (%ux%u)", "Automatisch (%ux%u)",
     "Automatique (%ux%u)", "Automatyczna (%ux%u)", "自動 (%ux%u)", "자동 (%ux%u)", "自動 (%ux%u)"},
    // kFpsCap
    {"Frame rate limit", "Límite de fps", "Limite de fps", "Limite fps", "Bildratenlimit", "Limite d'images/s",
     "Limit fps", "フレームレート上限", "프레임 속도 제한", "影格率上限"},
    // kFpsCapHelp
    {"60 = the game's own pace; 30 = a steady pace, without ups and downs.",
     "60 = el ritmo del juego; 30 = ritmo fijo, sin altibajos.",
     "60 = o ritmo do jogo; 30 = ritmo fixo, sem altos e baixos.",
     "60 = il ritmo del gioco; 30 = ritmo fisso, senza alti e bassi.",
     "60 = das eigene Tempo des Spiels; 30 = ein gleichmäßiges Tempo ohne Schwankungen.",
     "60 = le rythme du jeu" NB "; 30 = un rythme fixe, sans à-coups.", "60 = tempo gry; 30 = stałe tempo, bez wahań.",
     "60 = ゲーム本来のペース、30 = 波のない安定したペース。", "60 = 게임 본래 속도, 30 = 기복 없는 안정된 속도.",
     "60 = 遊戲本身的節奏；30 = 穩定的節奏，不會忽高忽低。"},
    // kUnlimited
    {"Unlimited", "Sin límite", "Sem limite", "Illimitato", "Unbegrenzt", "Illimité", "Bez limitu", "無制限", "무제한",
     "無上限"},
    // kVsync
    {"Vertical sync", "Sincronización vertical", "Sincronização vertical", "Sincronizzazione verticale",
     "Vertikale Synchronisierung", "Synchronisation verticale", "Synchronizacja pionowa", "垂直同期", "수직 동기화",
     "垂直同步"},
    // kVsyncHelp
    {"Off: no wait for the screen, at the cost of tearing.",
     "Desactivada: sin esperar a la pantalla, a costa de cortes en la imagen.",
     "Desativada: sem esperar pela tela, ao custo de cortes na imagem.",
     "Disattivata: nessuna attesa dello schermo, a costo di tearing.",
     "Aus: kein Warten auf den Bildschirm, auf Kosten von Bildrissen.",
     "Désactivée" NB ": pas d'attente de l'écran, au prix de déchirures d'image.",
     "Wyłączona: bez czekania na ekran, kosztem rozrywania obrazu.", "オフ: 画面を待たない代わりに、ティアリングが出ます。",
     "끄기: 화면을 기다리지 않지만 화면 찢어짐이 생깁니다.", "關閉：不等待螢幕，但會出現畫面撕裂。"},
    // kAniso
    {"Anisotropic filtering", "Filtro anisótropo", "Filtragem anisotrópica", "Filtro anisotropico",
     "Anisotrope Filterung", "Filtrage anisotrope", "Filtrowanie anizotropowe", "異方性フィルタリング", "이방성 필터링",
     "各向異性過濾"},
    // kAnisoHelp
    {"Sharper textures at an angle and in the distance; costs GPU.",
     "Texturas más nítidas de lado y a distancia; cuesta GPU.",
     "Texturas mais nítidas em ângulo e à distância; custa GPU.",
     "Texture più nitide in obliquo e in lontananza; costa GPU.", "Schärfere Texturen schräg und in der Ferne; kostet GPU.",
     "Textures plus nettes en biais et au loin" NB "; coûte du GPU.",
     "Ostrzejsze tekstury pod kątem i w oddali; obciąża GPU.", "斜めや遠くのテクスチャが鮮明になります。GPU を使います。",
     "비스듬하거나 먼 텍스처가 더 선명해집니다. GPU를 사용합니다.", "斜角與遠處的材質更清晰；會耗用 GPU。"},
    // kAsGame
    {"As the game asks", "Lo que pida el juego", "O que o jogo pedir", "Come chiede il gioco", "Wie vom Spiel verlangt",
     "Selon le jeu", "Jak chce gra", "ゲームの指定どおり", "게임 설정대로", "依遊戲要求"},
    // kFpsCounter
    {"FPS counter", "Marcador de FPS", "Contador de FPS", "Contatore FPS", "FPS-Anzeige", "Compteur de FPS",
     "Licznik FPS", "FPS カウンター", "FPS 카운터", "FPS 計數器"},
    // kFpsCounterHelp
    {"FPS and frame time in a corner. In game: View + X (F2).",
     "FPS y frametime en una esquina. En el juego: Vista + X (F2).",
     "FPS e tempo de quadro em um canto. No jogo: Exibir + X (F2).",
     "FPS e tempo per fotogramma in un angolo. Nel gioco: Visualizza + X (F2).",
     "FPS und Frametime in einer Ecke. Im Spiel: Ansicht + X (F2).",
     "FPS et temps d'image dans un coin. En jeu" NB ": Affichage + X (F2).",
     "FPS i czas klatki w rogu. W grze: Widok + X (F2).", "FPS とフレーム時間を隅に表示します。ゲーム中: ビュー + X (F2)。",
     "FPS와 프레임 시간을 구석에 표시합니다. 게임 중: 보기 + X (F2).", "在角落顯示 FPS 與影格時間。遊戲中：檢視 + X (F2)。"},
    // kCpuGpu
    {"CPU and GPU in the counter", "CPU y GPU en el marcador", "CPU e GPU no contador", "CPU e GPU nel contatore",
     "CPU und GPU in der Anzeige", "CPU et GPU dans le compteur", "CPU i GPU w liczniku", "カウンターに CPU と GPU",
     "카운터에 CPU와 GPU", "計數器顯示 CPU 與 GPU"},
    // kCpuGpuHelp
    {"CPU use (total and the 3 busiest threads, in % of one core) and GPU use. A thread near 100 % is the one limiting "
     "the FPS.",
     "Uso de CPU (total y los 3 hilos más cargados, en % de un núcleo) y de GPU. Un hilo cerca del 100 % es el que "
     "limita los FPS.",
     "Uso de CPU (total e as 3 threads mais ocupadas, em % de um núcleo) e de GPU. Uma thread perto de 100 % é a que "
     "limita os FPS.",
     "Uso della CPU (totale e i 3 thread più carichi, in % di un core) e della GPU. Un thread vicino al 100 % è quello "
     "che limita gli FPS.",
     "CPU-Auslastung (gesamt und die 3 am stärksten ausgelasteten Threads, in % eines Kerns) und GPU-Auslastung. Ein "
     "Thread nahe 100 % begrenzt die FPS.",
     "Utilisation du CPU (totale et les 3 threads les plus chargés, en % d'un cœur) et du GPU. Un thread proche de "
     "100" NB "% est celui qui limite les FPS.",
     "Użycie CPU (łącznie i 3 najbardziej obciążone wątki, w % jednego rdzenia) oraz GPU. Wątek bliski 100 % ogranicza "
     "FPS.",
     "CPU 使用率 (合計と最も忙しい 3 スレッド、1 コアに対する %) と GPU 使用率。100 % 近いスレッドが FPS を制限して"
     "います。",
     "CPU 사용률 (전체와 가장 바쁜 스레드 3개, 코어 1개 기준 %)과 GPU 사용률. 100 %에 가까운 스레드가 FPS를 "
     "제한합니다.",
     "CPU 使用率（總計與最忙的 3 個執行緒，以單一核心的 % 表示）與 GPU 使用率。接近 100 % 的執行緒就是限制 FPS "
     "的那個。"},
    // kPosition
    {"Counter position", "Posición del marcador", "Posição do contador", "Posizione del contatore",
     "Position der Anzeige", "Position du compteur", "Pozycja licznika", "カウンターの位置", "카운터 위치",
     "計數器位置"},
    // kPosTop
    {"Top centre", "Arriba, centro", "Em cima, centro", "In alto, al centro", "Oben Mitte", "En haut, au centre",
     "Góra, środek", "上・中央", "위쪽 가운데", "上方中央"},
    // kPosTopLeft
    {"Top left", "Arriba, izquierda", "Em cima, esquerda", "In alto a sinistra", "Oben links", "En haut à gauche",
     "Góra, lewo", "左上", "왼쪽 위", "左上"},
    // kPosTopRight
    {"Top right", "Arriba, derecha", "Em cima, direita", "In alto a destra", "Oben rechts", "En haut à droite",
     "Góra, prawo", "右上", "오른쪽 위", "右上"},
    // kPosBottomLeft
    {"Bottom left", "Abajo, izquierda", "Embaixo, esquerda", "In basso a sinistra", "Unten links", "En bas à gauche",
     "Dół, lewo", "左下", "왼쪽 아래", "左下"},
    // kPosBottom
    {"Bottom centre", "Abajo, centro", "Embaixo, centro", "In basso, al centro", "Unten Mitte", "En bas, au centre",
     "Dół, środek", "下・中央", "아래쪽 가운데", "下方中央"},
    // kPosBottomRight
    {"Bottom right", "Abajo, derecha", "Embaixo, direita", "In basso a destra", "Unten rechts", "En bas à droite",
     "Dół, prawo", "右下", "오른쪽 아래", "右下"},
    // kYes
    {"Yes", "Sí", "Sim", "Sì", "Ja", "Oui", "Tak", "はい", "예", "是"},
    // kNo
    {"No", "No", "Não", "No", "Nein", "Non", "Nie", "いいえ", "아니요", "否"},
    // kMore
    {"The rest of the settings are in the game: XBOX OPTIONS in its OPTIONS menu, and the panel on LS + RS (F10).",
     "El resto de ajustes están en el juego: XBOX OPTIONS en su menú OPCIONES, y el panel con LS + RS (F10).",
     "O resto dos ajustes está no jogo: XBOX OPTIONS no menu OPÇÕES dele, e o painel com LS + RS (F10).",
     "Il resto delle impostazioni è nel gioco: XBOX OPTIONS nel suo menu OPZIONI, e il pannello con LS + RS (F10).",
     "Die übrigen Einstellungen sind im Spiel: XBOX OPTIONS in seinem Menü OPTIONEN und das Panel mit LS + RS (F10).",
     "Le reste des réglages est dans le jeu" NB ": XBOX OPTIONS dans son menu OPTIONS, et le panneau avec LS + RS "
     "(F10).",
     "Pozostałe ustawienia są w grze: XBOX OPTIONS w jej menu OPCJE oraz panel pod LS + RS (F10).",
     "その他の設定はゲーム内にあります: OPTIONS メニューの XBOX OPTIONS と、LS + RS (F10) のパネル。",
     "나머지 설정은 게임 안에 있습니다: OPTIONS 메뉴의 XBOX OPTIONS와 LS + RS (F10) 패널.",
     "其餘設定在遊戲中：OPTIONS 選單中的 XBOX OPTIONS，以及 LS + RS (F10) 的面板。"},
    // kSecSaves
    {"SAVES ON THE CONSOLE", "PARTIDAS EN LA CONSOLA", "JOGOS SALVOS NO CONSOLE", "SALVATAGGI SULLA CONSOLE",
     "SPIELSTÄNDE AUF DER KONSOLE", "SAUVEGARDES SUR LA CONSOLE", "ZAPISY NA KONSOLI", "本体のセーブデータ",
     "본체의 저장 데이터", "主機上的存檔"},
    // kNoSaves
    {"No saved games yet.", "Todavía no hay partidas guardadas.", "Ainda não há jogos salvos.",
     "Ancora nessun salvataggio.", "Noch keine Spielstände.", "Aucune sauvegarde pour l'instant.", "Brak zapisów.",
     "セーブデータはまだありません。", "아직 저장 데이터가 없습니다.", "尚無存檔。"},
    // kSavesSummary
    {"%s   ·   %s   ·   last saved %s", "%s   ·   %s   ·   última vez el %s", "%s   ·   %s   ·   último em %s",
     "%s   ·   %s   ·   ultimo salvataggio %s", "%s   ·   %s   ·   zuletzt gespeichert %s",
     "%s   ·   %s   ·   dernière sauvegarde le %s", "%s   ·   %s   ·   ostatni zapis %s", "%s   ·   %s   ·   最終保存 %s",
     "%s   ·   %s   ·   마지막 저장 %s", "%s   ·   %s   ·   上次儲存 %s"},
    // kProfiles1
    {"%d profile", "%d perfil", "%d perfil", "%d profilo", "%d Profil", "%d profil", "%d profil", "%d 個のプロフィール",
     "프로필 %d개", "%d 個設定檔"},
    // kProfilesN
    {"%d profiles", "%d perfiles", "%d perfis", "%d profili", "%d Profile", "%d profils", "%d profili",
     "%d 個のプロフィール", "프로필 %d개", "%d 個設定檔"},
    // kSavesWhere
    {"They're in %s, which is deleted if you uninstall the app: keep a copy on a USB drive. Each good save is also kept "
     "in LocalState\\backups, and a save cut short is put back from there.",
     "Están en %s, que se borra si desinstalas la app: guarda una copia en un USB. Cada partida buena se guarda también "
     "en LocalState\\backups, y una que quedó a medias se recupera de allí.",
     "Estão em %s, que é apagada se você desinstalar o app: guarde uma cópia em um USB. Cada jogo salvo bom também fica "
     "em LocalState\\backups, e um que ficou pela metade é recuperado de lá.",
     "Sono in %s, che viene cancellata se disinstalli l'app: tieni una copia su una chiavetta USB. Ogni salvataggio "
     "buono viene conservato anche in LocalState\\backups, e uno interrotto viene ripristinato da lì.",
     "Sie liegen in %s, das beim Deinstallieren der App gelöscht wird: Bewahre eine Kopie auf einem USB-Laufwerk auf. "
     "Jeder gute Spielstand wird auch in LocalState\\backups aufbewahrt, und ein abgebrochener wird von dort "
     "wiederhergestellt.",
     "Elles sont dans %s, qui est supprimé si vous désinstallez l'appli" NB ": gardez une copie sur une clé USB. Chaque "
     "bonne sauvegarde est aussi conservée dans LocalState\\backups, et une sauvegarde interrompue est restaurée depuis "
     "là.",
     "Są w %s, który zostanie usunięty po odinstalowaniu aplikacji: trzymaj kopię na dysku USB. Każdy dobry zapis jest "
     "też przechowywany w LocalState\\backups, a przerwany zapis jest stamtąd przywracany.",
     "セーブデータは %s にあり、アプリをアンインストールすると削除されます。USB ドライブにコピーを保管してください。"
     "正常なセーブは LocalState\\backups にも保存され、途中で途切れたセーブはそこから復元されます。",
     "저장 데이터는 %s에 있으며, 앱을 제거하면 삭제됩니다. USB 드라이브에 사본을 보관하세요. 정상적인 저장 데이터는 "
     "LocalState\\backups에도 보관되며, 중간에 끊긴 저장 데이터는 거기서 복구됩니다.",
     "存檔位於 %s，解除安裝應用程式時會被刪除：請在 USB 磁碟上保留一份備份。每個完好的存檔也會保存在 "
     "LocalState\\backups，中斷的存檔會從那裡還原。"},
    // kSecBackups
    {"BACKUPS", "COPIAS", "CÓPIAS", "COPIE", "SICHERUNGEN", "COPIES", "KOPIE", "バックアップ", "백업", "備份"},
    // kCopyUsb
    {"Copy to a USB drive...", "Copiar a un USB...", "Copiar para um USB...", "Copia su USB...", "Auf USB kopieren...",
     "Copier sur une clé USB...", "Kopiuj na USB...", "USB にコピー...", "USB에 복사...", "複製到 USB..."},
    // kCopyConsole
    {"Copy on the console", "Copiar en la consola", "Copiar no console", "Copia sulla console",
     "Auf der Konsole kopieren", "Copier sur la console", "Kopiuj na konsoli", "本体にコピー", "본체에 복사",
     "複製到主機"},
    // kRestore
    {"Restore a backup...", "Restaurar una copia...", "Restaurar uma cópia...", "Ripristina una copia...",
     "Sicherung wiederherstellen...", "Restaurer une copie...", "Przywróć kopię...", "バックアップを復元...",
     "백업 복원...", "還原備份..."},
    // kBackupsNote
    {"A backup is a .zip with all the saves: on a USB drive it goes in the NFSMW Black Edition folder, and a PC can "
     "open it. Restoring first keeps the current saves in copias\\ on the console.",
     "Una copia es un .zip con todas las partidas: en el USB va a la carpeta NFSMW Black Edition, y se abre en un PC. "
     "Restaurar guarda antes las partidas de ahora en copias\\ de la consola.",
     "Uma cópia é um .zip com todos os jogos salvos: no USB vai para a pasta NFSMW Black Edition, e um PC consegue "
     "abri-lo. Restaurar guarda antes os jogos salvos atuais em copias\\ no console.",
     "Una copia è un .zip con tutti i salvataggi: su USB va nella cartella NFSMW Black Edition, e un PC può aprirlo. "
     "Il ripristino conserva prima i salvataggi attuali in copias\\ sulla console.",
     "Eine Sicherung ist eine .zip-Datei mit allen Spielständen: Auf USB landet sie im Ordner NFSMW Black Edition, und "
     "ein PC kann sie öffnen. Beim Wiederherstellen werden die aktuellen Spielstände zuerst in copias\\ auf der "
     "Konsole aufbewahrt.",
     "Une copie est un .zip avec toutes les sauvegardes" NB ": sur une clé USB, elle va dans le dossier NFSMW Black "
     "Edition, et un PC peut l'ouvrir. La restauration garde d'abord les sauvegardes actuelles dans copias\\ sur la "
     "console.",
     "Kopia to plik .zip ze wszystkimi zapisami: na USB trafia do folderu NFSMW Black Edition i można go otworzyć na "
     "PC. Przywracanie najpierw zachowuje obecne zapisy w copias\\ na konsoli.",
     "バックアップはすべてのセーブを含む .zip です。USB では NFSMW Black Edition フォルダーに入り、PC で開けます。"
     "復元すると、先に現在のセーブを本体の copias\\ に保存します。",
     "백업은 모든 저장 데이터가 담긴 .zip입니다. USB에서는 NFSMW Black Edition 폴더에 들어가며 PC에서 열 수 "
     "있습니다. 복원하면 먼저 현재 저장 데이터를 본체의 copias\\에 보관합니다.",
     "備份是包含所有存檔的 .zip：在 USB 上會放在 NFSMW Black Edition 資料夾，PC 也能開啟。還原前會先把目前的存檔"
     "保存在主機的 copias\\。"},
    // kWorking
    {"Working...", "Trabajando...", "Trabalhando...", "Operazione in corso...", "Wird ausgeführt...", "Traitement...",
     "Przetwarzanie...", "処理しています...", "처리 중...", "處理中..."},
    // kRestoreAsk
    {"Restore this backup?", "¿Restaurar esta copia?", "Restaurar esta cópia?", "Ripristinare questa copia?",
     "Diese Sicherung wiederherstellen?", "Restaurer cette copie" NB "?", "Przywrócić tę kopię?",
     "このバックアップを復元しますか?", "이 백업을 복원할까요?", "要還原此備份嗎？"},
    // kRestoreDetail
    {"%s, %s, from %s. The current saves are replaced; they're kept first in copias\\ on the console.",
     "%s, %s, del %s. Las partidas de ahora se sustituyen; antes se guardan en copias\\ de la consola.",
     "%s, %s, de %s. Os jogos salvos atuais são substituídos; antes ficam guardados em copias\\ no console.",
     "%s, %s, del %s. I salvataggi attuali vengono sostituiti; prima vengono conservati in copias\\ sulla console.",
     "%s, %s, vom %s. Die aktuellen Spielstände werden ersetzt; sie werden zuerst in copias\\ auf der Konsole "
     "aufbewahrt.",
     "%s, %s, du %s. Les sauvegardes actuelles sont remplacées" NB "; elles sont d'abord gardées dans copias\\ sur la "
     "console.",
     "%s, %s, z %s. Obecne zapisy zostaną zastąpione; najpierw trafią do copias\\ na konsoli.",
     "%s、%s、%s 作成。現在のセーブは置き換えられます。先に本体の copias\\ に保存されます。",
     "%s, %s, %s 생성. 현재 저장 데이터는 대체되며, 먼저 본체의 copias\\에 보관됩니다.",
     "%s，%s，建立於 %s。目前的存檔會被取代；取代前會先保存在主機的 copias\\。"},
    // kYesRestore
    {"Yes, restore", "Sí, restaurar", "Sim, restaurar", "Sì, ripristina", "Ja, wiederherstellen", "Oui, restaurer",
     "Tak, przywróć", "はい、復元する", "예, 복원", "是，還原"},
    // kCancel
    {"Cancel", "Cancelar", "Cancelar", "Annulla", "Abbrechen", "Annuler", "Anuluj", "キャンセル", "취소", "取消"},
    // kPickBackup
    {"Choose the backup you want to restore:", "Elige la copia que quieres recuperar:",
     "Escolha a cópia que quer restaurar:", "Scegli la copia da ripristinare:",
     "Wähle die Sicherung, die du wiederherstellen willst:", "Choisissez la copie à restaurer" NB ":",
     "Wybierz kopię do przywrócenia:", "復元するバックアップを選んでください:", "복원할 백업을 선택하세요:",
     "請選擇要還原的備份："},
    // kPickDest
    {"Choose where to copy the saves:", "Elige dónde copiar las partidas:", "Escolha onde copiar os jogos salvos:",
     "Scegli dove copiare i salvataggi:", "Wähle, wohin die Spielstände kopiert werden:",
     "Choisissez où copier les sauvegardes" NB ":", "Wybierz, gdzie skopiować zapisy:", "セーブのコピー先を選んでください:",
     "저장 데이터를 복사할 위치를 선택하세요:", "請選擇存檔要複製到的位置："},
    // kLookingBackups
    {"Looking for backups...", "Buscando copias...", "Procurando cópias...", "Ricerca delle copie...",
     "Sicherungen werden gesucht...", "Recherche des copies...", "Wyszukiwanie kopii...", "バックアップを探しています...",
     "백업을 찾는 중...", "正在尋找備份..."},
    // kLookingUsb
    {"Looking for USB drives...", "Buscando unidades USB...", "Procurando unidades USB...",
     "Ricerca delle unità USB...", "USB-Laufwerke werden gesucht...", "Recherche des clés USB...",
     "Wyszukiwanie dysków USB...", "USB ドライブを探しています...", "USB 드라이브를 찾는 중...", "正在尋找 USB 磁碟機..."},
    // kNoBackups
    {"There are no backups on the console, nor in NFSMW Black Edition on the connected USB drives.",
     "No hay copias en la consola ni en NFSMW Black Edition de los USB conectados.",
     "Não há cópias no console nem em NFSMW Black Edition nos USBs conectados.",
     "Non ci sono copie sulla console né in NFSMW Black Edition sulle unità USB collegate.",
     "Es gibt keine Sicherungen auf der Konsole und keine in NFSMW Black Edition auf den angeschlossenen "
     "USB-Laufwerken.",
     "Il n'y a aucune copie sur la console ni dans NFSMW Black Edition sur les clés USB branchées.",
     "Brak kopii na konsoli i w NFSMW Black Edition na podłączonych dyskach USB.",
     "本体にも、接続された USB ドライブの NFSMW Black Edition にもバックアップがありません。",
     "본체에도, 연결된 USB 드라이브의 NFSMW Black Edition에도 백업이 없습니다.",
     "主機上與已連接 USB 磁碟的 NFSMW Black Edition 中都沒有備份。"},
    // kNoUsb
    {"No USB drive is connected (NTFS or exFAT).", "No hay ninguna unidad USB conectada (NTFS o exFAT).",
     "Nenhuma unidade USB conectada (NTFS ou exFAT).", "Nessuna unità USB collegata (NTFS o exFAT).",
     "Kein USB-Laufwerk angeschlossen (NTFS oder exFAT).", "Aucune clé USB branchée (NTFS ou exFAT).",
     "Nie podłączono dysku USB (NTFS lub exFAT).", "USB ドライブが接続されていません (NTFS または exFAT)。",
     "연결된 USB 드라이브가 없습니다 (NTFS 또는 exFAT).", "未連接 USB 磁碟機（NTFS 或 exFAT）。"},
    // kZipBad
    {"Not a valid .zip.", "No es un .zip válido.", "Não é um .zip válido.", "Non è un .zip valido.",
     "Keine gültige .zip-Datei.", "Ce n'est pas un .zip valide.", "To nie jest prawidłowy plik .zip.",
     "有効な .zip ではありません。", "올바른 .zip이 아닙니다.", "不是有效的 .zip。"},
    // kZipCompressed
    {"The backup is compressed (%s): the launcher only reads the uncompressed backups it makes itself.",
     "La copia está comprimida (%s): el lanzador solo lee las copias que hace él, sin comprimir.",
     "A cópia está compactada (%s): o iniciador só lê as cópias que ele mesmo faz, sem compactação.",
     "La copia è compressa (%s): il launcher legge solo le copie non compresse che crea da sé.",
     "Die Sicherung ist komprimiert (%s): Der Launcher liest nur die unkomprimierten Sicherungen, die er selbst "
     "erstellt.",
     "La copie est compressée (%s)" NB ": le lanceur ne lit que les copies non compressées qu'il crée lui-même.",
     "Kopia jest skompresowana (%s): program uruchamiający czyta tylko nieskompresowane kopie, które sam tworzy.",
     "バックアップが圧縮されています (%s)。ランチャーが読めるのは、自分で作った無圧縮のバックアップだけです。",
     "백업이 압축되어 있습니다 (%s). 런처는 직접 만든 비압축 백업만 읽을 수 있습니다.",
     "備份已壓縮（%s）：啟動器只能讀取它自己建立的未壓縮備份。"},
    // kZipDamaged
    {"The backup is damaged (%s doesn't match its CRC).", "La copia está dañada (%s no cuadra con su CRC).",
     "A cópia está danificada (%s não confere com seu CRC).", "La copia è danneggiata (%s non corrisponde al suo CRC).",
     "Die Sicherung ist beschädigt (%s passt nicht zu ihrer CRC).",
     "La copie est endommagée (%s ne correspond pas à son CRC).", "Kopia jest uszkodzona (%s nie zgadza się z sumą CRC).",
     "バックアップが破損しています (%s が CRC と一致しません)。", "백업이 손상되었습니다 (%s이(가) CRC와 일치하지 않음).",
     "備份已損毀（%s 與其 CRC 不符）。"},
    // kZipIntruder
    {"The backup has something that isn't a save (%s): it won't be restored.",
     "La copia tiene algo que no es una partida (%s): no se restaura.",
     "A cópia tem algo que não é um jogo salvo (%s): não será restaurada.",
     "La copia contiene qualcosa che non è un salvataggio (%s): non verrà ripristinata.",
     "Die Sicherung enthält etwas, das kein Spielstand ist (%s): Sie wird nicht wiederhergestellt.",
     "La copie contient quelque chose qui n'est pas une sauvegarde (%s)" NB ": elle ne sera pas restaurée.",
     "Kopia zawiera coś, co nie jest zapisem (%s): nie zostanie przywrócona.",
     "バックアップにセーブ以外のもの (%s) が含まれているため、復元しません。",
     "백업에 저장 데이터가 아닌 것(%s)이 있어 복원하지 않습니다.", "備份中有不是存檔的內容（%s）：不會還原。"},
    // kZipEmpty
    {"The backup has no saves.", "La copia no tiene partidas.", "A cópia não tem jogos salvos.",
     "La copia non contiene salvataggi.", "Die Sicherung enthält keine Spielstände.",
     "La copie ne contient aucune sauvegarde.", "Kopia nie zawiera zapisów.", "バックアップにセーブがありません。",
     "백업에 저장 데이터가 없습니다.", "備份中沒有存檔。"},
    // kNoSafety
    {"Couldn't keep a copy of the current saves, so nothing was touched.",
     "No se pudo guardar una copia de las partidas de ahora, así que no se ha tocado nada.",
     "Não foi possível guardar uma cópia dos jogos salvos atuais, então nada foi alterado.",
     "Impossibile conservare una copia dei salvataggi attuali, quindi non è stato toccato nulla.",
     "Es konnte keine Kopie der aktuellen Spielstände angelegt werden, daher wurde nichts verändert.",
     "Impossible de garder une copie des sauvegardes actuelles, donc rien n'a été touché.",
     "Nie udało się zachować kopii obecnych zapisów, więc niczego nie zmieniono.",
     "現在のセーブのコピーを保存できなかったため、何も変更していません。",
     "현재 저장 데이터의 사본을 보관할 수 없어 아무것도 변경하지 않았습니다.", "無法保留目前存檔的副本，因此沒有做任何變更。"},
    // kNoWrite
    {"Couldn't write %s.", "No se pudo escribir %s.", "Não foi possível gravar %s.", "Impossibile scrivere %s.",
     "%s konnte nicht geschrieben werden.", "Impossible d'écrire %s.", "Nie udało się zapisać %s.",
     "%s を書き込めませんでした。", "%s을(를) 쓸 수 없습니다.", "無法寫入 %s。"},
    // kNoReadFile
    {"Couldn't read %s.", "No se pudo leer %s.", "Não foi possível ler %s.", "Impossibile leggere %s.",
     "%s konnte nicht gelesen werden.", "Impossible de lire %s.", "Nie udało się odczytać %s.",
     "%s を読み取れませんでした。", "%s을(를) 읽을 수 없습니다.", "無法讀取 %s。"},
    // kRestored
    {"Restored from %s (%s). The previous saves are in copias\\%s.",
     "Restaurado desde %s (%s). Las partidas de antes están en copias\\%s.",
     "Restaurado de %s (%s). Os jogos salvos anteriores estão em copias\\%s.",
     "Ripristinato da %s (%s). I salvataggi precedenti sono in copias\\%s.",
     "Wiederhergestellt aus %s (%s). Die vorherigen Spielstände liegen in copias\\%s.",
     "Restauré depuis %s (%s). Les sauvegardes précédentes sont dans copias\\%s.",
     "Przywrócono z %s (%s). Poprzednie zapisy są w copias\\%s.",
     "%s (%s) から復元しました。以前のセーブは copias\\%s にあります。",
     "%s (%s)에서 복원했습니다. 이전 저장 데이터는 copias\\%s에 있습니다.",
     "已從 %s（%s）還原。先前的存檔在 copias\\%s。"},
    // kMadeConsole
    {"Backup made on the console: copias\\%s (%s).", "Copia hecha en la consola: copias\\%s (%s).",
     "Cópia feita no console: copias\\%s (%s).", "Copia creata sulla console: copias\\%s (%s).",
     "Sicherung auf der Konsole erstellt: copias\\%s (%s).", "Copie faite sur la console" NB ": copias\\%s (%s).",
     "Utworzono kopię na konsoli: copias\\%s (%s).", "本体にバックアップを作成しました: copias\\%s (%s)。",
     "본체에 백업을 만들었습니다: copias\\%s (%s).", "已在主機上建立備份：copias\\%s（%s）。"},
    // kMadeUsb
    {"Backup made in %s (%s).", "Copia hecha en %s (%s).", "Cópia feita em %s (%s).", "Copia creata in %s (%s).",
     "Sicherung erstellt in %s (%s).", "Copie faite dans %s (%s).", "Utworzono kopię w %s (%s).",
     "%s にバックアップを作成しました (%s)。", "%s에 백업을 만들었습니다 (%s).", "已在 %s 建立備份（%s）。"},
    // kNoSavesToCopy
    {"There are no saves to copy yet.", "Todavía no hay partidas que copiar.", "Ainda não há jogos salvos para copiar.",
     "Non ci sono ancora salvataggi da copiare.", "Es gibt noch keine Spielstände zum Kopieren.",
     "Il n'y a pas encore de sauvegardes à copier.", "Nie ma jeszcze zapisów do skopiowania.",
     "コピーするセーブはまだありません。", "아직 복사할 저장 데이터가 없습니다.", "尚無可複製的存檔。"},
    // kUsbFailed
    {"Couldn't write to the USB drive (%08X).", "No se pudo escribir en el USB (%08X).",
     "Não foi possível gravar no USB (%08X).", "Impossibile scrivere sull'unità USB (%08X).",
     "Auf das USB-Laufwerk konnte nicht geschrieben werden (%08X).", "Impossible d'écrire sur la clé USB (%08X).",
     "Nie udało się zapisać na dysku USB (%08X).", "USB ドライブに書き込めませんでした (%08X)。",
     "USB 드라이브에 쓸 수 없습니다 (%08X).", "無法寫入 USB 磁碟機（%08X）。"},
    // kConsole
    {"console", "consola", "console", "console", "Konsole", "console", "konsola", "本体", "본체", "主機"},
    // kProfilesFew: 2 to 4 (but 12 to 14), which only Polish tells from the rest
    {"%d profiles", "%d perfiles", "%d perfis", "%d profili", "%d Profile", "%d profils", "%d profile",
     "%d 個のプロフィール", "프로필 %d개", "%d 個設定檔"},
    // kUpscale
    {"Upscaling", "Escalado", "Escala", "Ridimensionamento", "Skalierung", "Mise à l'échelle", "Skalowanie",
     "アップスケーリング", "업스케일링", "放大方式"},
    // kUpscaleHelp
    {"How the picture is enlarged to the screen. AMD FSR 1.0 is sharper when the render resolution (the game's XBOX "
     "OPTIONS) is below the output's; sharpen only enlarges as usual and adds FSR's sharpening.",
     "Cómo se agranda la imagen a la pantalla. AMD FSR 1.0 da más nitidez si la resolución de render (XBOX OPTIONS del "
     "juego) es menor que la de salida; solo nitidez agranda como siempre y añade el afilado de FSR.",
     "Como a imagem é ampliada para a tela. O AMD FSR 1.0 é mais nítido quando a resolução de renderização (XBOX "
     "OPTIONS do jogo) é menor que a de saída; só nitidez amplia como sempre e adiciona a nitidez do FSR.",
     "Come l'immagine viene ingrandita sullo schermo. AMD FSR 1.0 è più nitido quando la risoluzione di rendering "
     "(XBOX OPTIONS del gioco) è inferiore a quella di uscita; solo nitidezza ingrandisce come sempre e aggiunge la "
     "nitidezza di FSR.",
     "Wie das Bild auf den Bildschirm vergrößert wird. AMD FSR 1.0 ist schärfer, wenn die Renderauflösung (XBOX OPTIONS "
     "im Spiel) unter der Ausgabeauflösung liegt; Nur Schärfen vergrößert wie gewohnt und fügt die Schärfung von FSR "
     "hinzu.",
     "Comment l'image est agrandie à l'écran. AMD FSR 1.0 est plus net quand la résolution de rendu (XBOX OPTIONS du "
     "jeu) est inférieure à celle de sortie" NB "; netteté seule agrandit comme d'habitude et ajoute l'accentuation de "
     "FSR.",
     "Jak obraz jest powiększany do ekranu. AMD FSR 1.0 jest ostrzejszy, gdy rozdzielczość renderowania (XBOX OPTIONS "
     "w grze) jest niższa niż wyjściowa; samo wyostrzanie powiększa jak zwykle i dodaje wyostrzanie FSR.",
     "画像を画面サイズに拡大する方法です。レンダー解像度 (ゲームの XBOX OPTIONS) が出力より低いとき、AMD FSR 1.0 "
     "の方が鮮明になります。シャープ化のみは通常どおり拡大し、FSR のシャープ化を加えます。",
     "이미지를 화면에 맞게 확대하는 방식입니다. 렌더 해상도(게임의 XBOX OPTIONS)가 출력보다 낮을 때 AMD FSR 1.0이 "
     "더 선명합니다. 선명화만은 평소대로 확대하고 FSR의 선명화를 더합니다.",
     "影像放大到螢幕的方式。當渲染解析度（遊戲的 XBOX OPTIONS）低於輸出解析度時，AMD FSR 1.0 會更清晰；僅銳利化"
     "則照常放大並加上 FSR 的銳利化。"},
    // kBilinear
    {"Bilinear (original)", "Bilineal (original)", "Bilinear (original)", "Bilineare (originale)",
     "Bilinear (original)", "Bilinéaire (d'origine)", "Dwuliniowe (oryginalne)", "バイリニア (標準)",
     "바이리니어 (기본)", "雙線性（原始）"},
    // kSharpenOnly
    {"Sharpen only", "Solo nitidez", "Só nitidez", "Solo nitidezza", "Nur Schärfen", "Netteté seule",
     "Tylko wyostrzanie", "シャープ化のみ", "선명화만", "僅銳利化"},
    // kFsrSharpness
    {"FSR sharpness", "Nitidez de FSR", "Nitidez do FSR", "Nitidezza FSR", "FSR-Schärfe", "Netteté FSR", "Ostrość FSR",
     "FSR のシャープネス", "FSR 선명도", "FSR 銳利度"},
    // kFsrSharpnessHelp
    {"How strongly FSR 1.0 (RCAS) sharpens the picture; sharpen only uses it too.",
     "Cuánto afila la imagen FSR 1.0 (RCAS); también vale para solo nitidez.",
     "Quanto o FSR 1.0 (RCAS) aumenta a nitidez da imagem; vale também para só nitidez.",
     "Quanto FSR 1.0 (RCAS) rende nitida l'immagine; vale anche per solo nitidezza.",
     "Wie stark FSR 1.0 (RCAS) das Bild schärft; gilt auch für Nur Schärfen.",
     "À quel point FSR 1.0 (RCAS) accentue l'image" NB "; vaut aussi pour netteté seule.",
     "Jak mocno FSR 1.0 (RCAS) wyostrza obraz; dotyczy też samego wyostrzania.",
     "FSR 1.0 (RCAS) で画像をどれだけシャープにするか。シャープ化のみにも使われます。",
     "FSR 1.0 (RCAS)이 이미지를 얼마나 선명하게 할지 정합니다. 선명화만에도 적용됩니다.",
     "FSR 1.0（RCAS）讓影像銳利的程度；也適用於僅銳利化。"},
    // kSharpMax
    {"Maximum", "Máxima", "Máxima", "Massima", "Maximal", "Maximale", "Maksymalna", "最大", "최대", "最強"},
    // kSharpHigh
    {"High (default)", "Alta (por defecto)", "Alta (padrão)", "Alta (predefinita)", "Hoch (Standard)",
     "Élevée (par défaut)", "Wysoka (domyślna)", "高 (既定)", "높음 (기본값)", "高（預設）"},
    // kSharpMedium
    {"Medium", "Media", "Média", "Media", "Mittel", "Moyenne", "Średnia", "中", "보통", "中"},
    // kSharpLow
    {"Low", "Baja", "Baixa", "Bassa", "Niedrig", "Faible", "Niska", "低", "낮음", "低"},
};

#undef NB
