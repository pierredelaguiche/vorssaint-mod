// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 zig~zag mod contributors

import Foundation

/// The full-screen guard's Settings text, in the Spaces order card.
struct FullscreenGuardStrings {
    /// The switch that runs the guard, and what it does.
    let enable: String
    let enableHint: String
    /// The option to guard the display under the pointer too.
    let pointerDisplay: String
    let pointerDisplayHint: String
    /// The option to keep each display's full-screen Space selected in Mission Control.
    let missionControl: String
    let missionControlHint: String
}

extension FeatureStrings {
    static func fullscreenGuard(_ language: AppLanguage) -> FullscreenGuardStrings {
        switch language {
        case .enUS: return FullscreenGuardStrings(
            enable: "Keep full screen on other displays",
            enableHint: "When you change Spaces on one display, the other displays stay on the full-screen app they were showing. The display under the pointer is left alone, so you can still leave full screen there.",
            pointerDisplay: "Guard the display under the pointer too",
            pointerDisplayHint: "Also keeps the display you are pointing at in full screen. Leaving full screen then needs the app’s own button or shortcut.",
            missionControl: "Keep full screen selected in Mission Control",
            missionControlHint: "Mission Control first selects each display’s desktop. This moves the selection back to the full-screen app on the display under the pointer and on each display you move to, so closing returns there, while a desktop thumbnail still opens the desktop. Uses the Move left/right a space shortcuts and needs Accessibility.")
        case .ptBR: return FullscreenGuardStrings(
            enable: "Manter tela cheia nos outros monitores",
            enableHint: "Quando você muda de Espaço em um monitor, os outros continuam no app em tela cheia que mostravam. O monitor sob o ponteiro não é afetado, para que você ainda possa sair da tela cheia nele.",
            pointerDisplay: "Proteger também o monitor sob o ponteiro",
            pointerDisplayHint: "Mantém em tela cheia também o monitor para onde você aponta. Para sair da tela cheia, use então o botão ou atalho do próprio app.",
            missionControl: "Manter a tela cheia selecionada no Mission Control",
            missionControlHint: "O Mission Control seleciona primeiro a mesa de cada monitor. Isto devolve a seleção ao app em tela cheia no monitor sob o ponteiro e em cada monitor para onde você vai, então fechar volta a ele, e uma miniatura de mesa ainda abre a mesa. Usa os atalhos Mover um Espaço à esquerda/direita e precisa de Acessibilidade.")
        case .es: return FullscreenGuardStrings(
            enable: "Mantener pantalla completa en otras pantallas",
            enableHint: "Cuando cambias de Espacio en una pantalla, las demás siguen en la app a pantalla completa que mostraban. La pantalla bajo el puntero no se toca, así que aún puedes salir de la pantalla completa en ella.",
            pointerDisplay: "Proteger también la pantalla bajo el puntero",
            pointerDisplayHint: "Mantiene también a pantalla completa la pantalla a la que apuntas. Para salir, usa el botón o el atajo de la propia app.",
            missionControl: "Mantener la pantalla completa seleccionada en Mission Control",
            missionControlHint: "Mission Control selecciona primero el escritorio de cada pantalla. Esto devuelve la selección a la app a pantalla completa en la pantalla bajo el puntero y en cada pantalla a la que vas, así que al cerrar vuelves a ella, y una miniatura de escritorio sigue abriendo el escritorio. Usa los atajos Mover un espacio a la izquierda/derecha y necesita Accesibilidad.")
        case .sk: return FullscreenGuardStrings(
            enable: "Zachovať celú obrazovku na iných displejoch",
            enableHint: "Keď zmeníte plochu na jednom displeji, ostatné displeje zostanú na aplikácii na celú obrazovku, ktorú zobrazovali. Displej pod ukazovateľom ostane nedotknutý, takže na ňom celú obrazovku stále môžete opustiť.",
            pointerDisplay: "Chrániť aj displej pod ukazovateľom",
            pointerDisplayHint: "Na celej obrazovke ponechá aj displej, na ktorý ukazujete. Celú obrazovku potom opustíte tlačidlom alebo skratkou samotnej aplikácie.",
            missionControl: "Ponechať celú obrazovku vybratú v Mission Control",
            missionControlHint: "Mission Control najprv vyberie plochu každého displeja. Toto vráti výber na aplikáciu na celú obrazovku na displeji pod ukazovateľom a na každom displeji, na ktorý prejdete, takže zatvorenie sa vráti k nej, a miniatúra plochy stále otvorí plochu. Používa skratky Presunúť o plochu doľava/doprava a potrebuje Prístupnosť.")
        case .de: return FullscreenGuardStrings(
            enable: "Vollbild auf anderen Displays behalten",
            enableHint: "Wenn du auf einem Display den Space wechselst, bleiben die anderen Displays bei der Vollbild-App, die sie zeigten. Das Display unter dem Zeiger bleibt unberührt, damit du dort weiterhin das Vollbild verlassen kannst.",
            pointerDisplay: "Auch das Display unter dem Zeiger schützen",
            pointerDisplayHint: "Hält auch das Display, auf das du zeigst, im Vollbild. Das Vollbild verlässt du dann mit der Taste oder dem Kurzbefehl der App selbst.",
            missionControl: "Vollbild in Mission Control ausgewählt lassen",
            missionControlHint: "Mission Control wählt zuerst den Schreibtisch jedes Displays. Dies setzt die Auswahl auf dem Display unter dem Zeiger und auf jedem Display, zu dem du wechselst, zurück auf die Vollbild-App, sodass Schließen dorthin zurückkehrt; eine Schreibtisch-Miniatur öffnet weiterhin den Schreibtisch. Nutzt die Kurzbefehle „Einen Space nach links/rechts“ und braucht Bedienungshilfen.")
        case .fr: return FullscreenGuardStrings(
            enable: "Garder le plein écran sur les autres écrans",
            enableHint: "Quand vous changez d’Espace sur un écran, les autres restent sur l’app en plein écran qu’ils affichaient. L’écran sous le pointeur n’est pas touché, pour que vous puissiez toujours y quitter le plein écran.",
            pointerDisplay: "Protéger aussi l’écran sous le pointeur",
            pointerDisplayHint: "Garde aussi en plein écran l’écran que vous pointez. Pour quitter le plein écran, utilisez alors le bouton ou le raccourci de l’app.",
            missionControl: "Garder le plein écran sélectionné dans Mission Control",
            missionControlHint: "Mission Control sélectionne d’abord le bureau de chaque écran. Ceci remet la sélection sur l’app en plein écran sur l’écran sous le pointeur et sur chaque écran où vous allez, donc fermer y revient, et une vignette de bureau ouvre toujours le bureau. Utilise les raccourcis Aller à l’Espace de gauche/droite et nécessite l’Accessibilité.")
        case .it: return FullscreenGuardStrings(
            enable: "Mantieni la schermata intera sugli altri monitor",
            enableHint: "Quando cambi Spazio su un monitor, gli altri restano sull’app a schermata intera che mostravano. Il monitor sotto il puntatore non viene toccato, così puoi ancora uscire dalla schermata intera lì.",
            pointerDisplay: "Proteggi anche il monitor sotto il puntatore",
            pointerDisplayHint: "Mantiene a schermata intera anche il monitor a cui punti. Per uscire, usa il pulsante o la scorciatoia dell’app stessa.",
            missionControl: "Mantieni selezionata la schermata intera in Mission Control",
            missionControlHint: "Mission Control seleziona prima la scrivania di ogni monitor. Questo riporta la selezione sull’app a schermata intera sul monitor sotto il puntatore e su ogni monitor in cui ti sposti, così chiudendo si torna lì, e una miniatura della scrivania apre ancora la scrivania. Usa le abbreviazioni Spostati di uno spazio a sinistra/destra e richiede Accessibilità.")
        case .ru: return FullscreenGuardStrings(
            enable: "Сохранять полноэкранный режим на других дисплеях",
            enableHint: "Когда вы меняете пространство на одном дисплее, другие остаются на приложении в полноэкранном режиме, которое показывали. Дисплей под указателем не затрагивается, чтобы на нём можно было выйти из полноэкранного режима.",
            pointerDisplay: "Защищать и дисплей под указателем",
            pointerDisplayHint: "Сохраняет полноэкранный режим и на дисплее, на который вы указываете. Выйти из него можно кнопкой или сочетанием клавиш самого приложения.",
            missionControl: "Оставлять полноэкранный режим выбранным в Mission Control",
            missionControlHint: "Mission Control сначала выбирает рабочий стол каждого дисплея. Эта функция возвращает выбор на полноэкранное приложение на дисплее под указателем и на каждом дисплее, куда вы переходите, поэтому закрытие возвращает к нему, а миниатюра рабочего стола по-прежнему открывает рабочий стол. Использует сочетания «Перейти на пространство влево/вправо» и требует Универсального доступа.")
        case .tr: return FullscreenGuardStrings(
            enable: "Diğer ekranlarda tam ekranı koru",
            enableHint: "Bir ekranda alan değiştirdiğinizde diğer ekranlar gösterdikleri tam ekran uygulamada kalır. İmlecin altındaki ekrana dokunulmaz, böylece orada tam ekrandan yine çıkabilirsiniz.",
            pointerDisplay: "İmlecin altındaki ekranı da koru",
            pointerDisplayHint: "İşaret ettiğiniz ekranı da tam ekranda tutar. Tam ekrandan çıkmak için uygulamanın kendi düğmesini veya kısayolunu kullanın.",
            missionControl: "Mission Control’de tam ekranı seçili tut",
            missionControlHint: "Mission Control önce her ekranın masaüstünü seçer. Bu, seçimi işaretçinin altındaki ekranda ve geçtiğiniz her ekranda tam ekran uygulamaya geri alır; böylece kapatınca oraya dönülür, masaüstü küçük resmi ise yine masaüstünü açar. Bir alana sola/sağa git kısayollarını kullanır ve Erişilebilirlik gerektirir.")
        case .ja: return FullscreenGuardStrings(
            enable: "ほかのディスプレイのフルスクリーンを維持",
            enableHint: "あるディスプレイで操作スペースを切り替えても、ほかのディスプレイは表示していたフルスクリーンのアプリのままになります。ポインタのあるディスプレイは対象外なので、そこではフルスクリーンを終了できます。",
            pointerDisplay: "ポインタのあるディスプレイも保護",
            pointerDisplayHint: "ポインタのあるディスプレイもフルスクリーンのまま保ちます。終了するにはアプリ自身のボタンかショートカットを使います。",
            missionControl: "Mission Controlでフルスクリーンを選択したままにする",
            missionControlHint: "Mission Controlは最初に各ディスプレイのデスクトップを選択します。この設定は、ポインタのあるディスプレイと移動先の各ディスプレイで選択をフルスクリーンのアプリに戻すため、閉じるとそこに戻ります。デスクトップのサムネールでは引き続きデスクトップが開きます。「左/右の操作スペースに移動」ショートカットを使い、アクセシビリティが必要です。")
        case .ko: return FullscreenGuardStrings(
            enable: "다른 디스플레이의 전체 화면 유지",
            enableHint: "한 디스플레이에서 Space를 바꿔도 다른 디스플레이는 보여 주던 전체 화면 앱에 그대로 머뭅니다. 포인터가 있는 디스플레이는 건드리지 않으므로 그곳에서는 전체 화면을 끝낼 수 있습니다.",
            pointerDisplay: "포인터가 있는 디스플레이도 보호",
            pointerDisplayHint: "포인터가 가리키는 디스플레이도 전체 화면으로 유지합니다. 전체 화면을 끝내려면 앱의 버튼이나 단축키를 사용하세요.",
            missionControl: "Mission Control에서 전체 화면을 선택된 상태로 유지",
            missionControlHint: "Mission Control은 먼저 각 디스플레이의 데스크탑을 선택합니다. 이 옵션은 포인터 아래 디스플레이와 이동하는 각 디스플레이에서 선택을 전체 화면 앱으로 되돌리므로 닫으면 그곳으로 돌아가고, 데스크탑 썸네일은 여전히 데스크탑을 엽니다. 왼쪽/오른쪽 스페이스로 이동 단축키를 사용하며 손쉬운 사용 권한이 필요합니다.")
        case .uk: return FullscreenGuardStrings(
            enable: "Зберігати повноекранний режим на інших дисплеях",
            enableHint: "Коли ви змінюєте простір на одному дисплеї, інші лишаються на програмі в повноекранному режимі, яку показували. Дисплей під вказівником не зачіпається, тож на ньому можна вийти з повноекранного режиму.",
            pointerDisplay: "Захищати й дисплей під вказівником",
            pointerDisplayHint: "Зберігає повноекранний режим і на дисплеї, на який ви вказуєте. Вийти з нього можна кнопкою або скороченням самої програми.",
            missionControl: "Залишати повноекранний режим вибраним у Mission Control",
            missionControlHint: "Mission Control спочатку вибирає робочий стіл кожного дисплея. Ця функція повертає вибір на повноекранну програму на дисплеї під вказівником і на кожному дисплеї, куди ви переходите, тож закриття повертає до неї, а мініатюра робочого стола й далі відкриває робочий стіл. Використовує скорочення «Перейти на простір ліворуч/праворуч» і потребує Доступності.")
        case .zhHans: return FullscreenGuardStrings(
            enable: "在其他显示器上保持全屏",
            enableHint: "在一台显示器上切换空间时，其他显示器会停留在原先显示的全屏应用上。指针所在的显示器不受影响，因此你仍可在那里退出全屏。",
            pointerDisplay: "也保护指针所在的显示器",
            pointerDisplayHint: "指针所在的显示器也会保持全屏。届时请用应用自己的按钮或快捷键退出全屏。",
            missionControl: "在调度中心中保持选中全屏",
            missionControlHint: "调度中心会先选中每个显示器的桌面。此选项会在指针所在的显示器以及你移到的每个显示器上把选择改回全屏应用，因此关闭时会回到那里，而桌面缩略图仍会打开桌面。使用“向左/向右移动一个空间”快捷键，需要辅助功能权限。")
        case .zhTW: return FullscreenGuardStrings(
            enable: "在其他顯示器上保持全螢幕",
            enableHint: "在一台顯示器上切換空間時，其他顯示器會停留在原本顯示的全螢幕 App 上。指標所在的顯示器不受影響，因此你仍可在那裡結束全螢幕。",
            pointerDisplay: "也保護指標所在的顯示器",
            pointerDisplayHint: "指標所在的顯示器也會保持全螢幕。屆時請用 App 本身的按鈕或快速鍵結束全螢幕。",
            missionControl: "在「指揮中心」中保持選取全螢幕",
            missionControlHint: "「指揮中心」會先選取每個顯示器的桌面。此選項會在指標所在的顯示器及你移到的每個顯示器上，把選取改回全螢幕 App，因此關閉時會回到那裡，而桌面縮覽圖仍會打開桌面。使用「向左／向右移動一個空間」快速鍵，需要輔助使用權限。")
        case .zhHK: return FullscreenGuardStrings(
            enable: "喺其他顯示器保持全螢幕",
            enableHint: "喺一部顯示器切換空間時，其他顯示器會留喺原本顯示緊嘅全螢幕 App。指標所在嘅顯示器唔受影響，所以你仍然可以喺嗰度結束全螢幕。",
            pointerDisplay: "連指標所在嘅顯示器都保護",
            pointerDisplayHint: "指標所在嘅顯示器都會保持全螢幕。到時請用 App 本身嘅按鈕或快速鍵結束全螢幕。",
            missionControl: "在「指揮中心」中保持選取全螢幕",
            missionControlHint: "「指揮中心」會先選取每個顯示器的桌面。此選項會在指標所在的顯示器及你移到的每個顯示器上，把選取改回全螢幕 App，因此關閉時會回到那裡，而桌面縮圖仍會打開桌面。使用「向左／向右移動一個空間」快速鍵，需要輔助使用權限。")
        case .nl: return FullscreenGuardStrings(
            enable: "Schermvullende weergave op andere schermen behouden",
            enableHint: "Als je op één scherm van space wisselt, blijven de andere schermen bij de schermvullende app die ze toonden. Het scherm onder de aanwijzer wordt met rust gelaten, zodat je de schermvullende weergave daar nog steeds kunt verlaten.",
            pointerDisplay: "Ook het scherm onder de aanwijzer beschermen",
            pointerDisplayHint: "Houdt ook het scherm waarnaar je wijst schermvullend. Om de schermvullende weergave te verlaten gebruik je dan de knop of toetscombinatie van de app zelf.",
            missionControl: "Schermvullende app geselecteerd houden in Mission Control",
            missionControlHint: "Mission Control selecteert eerst het bureaublad van elk scherm. Deze optie zet de selectie terug op de schermvullende app op het scherm onder de aanwijzer en op elk scherm waar je naartoe gaat. Bij het sluiten kom je dus daar terug, terwijl een bureaubladminiatuur nog steeds het bureaublad opent. Gebruikt de toetscombinaties om een space naar links of rechts te gaan en vereist Toegankelijkheid.")
        case .cs: return FullscreenGuardStrings(
            enable: "Zachovat celou obrazovku na ostatních monitorech",
            enableHint: "Když na jednom monitoru přepnete plochu, ostatní monitory zůstanou u aplikace na celé obrazovce, kterou zobrazovaly. Monitor pod ukazatelem se nemění, takže na něm můžete celou obrazovku dál ukončit.",
            pointerDisplay: "Chránit i monitor pod ukazatelem",
            pointerDisplayHint: "Na celé obrazovce udrží i monitor, na který ukazujete. K ukončení celé obrazovky pak použijte tlačítko nebo zkratku samotné aplikace.",
            missionControl: "Ponechat v Mission Control vybranou celou obrazovku",
            missionControlHint: "Mission Control nejprve vybere plochu každého monitoru. Tato volba vrátí výběr na aplikaci na celé obrazovce na monitoru pod ukazatelem a na každém monitoru, na který přejdete. Po zavření se tak vrátíte k ní, zatímco miniatura plochy dál otevře plochu. Používá zkratky pro přesun o plochu doleva a doprava a vyžaduje Zpřístupnění.")
        case .ca: return FullscreenGuardStrings(
            enable: "Mantén la pantalla completa a les altres pantalles",
            enableHint: "Quan canvies d’espai en una pantalla, les altres es queden a l’app a pantalla completa que mostraven. La pantalla sota el punter no es toca, de manera que encara hi pots sortir de la pantalla completa.",
            pointerDisplay: "Protegeix també la pantalla sota el punter",
            pointerDisplayHint: "També manté a pantalla completa la pantalla on tens el punter. Per sortir de la pantalla completa, fes servir llavors el botó o la drecera de la mateixa app.",
            missionControl: "Mantén seleccionada la pantalla completa a Mission Control",
            missionControlHint: "Mission Control selecciona primer l’escriptori de cada pantalla. Aquesta opció torna la selecció a l’app a pantalla completa a la pantalla sota el punter i a cada pantalla on vas. Així, en tancar-lo hi tornes, mentre que la miniatura d’un escriptori encara obre l’escriptori. Fa servir les dreceres per moure’s un espai a l’esquerra o a la dreta i necessita Accessibilitat.")
        }
    }
}
