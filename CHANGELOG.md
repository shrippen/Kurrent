# Changelog

## [Unreleased]

### English

#### New
- The inspector beside the list also shows a task's meeting link with "Open / Join", its assignees and "Open map".
- Task rows and cards in the list, the board and the Agenda (day and week) can be reached with Tab and opened with Enter, and a screen reader reads their title, due date, state and priority. E, X, T and Delete act on the card the keyboard is on or you clicked last; in the Agenda T stays the day view.
- Quick Add understands written dates: "in 3 days", "in 2 weeks", "12/24" or "24.12.", in the order your system writes dates. A tooltip at the field names the day before you press Enter; in doubt ("Version 2.1") the number stays in the title.
- Quick Add understands repetitions: "every day", "every Monday", "every month", "every year". The editor shows them under "Repeat". What has no such rule ("every 2 weeks", "every Monday until …") stays in the title.
- Once a day, after 8:00 or the hour you choose, a notification says how many tasks are due today and overdue. Settings → Notifications → "Morning summary" switches it off; quiet hours and events delay it.
- The widget from the release tarball says when a newer release exists. It fetches a small file at most once a day, sends nothing about you, and can be switched off under General; widgets from the KDE Store, from distributions and from source never ask.
- Command palette: Ctrl+K opens one field in every view that adds a task and finds open ones while you type. It shows what Quick Add recognised and says when the task already exists; j/k, x, t, e and Enter act on the results.
- Layout "Focus": one column instead of the sidebar and the views, with a line that adds and searches, your projects as chips and the sections Now, Soon and Someday. Choose it under General → Layout; Classic stays the default and looks as before.

#### Improved
- The terminal program and the entries in KRunner now speak your language instead of English only.
- Without a task list every view shows a card that says what is missing and how to add one, with a button that opens Merkuro or KOrganizer.

#### Fixed
- The dialog for a task changed in two places at once was in English only and wrote dates in English form. It now speaks your language, dates included.
- The panel tooltip ("3 due today") and the bar for several selected tasks were in English in every language.
- Terminal program: Chinese, Japanese and Korean characters counted as one column instead of two, so long titles broke the lines.
- With several widgets, or right after start, shared settings could fall back to their defaults; a switched-off option could come back on.
- Reminders and the test notification name Kurrent as their sender; without it Plasma did not show them.
- Saving a task in the full editor keeps its reminder when it was opened from the list, and a reminder or repetition the editor cannot set itself ("30 minutes before", "every other week"). The editor shows such a repetition as "Custom rule".
- Conflict dialog: "New" opened an empty editor, and a "Mine" chosen for another field was lost when it was cancelled. The choices are saved first now, then the editor opens with the task as it is.
- After a conflict in which only "New" was chosen, a task no longer stays marked as saving, where it ignored later changes from outside.
- "Completed" in the full editor ended a repeating task. It now moves on to its next date, as in the list.
- A task changed in Kurrent and elsewhere at the same time keeps both changes. Before, the change from elsewhere was overwritten without a word, or your own were lost beside the one the dialog asked about. It now asks only where both changed the same field differently.

### Deutsch

#### Neu
- Der Inspektor neben der Liste zeigt auch den Meeting-Link einer Aufgabe mit „Öffnen / Beitreten“, die Zuständigen und „Karte öffnen“.
- Aufgabenzeilen und Karten in Liste, Board und Agenda (Tag und Woche) sind mit Tab erreichbar und öffnen sich mit Enter; ein Screenreader liest Titel, Fälligkeit, Zustand und Priorität vor. E, X, T und Entf treffen die Karte, auf der die Tastatur steht oder die du zuletzt angeklickt hast; in der Agenda bleibt T die Tagesansicht.
- Die Schnelleingabe versteht geschriebene Daten: „in 3 Tagen“, „in 2 Wochen“, „24.12.“, so wie dein System Daten schreibt. Ein Tooltip am Feld nennt den Tag, bevor du Enter drückst; im Zweifel („Version 2.1“) bleibt die Zahl im Titel.
- Die Schnelleingabe versteht Wiederholungen: „jeden Tag“, „jeden Montag“, „jeden Monat“, „jedes Jahr“. Der Editor zeigt sie unter „Wiederholung“. Was keine solche Regel ist („alle 2 Wochen“, „jeden Montag bis …“), bleibt im Titel.
- Einmal am Tag, ab 8:00 oder der Uhrzeit deiner Wahl, sagt eine Benachrichtigung, wie viele Aufgaben heute fällig und wie viele überfällig sind. Einstellungen → Benachrichtigungen → „Morgen-Zusammenfassung“ schaltet sie ab; Ruhezeiten und Termine verschieben sie.
- Das Widget aus dem Release-Paket meldet, wenn es eine neuere Version gibt. Es ruft dazu höchstens einmal am Tag eine kleine Datei ab, sendet nichts über dich und lässt sich unter „Allgemein“ abschalten; Widgets aus dem KDE Store, aus Distributionen und aus dem Quelltext fragen nie.
- Befehlspalette: Strg+K öffnet in jeder Ansicht ein Feld, das eine Aufgabe anlegt und beim Tippen offene findet. Es zeigt, was die Schnelleingabe erkannt hat, und sagt, wenn es die Aufgabe schon gibt; j/k, x, t, e und Enter wirken auf die Treffer.
- Aufbau „Fokus“: eine Spalte statt Seitenleiste und Ansichten, mit einer Zeile zum Anlegen und Suchen, deinen Projekten als Chips und den Abschnitten Jetzt, Bald und Irgendwann. Wählbar unter Allgemein → Aufbau; Klassisch bleibt Standard und sieht aus wie bisher.

#### Verbessert
- Das Terminalprogramm und die Einträge in KRunner sprechen jetzt deine Sprache statt nur Englisch.
- Ohne Aufgabenliste zeigt jede Ansicht eine Karte, die sagt, was fehlt und wie du eine anlegst, mit einem Knopf, der Merkuro oder KOrganizer öffnet.

#### Behoben
- Der Dialog für eine gleichzeitig an zwei Stellen geänderte Aufgabe war nur englisch und schrieb Daten in englischer Form. Er spricht jetzt deine Sprache, auch bei Datumsangaben.
- Der Tooltip in der Leiste („3 heute fällig“) und die Leiste für mehrere ausgewählte Aufgaben waren in jeder Sprache englisch.
- Terminalprogramm: Chinesische, japanische und koreanische Zeichen zählten als eine Spalte statt als zwei, lange Titel brachen darum die Zeilen um.
- Bei mehreren Widgets oder kurz nach dem Start konnten gemeinsame Einstellungen auf den Standard zurückfallen; Abgeschaltetes konnte wieder an sein.
- Erinnerungen und die Testmeldung nennen Kurrent als Absender; ohne das zeigte Plasma sie nicht.
- Der große Editor behält beim Speichern die Erinnerung, auch wenn die Aufgabe aus der Liste geöffnet wurde, und ebenso Erinnerungen und Wiederholungen, die er selbst nicht einstellen kann („30 Minuten vorher“, „alle zwei Wochen“). Eine solche Wiederholung zeigt er als „Eigene Regel“.
- Konfliktdialog: „Neu“ öffnete einen leeren Editor, und ein für ein anderes Feld gewähltes „Meine“ ging beim Abbrechen verloren. Jetzt wird die Auswahl zuerst gespeichert, dann öffnet der Editor die Aufgabe, wie sie ist.
- Nach einem Konflikt, in dem nur „Neu“ gewählt wurde, bleibt eine Aufgabe nicht mehr auf „wird gespeichert“ stehen; sie überging dann spätere Änderungen von außen.
- „Erledigt“ im großen Editor beendete eine wiederkehrende Aufgabe. Sie rückt jetzt zum nächsten Termin weiter, wie in der Liste.
- Eine Aufgabe, die zugleich in Kurrent und woanders geändert wurde, behält beide Änderungen. Bisher überschrieb Kurrent die fremde stillschweigend, oder deine übrigen gingen neben der verloren, nach der der Dialog fragte. Er fragt jetzt nur noch, wo beide dasselbe Feld verschieden geändert haben.

## [0.9.0] — 2026-11-19

### English

With a few hundred tasks the widget opens in about half a second instead of up to ten, and a search no longer holds it up. A task that cannot be saved now says so.

#### Improved
- Opening the widget the first time and searching froze it for seconds with a few hundred tasks: each task row looked up its icons in the icon theme, also the hidden ones, uncached. Measured with 249 tasks in the list: opening took 8–10 s of work, now about 0.5 s; a search took 6–11 s, now 0.1–0.3 s. It looks the same.
- Task lists that are whole calendars (tasks and events) load faster: Kurrent now fetches only the tasks instead of every event with them. With 529 tasks among 7,506 entries: about 1 s of work at start, now about 0.2 s.
- The calendar events for the Agenda and for holding back reminders during events are fetched again only when an event changed or the day did, no longer all of them every 5 minutes (about 1 s of work each time with 7,500 events).
- Lists and the editor build with less work: a task row creates its "Reschedule" menu, a date field its calendar, only when you open it, and the view tiles change their figures without being rebuilt.
- A task created in the editor shows in the list at once, marked as syncing, as one from the quick entry does, instead of only after Akonadi reports it.

#### Fixed
- When saving, deleting or moving a task failed, nothing told you; the change just went back. The error now shows as a message at the bottom right of every view.
- When the sidebar had less room than its sections wanted, it could end a few pixels above its footer. It now fills the column.

All changes: https://github.com/shrippen/Kurrent/compare/v0.8.1...v0.9.0

### Deutsch

Mit einigen hundert Aufgaben öffnet das Widget in etwa einer halben Sekunde statt in bis zu zehn, und eine Suche hält es nicht mehr auf. Lässt sich eine Aufgabe nicht speichern, sagt es das jetzt.

#### Verbessert
- Das erste Öffnen und die Suche ließen das Widget bei einigen hundert Aufgaben sekundenlang stehen: Jede Aufgabenzeile suchte ihre Symbole im Symbolthema, auch die versteckten, ohne Cache. Gemessen mit 249 Aufgaben in der Liste: Öffnen kostete 8–10 s Arbeit, jetzt etwa 0,5 s; eine Suche 6–11 s, jetzt 0,1–0,3 s. Es sieht gleich aus.
- Aufgabenlisten, die ganze Kalender sind (Aufgaben und Termine), laden schneller: Kurrent holt jetzt nur die Aufgaben statt jedes Termins mit. Bei 529 Aufgaben unter 7.506 Einträgen: etwa 1 s Arbeit beim Start, jetzt etwa 0,2 s.
- Die Termine für die Agenda und für das Zurückhalten von Erinnerungen während eines Termins werden nur noch neu geholt, wenn sich ein Termin oder der Tag geändert hat, nicht mehr alle 5 Minuten alle (bei 7.500 Terminen jedes Mal etwa 1 s Arbeit).
- Listen und Editor bauen sich mit weniger Arbeit auf: Eine Aufgabenzeile legt ihr Menü „Verschieben“, ein Datumsfeld seinen Kalender erst an, wenn man es öffnet, und die Ansichtskacheln ändern ihre Zahlen, ohne neu gebaut zu werden.
- Eine im Editor angelegte Aufgabe steht sofort in der Liste, als „wird synchronisiert“ markiert, wie eine aus der Schnelleingabe, statt erst, wenn Akonadi sie meldet.

#### Behoben
- Schlug das Speichern, Löschen oder Verschieben einer Aufgabe fehl, sagte nichts etwas; die Änderung ging nur zurück. Der Fehler erscheint jetzt als Meldung unten rechts in jeder Ansicht.
- Hatte die Seitenleiste weniger Platz, als ihre Abschnitte wollten, endete sie einige Pixel über ihrer Fußzeile. Jetzt füllt sie die Spalte.

## [0.8.1] — 2026-11-10

### English

The installer no longer leaves Plasma without a desktop and panel when it restarts it.

#### Fixed
- After an install, Plasma could be left without a desktop and panel: the installer started the new plasmashell while the old one was still quitting, which is slow after a Qt update. It now waits until the old one is gone and restarts it through systemd where available.

All changes: https://github.com/shrippen/Kurrent/compare/v0.8.0...v0.8.1

### Deutsch

Der Installer lässt Plasma beim Neustart nicht mehr ohne Desktop und Leiste zurück.

#### Behoben
- Nach einer Installation konnte Plasma ohne Desktop und Leiste dastehen: Der Installer startete die neue plasmashell, während die alte noch beendet wurde, was nach einem Qt-Update dauert. Jetzt wartet er, bis die alte weg ist, und startet sie, wo vorhanden, über systemd neu.

## [0.8.0] — 2026-11-10

### English

Kurrent now has the widget id `io.github.shrippen.Kurrent`, like the other shrippen widgets; the installer moves placed widgets and their settings to it.

#### Note
- The widget id is now `io.github.shrippen.Kurrent` (was `com.github.shrippen.kurrent`). The installer replaces placed Kurrent widgets with the new one in the same place, with their settings and shortcut, and then removes the old package; settings move to `~/.config/io.github.shrippen.Kurrent/`. If Plasma is not running during the install, the old widgets keep working until the next install.

All changes: https://github.com/shrippen/Kurrent/compare/v0.7.0...v0.8.0

### Deutsch

Kurrent hat jetzt die Widget-Id `io.github.shrippen.Kurrent`, wie die anderen shrippen-Widgets; der Installer zieht platzierte Widgets und ihre Einstellungen um.

#### Hinweis
- Die Widget-Id ist jetzt `io.github.shrippen.Kurrent` (vorher `com.github.shrippen.kurrent`). Der Installer ersetzt platzierte Kurrent-Widgets an derselben Stelle durch das neue, mit Einstellungen und Kurzbefehl, und entfernt danach das alte Paket; die Einstellungen ziehen nach `~/.config/io.github.shrippen.Kurrent/` um. Läuft Plasma beim Installieren nicht, arbeiten die alten Widgets bis zur nächsten Installation weiter.

## [0.7.0] — 2026-11-10

### English

An occurrence of a recurring task can now get a time of its own: drag it in the Day view and it becomes a task of its own, with a clear warning and a question first. Agenda titles no longer break mid-word, and the editor takes dates and times in every language.

#### New
- Agenda, Day view: dragging an occurrence of a recurring task to another time, or changing its length, makes it a task of its own at that time (like KOrganizer's "Dissociate"); the series goes on with its next occurrence. Before, only the day moved. While dragging, the drop place shows in the warning colour marked "Detach" when that will happen, and Kurrent asks before it detaches; one undo brings both back.

#### Improved
- Error messages, reminders, the global shortcuts and the list's group heads ("No location", "Inbox", status names) are translated into all five languages; they were English.

#### Fixed
- Agenda: titles in narrow columns no longer break mid-word ("Wochenplanun/g"); a word too long for the column ends in "…", and the tooltip shows the whole title.
- Editor: dates and times can be entered and saved in every language. With Persian, Arabic, Bengali, Nepali, Burmese or Tibetan digits the date field stayed empty and saving removed the date; Korean, Hungarian and Bulgarian dates (trailing "." or "г.") and Low German times ("Kl.") could not be saved. The fields now hold Western digits in your locale's order, and typed native digits count.
- Editor: when a date or time cannot be saved (31.02., 25:00), the editor says so and shows the expected format; before, Save did nothing.
- Editor: the calendar button opens the date picker at the date in the field; it always showed today.

All changes: https://github.com/shrippen/Kurrent/compare/v0.6.0...v0.7.0

### Deutsch

Ein Vorkommen einer wiederkehrenden Aufgabe kann jetzt eine eigene Uhrzeit bekommen: In der Tagesansicht gezogen, wird es eine eigene Aufgabe, mit deutlichem Hinweis und Rückfrage vorher. Titel in der Agenda brechen nicht mehr mitten im Wort um, und der Editor nimmt Datum und Uhrzeit in jeder Sprache an.

#### Neu
- Agenda, Tag: Ein Vorkommen einer wiederkehrenden Aufgabe, das auf eine andere Uhrzeit gezogen oder in der Länge geändert wird, wird zu einer eigenen Aufgabe zu dieser Zeit (wie „Vorkommen lösen“ in KOrganizer); die Serie geht mit dem nächsten Vorkommen weiter. Vorher verschob sich nur der Tag. Beim Ziehen zeigt der Ablageplatz in der Warnfarbe „Ablösen“, wenn das passiert, und Kurrent fragt vor dem Ablösen nach; ein Rückgängig nimmt beides zurück.

#### Verbessert
- Fehlermeldungen, Erinnerungen, die globalen Kurzbefehle und die Gruppenköpfe der Liste („Ohne Ort“, „Posteingang“, Status) sind in alle fünf Sprachen übersetzt; sie waren englisch.

#### Behoben
- Agenda: Titel in schmalen Spalten brechen nicht mehr mitten im Wort um („Wochenplanun/g“); ein Wort, das nicht in die Spalte passt, endet mit „…“, der Tooltip zeigt den ganzen Titel.
- Editor: Datum und Uhrzeit lassen sich in jeder Sprache eingeben und speichern. Mit persischen, arabischen, bengalischen, nepalesischen, birmanischen oder tibetischen Ziffern blieb das Datumsfeld leer, und Speichern löschte das Datum; koreanische, ungarische und bulgarische Daten (Punkt oder „г.“ am Ende) und plattdeutsche Uhrzeiten („Kl.“) ließen sich nicht speichern. Die Felder zeigen jetzt westliche Ziffern in der Reihenfolge der Locale, getippte eigene Ziffern zählen mit.
- Editor: Lässt sich ein Datum oder eine Uhrzeit nicht speichern (31.02., 25:00), sagt der Editor das und nennt das erwartete Format; vorher tat Speichern nichts.
- Editor: Der Kalender-Knopf öffnet die Datumswahl beim Datum im Feld; sie zeigte immer den heutigen Tag.

## [0.6.0] — 2026-11-10

### English

Recurring tasks join the Agenda: drag them to another day like any other task. Dates now read in your language's order, large task lists react almost twice as fast, and the terminal client comes with the download.

#### New
- Agenda, Week and Month: recurring tasks can be dragged to another day too, and "All to today" takes them along. Only this occurrence moves; the series keeps its rule, and when you check the task off, the next occurrence follows the original day. The inspector's Today, Tomorrow and Next week and the Day view do the same for a recurring task; its time of day stays the series' time.

#### Improved
- `kurrent-tui` now comes with the prebuilt download, so the one-line installer sets it up too; before, only source builds had it.
- The undo button's tooltip ("Undo edit of …") is translated into all five languages; it was always English.
- Large task lists react faster: rebuilding the list after a view switch, a filter or a search takes about half as long, and the sidebar counts no longer hold up the interface.

#### Fixed
- "All to today" is one undo step: undo brings back every task it moved; before, only the last one came back.
- A list could keep showing an old view or an old search: a change made while the list was still being rebuilt was dropped, and the busy indicator stayed on.
- Recurring tasks: checking off an all-day series could put the next occurrence on the wrong day around a change to or from daylight saving time, and a series edited in KOrganizer could stay on the occurrence you had just checked off. Undo restores a series' dates correctly.
- Dates follow your language's order: the Agenda, calendar, heatmap, inspector and the terminal client wrote every date in German order, so English read "Thursday, 29. October" and Japanese "木曜日, 29. 10月"; now "Thursday, October 29" and "10月29日木曜日". Month headings use the month's own name (Russian "октябрь 2026 г.", not "октября"), and short dates put the weekday where your language does.
- Editor: with a date format that writes days or months with one digit (English US, for example), a due or start date such as 11/7/2026 turned into "11/72/026", and with a 12-hour clock 9:05 PM turned into "90:5"; the task could not be saved, and a time after 10 PM came back as morning. Date fields now use two digits per field, and time fields use the 24-hour clock (9:05 PM is 21:05), because they cannot keep AM and PM.

All changes: https://github.com/shrippen/Kurrent/compare/v0.5.0...v0.6.0

### Deutsch

Wiederkehrende Aufgaben gehören jetzt zur Agenda: Du ziehst sie wie jede andere Aufgabe auf einen anderen Tag. Daten stehen in der Reihenfolge deiner Sprache, große Aufgabenlisten reagieren fast doppelt so schnell, und der Terminal-Client ist im Download dabei.

#### Neu
- Agenda, Woche und Monat: Auch wiederkehrende Aufgaben lassen sich auf einen anderen Tag ziehen, und „Alle auf heute“ nimmt sie mit. Verschoben wird nur dieses Vorkommen; die Serie behält ihre Regel, und beim Abhaken richtet sich das nächste Vorkommen nach dem ursprünglichen Tag. „Heute“, „Morgen“ und „Nächste Woche“ im Inspektor und die Tagesansicht machen es bei wiederkehrenden Aufgaben genauso; die Uhrzeit bleibt die der Serie.

#### Verbessert
- `kurrent-tui` ist jetzt im fertigen Download enthalten, der Einzeiler installiert ihn also mit; vorher hatten ihn nur Quellbuilds.
- Der Tooltip des Rückgängig-Knopfs („Bearbeiten von … rückgängig machen“) ist in alle fünf Sprachen übersetzt; er war immer Englisch.
- Große Aufgabenlisten reagieren schneller: Nach einem Ansichtswechsel, einem Filter oder einer Suche ist die Liste in etwa der halben Zeit neu aufgebaut, und die Zähler in der Seitenleiste halten die Oberfläche nicht mehr auf.

#### Behoben
- „Alle auf heute“ ist ein Rückgängig-Schritt: Rückgängig holt jede verschobene Aufgabe zurück; vorher kam nur die letzte zurück.
- Eine Liste konnte eine alte Ansicht oder eine alte Suche weiter zeigen: Eine Änderung, die kam, während die Liste noch neu aufgebaut wurde, ging verloren, und die Ladeanzeige blieb an.
- Wiederkehrende Aufgaben: Beim Abhaken einer ganztägigen Serie konnte das nächste Vorkommen um die Zeitumstellung herum auf dem falschen Tag landen, und eine in KOrganizer bearbeitete Serie konnte auf dem gerade abgehakten Vorkommen stehen bleiben. Rückgängig stellt die Daten einer Serie richtig wieder her.
- Datumsangaben folgen der Reihenfolge deiner Sprache: Agenda, Kalender, Heatmap, Inspektor und Terminal-Client schrieben jedes Datum in deutscher Reihenfolge, auf Englisch also „Thursday, 29. October“ und auf Japanisch „木曜日, 29. 10月“; jetzt „Thursday, October 29“ und „10月29日木曜日“. Monatsüberschriften nehmen die Grundform des Monats (russisch „октябрь 2026 г.“, nicht „октября“), und kurze Daten stellen den Wochentag dorthin, wo deine Sprache ihn hat.
- Editor: Bei einem Datumsformat mit einstelligen Tagen oder Monaten (etwa Englisch, USA) wurde aus einem Datum wie 11/7/2026 „11/72/026“, und mit 12-Stunden-Uhr aus 9:05 PM „90:5“; die Aufgabe ließ sich nicht speichern, und eine Uhrzeit nach 22 Uhr kam als Vormittag zurück. Datumsfelder nutzen jetzt zwei Stellen je Feld, Zeitfelder die 24-Stunden-Uhr (9:05 PM ist 21:05), weil sie AM und PM nicht halten können.

## [0.5.0] — 2026-10-30

### English

Kurrent learns to plan your days: the Agenda shows a day as an hour grid next to your appointments, a week as a board and a month at a glance, and you drag tasks into free time. The widget gets a new look with tiles, an inspector, a narrow layout and the optional Kante style, Swimlanes and the Project plan are reworked, the settings are new, and there is now a terminal client.

#### New
- Agenda, Day: 14 days from the picked date, each as an hour grid (07–22, longer on a day with something earlier or later) with your appointments, tasks with a time as blocks and free gaps of 30 minutes and more in green; today starts at the now line, which moves with the clock. Days with nothing on them fold into one line. A month calendar with dots for appointments, tasks and overdue tasks picks the first day.
- Plan by dragging: drop a task on a day and it lands in the next free time long enough for it (a block keeps its length, otherwise 60, 45 or 30 minutes by priority). Drop it under "No time", or use a suggestion's arrow button, to keep it on the day without a time. Click a block to get grips at its edges; they move its time in 15-minute steps and stop at the next appointment or task. Everything can be undone.
- Suggestions for the picked day (click a day's header to pick it) in three tiers, First, Then and If time allows: overdue tasks and tasks due within a week rank highest, undated tasks come later, and high priority and fitting the largest free gap count too. Each suggestion says why it is there.
- Agenda, Week: one column per day with appointments, open tasks as cards and a load bar against your workday (8 hours by default, Settings › Views › Agenda), orange when the day is full. Done tasks fold into "✓ N done", empty days say "free", and + adds a task for the day. Overdue tasks wait in a tray above the week, and "All to today" moves them to today with their times. Drop a card on another day to move it; its time stays. Recurring tasks are not moved here yet, neither by dragging nor by "All to today"; move them in the editor.
- Agenda, Month: six weeks tinted by how full each day is, up to three entries per day and "+n more", overdue in red. Click a day for a panel with its appointments, tasks and a field to add one; drop a task on a day to move it.
- Day | Week | Month share one date and remember the last view; "Open day →", a weekday in the week or a day number in the month opens that day. Keys T, W and M switch the view, ← → step, H jumps to today.
- Add tasks in the Agenda with the same Quick Add as the list. In the day view, click free time and type: the task is planned in that hour. In the week and the month the task lands on the day unless the text names a date.
- Appointments in week and month show a stripe in their calendar's colour and a time column, so they read differently from tasks.
- Tiles above the task pane: Overdue, Today, Tomorrow, Scheduled and Completed with their counts; a click opens the view. The overdue tile offers "Move all to today", and the heatmap shows its figures (total, per day, best day) in the tiles.
- Inspector beside the task pane: a click on a task in the list, Kanban, Swimlanes, the Agenda or the heatmap's day list shows its project, labels, status, dates, subtasks with progress and notes without opening the editor. Values with a picker (due date, priority, project, status, progress, secrecy) open a menu, "Edit here" edits title, description and location in place, and Done, Tomorrow, Next week and Editor are one click away. Double click still opens the full editor. Tiles and inspector can be turned off in Settings › Appearance › Wide layout.
- Narrow layout: when the widget is narrow, the views become tabs with counters above the tasks (arrows at the edges when more tabs exist), and the sidebar opens on demand. The panel popup opens narrow by default.
- Styles: Plasma (default) follows your Plasma colour scheme like any KDE app; Kante brings its own palette (Gruvbox, or Leinen on a light colour scheme) with square controls, cut corners and condensed titles; Kante Light keeps Plasma's colours and adds only Kante's shapes and type. Pick one with preview cards in Settings › Appearance. A translucent or blurred Plasma background shows through in every style.
- Accent switches: show project and label colours or priority colours as accents, or keep the widget calm.
- Overdue tasks in other views: a notice with "Move all to today" and "Show overdue" (a compact chip in the narrow layout); it can be turned off.
- Header: "N open · M overdue" next to the view title, and active filters as chips whose × clears just that filter.
- Sidebar: the views (Inbox, Today, Overdue …) always get their full height, and projects, labels and the other sections share the rest. Optional dense rows (Settings › Sidebar › Row size), a sync line ("Synced", "Syncing…", "Akonadi offline") with "Sync now", and a note when a view hides a section.
- Counters are badges (red for overdue), Kanban column headers count their cards, and the panel badge looks like Plasma's notification badge.
- `kurrent-tui`: Kurrent in a terminal, installed by source builds (`install.sh`, or the installer with `--from-source`). Now, Soon and Someday as one list; `x` done, `t` today, `m` tomorrow, `d` someday, `a` adds with Quick Add, `/` searches, and `g` goes through overdue tasks one at a time. Its texts are English only for now.

#### Improved
- Swimlanes hold task cards. Drag a card to another cell to change its project, label, priority or parent and move its due date into that period, as one undo step. Columns are weeks by default.
- Swimlanes have a horizon (Settings › Views › Look ahead, automatic by default) with Overdue, Later and No date columns; empty periods stay as drop targets. The Project plan gets the same Later column instead of leaving far-off tasks out.
- Swimlanes and the Project plan share one grid: row and column headers stay in place, scrolling works like in Kanban (wheel, thin bars, middle-click to pan), the current period is highlighted with a button to jump to it, and column headers name the period, such as the calendar week with its dates, or "Today". A button in the header sets rows, columns and look ahead without the settings dialog.
- A click on a Swimlanes or Project plan cell, row or column header opens the list filtered to it, with a chip in the header to go back.
- Swimlanes stay fast with many tasks: a cell shows up to eight cards and "+N more tasks".
- Project plan cells show how busy they are compared with the busiest cell, a red dot for overdue tasks, a flag for high priority and a split bar by priority; tooltips work, a legend explains the colours, and projects are sorted by name.
- Heatmap: square month cells with the count inside, the legend below, and the picked day's tasks beside or below the grid (a click opens the inspector or the editor). Month, year and mode sit in the navigation row.
- Kanban: a click on a card opens the inspector or the editor, empty columns fold into a narrow strip, and the Canceled column can be hidden (Settings › Views).
- Task rows show label names and the project name, the priority flag sits right before the due date, and the edit buttons appear only on hover.
- Editor: title and status at the top, "All day" hides the time fields, and the editor opens correctly from Kanban cards and the inspector.
- Quick Add shows the recognised parts as tinted pills.
- Return presses a focused button in the widget like Space, in every style.
- Settings are now seven pages: General, Appearance, Tasks, Sidebar, Views, Panel & notifications and Organize. Labels sit left of the fields, and every page has "Reset this page". General shows whether Akonadi is connected, with a button that opens your task app; Tasks shows a live preview of a task row; Panel & notifications previews the panel badge and can send a test notification; Organize keeps projects, labels and locations in one list each (colour, rename, delete, default project). Relative dates are on by default.
- The widget's icon in the widget picker is now in colour; the panel icon stays monochrome.
- Dates follow the system locale everywhere (day and month names were always English), Kanban column names are translated, and about 250 more strings are translated in all five languages.

#### Fixed
- The settings dialog showed only Plasma's own pages: Kurrent's pages did not load at all.
- Overdue means the same everywhere: an open task due before today. Completed tasks no longer show their due date in red.
- Tasks completed in Kurrent had no completion date, so the heatmap did not count them; completions after midnight UTC landed on the previous day.
- Translations were partly missing: the catalogs were stale, and texts with quotation marks never matched.
- The Project plan put the days around New Year into the wrong week; also fixed: the "today" drop in Kanban, and the refresh of Swimlanes and the Project plan after changes.
- A click on a Swimlanes cell reset the sidebar view, a click on a Project plan cell filtered the plan itself, and the plan's tooltips never appeared.
- A click on a heatmap day was undone right away.

#### Note
- The Agenda reads appointments from your Akonadi calendars; pick which ones in the Agenda's calendar menu.
- The Agenda's day and week are rebuilt, the month is new, and the switch between days side by side and stacked is gone.
- The Project plan options are now shared by all Kurrent widgets, like every other setting.
- Drag and drop and the keys in the Agenda are covered by tests but were checked by hand only briefly so far.

All changes: https://github.com/shrippen/Kurrent/compare/v0.4.0...v0.5.0

### Deutsch

Kurrent plant jetzt deine Tage mit: Die Agenda zeigt einen Tag als Stundenraster neben deinen Terminen, eine Woche als Brett und einen Monat im Überblick, und Aufgaben ziehst du in freie Zeit. Das Widget bekommt ein neues Aussehen mit Kacheln, einem Inspektor, einem schmalen Layout und dem wählbaren Kante-Stil, Swimlanes und Projektplan sind überarbeitet, die Einstellungen neu gestaltet, und es gibt einen Terminal-Client.

#### Neu
- Agenda, Tag: 14 Tage ab dem gewählten Datum, jeder als Stundenraster (07–22 Uhr, länger, wenn etwas früher oder später liegt) mit deinen Terminen, Aufgaben mit Uhrzeit als Blöcke und freien Lücken ab 30 Minuten in Grün; heute beginnt an der Jetzt-Linie, die mit der Uhr wandert. Tage ohne Einträge klappen zu einer Zeile zusammen. Ein Monatskalender mit Punkten für Termine, Aufgaben und Überfälliges wählt den ersten Tag.
- Planen per Ziehen: Eine abgelegte Aufgabe landet in der nächsten freien Zeit, die lang genug ist (ein Block behält seine Länge, sonst 60, 45 oder 30 Minuten nach Priorität). Unter „Ohne Uhrzeit“ abgelegt oder mit dem Pfeilknopf eines Vorschlags bleibt sie ohne Uhrzeit auf dem Tag. Ein Klick auf einen Block zeigt Griffe an seinen Kanten; sie verschieben seine Zeit in 15-Minuten-Schritten und halten am nächsten Termin oder an der nächsten Aufgabe. Alles lässt sich rückgängig machen.
- Vorschläge für den gewählten Tag (ein Klick auf den Tageskopf wählt ihn) in drei Stufen, Zuerst, Danach und Wenn Zeit bleibt: Überfällige und innerhalb einer Woche fällige Aufgaben stehen am höchsten, Aufgaben ohne Datum später, und hohe Priorität und das Passen in die größte freie Lücke zählen mit. Jeder Vorschlag sagt, warum er dasteht.
- Agenda, Woche: eine Spalte je Tag mit Terminen, offenen Aufgaben als Karten und einem Auslastungsbalken gegen deinen Arbeitstag (Standard 8 Stunden, Einstellungen › Ansichten › Agenda), orange, wenn der Tag voll ist. Erledigte Aufgaben klappen zu „✓ N erledigt“ ein, leere Tage zeigen „frei“, und + legt eine Aufgabe für den Tag an. Überfällige Aufgaben warten in einem Fach über der Woche, und „Alle auf heute“ legt sie mit ihren Uhrzeiten auf heute. Eine Karte auf einem anderen Tag ablegen verschiebt sie; die Uhrzeit bleibt. Wiederkehrende Aufgaben werden hier noch nicht verschoben, weder per Ziehen noch mit „Alle auf heute“; verschiebe sie im Editor.
- Agenda, Monat: sechs Wochen, je Tag nach Auslastung getönt, bis zu drei Einträge je Tag und „+n weitere“, Überfälliges in Rot. Ein Klick auf einen Tag öffnet eine Leiste mit seinen Terminen, Aufgaben und einem Feld zum Anlegen; eine Aufgabe auf einem Tag ablegen verschiebt sie.
- Tag | Woche | Monat teilen sich ein Datum und merken sich die letzte Ansicht; „Tag öffnen →“, ein Wochentag in der Woche oder eine Tageszahl im Monat öffnet diesen Tag. Die Tasten T, W und M wechseln die Ansicht, ← → blättern, H springt auf heute.
- Aufgaben in der Agenda mit derselben Schnelleingabe wie in der Liste anlegen. In der Tagesansicht auf freie Zeit klicken und tippen: Die Aufgabe wird in dieser Stunde geplant. In Woche und Monat landet sie auf dem Tag, außer der Text nennt ein Datum.
- Termine in Woche und Monat zeigen einen Streifen in der Farbe ihres Kalenders und eine Zeitspalte, so unterscheiden sie sich von Aufgaben.
- Kacheln über der Aufgabenliste: Überfällig, Heute, Morgen, Geplant und Erledigt mit ihren Zahlen; ein Klick öffnet die Ansicht. Die Kachel Überfällig bietet „Alle auf heute“, und die Heatmap zeigt ihre Kennzahlen (gesamt, je Tag, bester Tag) in den Kacheln.
- Inspektor neben der Aufgabenliste: Ein Klick auf eine Aufgabe in Liste, Kanban, Swimlanes, der Agenda oder der Tagesliste der Heatmap zeigt Projekt, Labels, Status, Daten, Unteraufgaben mit Fortschritt und Notizen, ohne den Editor zu öffnen. Werte mit Auswahl (Fälligkeit, Priorität, Projekt, Status, Fortschritt, Vertraulichkeit) öffnen ein Menü, „Hier bearbeiten“ ändert Titel, Beschreibung und Ort direkt, und Erledigt, Morgen, Nächste Woche und Editor sind einen Klick entfernt. Ein Doppelklick öffnet weiter den vollen Editor. Kacheln und Inspektor lassen sich unter Einstellungen › Erscheinungsbild › Breites Layout abschalten.
- Schmales Layout: Ist das Widget schmal, werden die Ansichten zu Tabs mit Zählern über den Aufgaben (mit Pfeilen an den Rändern, wenn mehr Tabs da sind), und die Seitenleiste öffnet sich bei Bedarf. Das Panel-Popup öffnet sich standardmäßig schmal.
- Stile: Plasma (Standard) folgt deinem Plasma-Farbschema wie jede KDE-App; Kante bringt eine eigene Palette (Gruvbox, oder Leinen bei hellem Farbschema) mit eckigen Bedienelementen, abgeschnittenen Ecken und schmalen Titeln; Kante Light behält die Farben von Plasma und ergänzt nur Formen und Schrift von Kante. Gewählt mit Vorschaukarten unter Einstellungen › Erscheinungsbild. Ein durchscheinender oder unscharfer Plasma-Hintergrund bleibt in jedem Stil sichtbar.
- Akzent-Schalter: Projekt- und Labelfarben oder Prioritätsfarben als Akzente zeigen, oder das Widget ruhig lassen.
- Überfällige Aufgaben in anderen Ansichten: ein Hinweis mit „Alle auf heute“ und „Überfällige zeigen“ (im schmalen Layout ein kompakter Chip); lässt sich abschalten.
- Kopfzeile: „N offen · M überfällig“ neben dem Titel der Ansicht, und aktive Filter als Chips, deren × nur diesen Filter entfernt.
- Seitenleiste: Die Ansichten (Posteingang, Heute, Überfällig …) bekommen immer ihre volle Höhe, Projekte, Labels und die übrigen Bereiche teilen sich den Rest. Wählbar dichte Zeilen (Einstellungen › Seitenleiste › Zeilenhöhe), eine Sync-Zeile („Synchronisiert“, „Synchronisiere …“, „Akonadi offline“) mit „Jetzt synchronisieren“ und ein Hinweis, wenn eine Ansicht einen Bereich ausblendet.
- Zähler sind Plaketten (rot für Überfälliges), Kanban-Spalten zählen ihre Karten, und die Plakette im Panel sieht aus wie die Benachrichtigungs-Plakette von Plasma.
- `kurrent-tui`: Kurrent im Terminal, wird bei Quellbuilds mitinstalliert (`install.sh` oder der Installer mit `--from-source`). Now, Soon und Someday als eine Liste; `x` erledigt, `t` heute, `m` morgen, `d` irgendwann, `a` legt per Schnelleingabe an, `/` sucht, und `g` geht überfällige Aufgaben einzeln durch. Seine Texte sind vorerst nur Englisch.

#### Verbessert
- Swimlanes enthalten Aufgabenkarten. Eine Karte in eine andere Zelle ziehen ändert Projekt, Label, Priorität oder Elternaufgabe und legt die Fälligkeit in diesen Zeitraum, als ein Rückgängig-Schritt. Spalten sind standardmäßig Wochen.
- Swimlanes haben einen Horizont (Einstellungen › Ansichten › Vorausschau, standardmäßig automatisch) mit Spalten für Überfällig, Später und Kein Datum; leere Zeiträume bleiben als Ablageziel. Der Projektplan bekommt dieselbe Spalte Später, statt ferne Aufgaben wegzulassen.
- Swimlanes und Projektplan teilen sich ein Raster: Zeilen- und Spaltenköpfe bleiben stehen, Scrollen geht wie im Kanban (Mausrad, schmale Leisten, Mittelklick zum Verschieben), der aktuelle Zeitraum ist hervorgehoben mit einem Knopf, der zu ihm springt, und Spaltenköpfe nennen den Zeitraum, etwa die Kalenderwoche mit ihren Daten, oder „Heute“. Ein Knopf in der Kopfzeile stellt Zeilen, Spalten und Vorausschau ein, ohne den Einstellungsdialog.
- Ein Klick auf eine Zelle, einen Zeilen- oder Spaltenkopf in Swimlanes oder Projektplan öffnet die Liste, gefiltert darauf, mit einem Chip in der Kopfzeile für den Weg zurück.
- Swimlanes bleiben auch mit vielen Aufgaben schnell: Eine Zelle zeigt bis zu acht Karten und „+N weitere Aufgaben“.
- Zellen im Projektplan zeigen ihre Auslastung im Vergleich zur vollsten Zelle, einen roten Punkt für Überfälliges, eine Flagge für hohe Priorität und einen Balken nach Priorität; Tooltips funktionieren, eine Legende erklärt die Farben, und Projekte sind nach Namen sortiert.
- Heatmap: quadratische Monatszellen mit der Zahl darin, die Legende darunter und die Aufgaben des gewählten Tages neben oder unter dem Raster (ein Klick öffnet Inspektor oder Editor). Monat, Jahr und Modus stehen in der Navigationszeile.
- Kanban: Ein Klick auf eine Karte öffnet Inspektor oder Editor, leere Spalten klappen zu einem schmalen Streifen ein, und die Spalte Abgebrochen lässt sich ausblenden (Einstellungen › Ansichten).
- Aufgabenzeilen zeigen Labelnamen und den Projektnamen, die Prioritätsflagge steht direkt vor der Fälligkeit, und die Bearbeiten-Knöpfe erscheinen nur beim Überfahren.
- Editor: Titel und Status oben, „Ganztägig“ blendet die Zeitfelder aus, und der Editor öffnet sich auch aus Kanban-Karten und dem Inspektor richtig.
- Die Schnelleingabe zeigt die erkannten Teile als getönte Pillen.
- Enter drückt einen fokussierten Knopf im Widget wie die Leertaste, in jedem Stil.
- Die Einstellungen haben jetzt sieben Seiten: Allgemein, Erscheinungsbild, Aufgaben, Seitenleiste, Ansichten, Panel & Hinweise und Organisieren. Beschriftungen stehen links neben den Feldern, und jede Seite hat „Diese Seite zurücksetzen“. Allgemein zeigt, ob Akonadi verbunden ist, mit einem Knopf, der deine Aufgaben-App öffnet; Aufgaben zeigt eine Live-Vorschau einer Aufgabenzeile; Panel & Hinweise zeigt die Panel-Plakette als Vorschau und kann eine Test-Benachrichtigung senden; Organisieren führt Projekte, Labels und Orte in je einer Liste (Farbe, Umbenennen, Löschen, Standardprojekt). Relative Datumsangaben sind standardmäßig an.
- Das Symbol des Widgets in der Widget-Auswahl ist jetzt farbig; das Panel-Symbol bleibt einfarbig.
- Datumsangaben folgen überall der Systemsprache (Tages- und Monatsnamen waren immer Englisch), Kanban-Spaltennamen sind übersetzt, und rund 250 weitere Texte sind in allen fünf Sprachen übersetzt.

#### Behoben
- Der Einstellungsdialog zeigte nur die eigenen Seiten von Plasma: Die Seiten von Kurrent luden gar nicht.
- Überfällig heißt überall dasselbe: eine offene Aufgabe, die vor heute fällig war. Erledigte Aufgaben zeigen ihre Fälligkeit nicht mehr in Rot.
- In Kurrent erledigte Aufgaben hatten kein Erledigungsdatum, darum zählte die Heatmap sie nicht; Erledigungen nach Mitternacht UTC landeten auf dem Vortag.
- Übersetzungen fehlten teilweise: Die Kataloge waren veraltet, und Texte mit Anführungszeichen wurden nie gefunden.
- Der Projektplan legte die Tage um Neujahr in die falsche Woche; außerdem behoben: das Ablegen in der Kanban-Spalte „Heute“ und das Auffrischen von Swimlanes und Projektplan nach Änderungen.
- Ein Klick auf eine Swimlanes-Zelle setzte die Ansicht in der Seitenleiste zurück, ein Klick auf eine Projektplan-Zelle filterte den Plan selbst, und die Tooltips des Plans erschienen nie.
- Ein Klick auf einen Tag der Heatmap wurde sofort wieder zurückgenommen.

#### Hinweis
- Die Agenda liest Termine aus deinen Akonadi-Kalendern; welche, wählst du im Kalendermenü der Agenda.
- Tag und Woche der Agenda sind neu gebaut, der Monat ist neu, und der Schalter zwischen Tagen nebeneinander und untereinander entfällt.
- Die Optionen des Projektplans gelten jetzt für alle Kurrent-Widgets, wie jede andere Einstellung.
- Ziehen und Ablegen und die Tasten in der Agenda sind durch Tests abgedeckt, von Hand aber bisher nur kurz geprüft.

## [0.4.0] — 2026-09-03

### English

Four new ways to look at your tasks: Swimlanes, a Project plan, a Heatmap and Calendar with tasks. Smart Views finally show their results and counts, and edits that clash with a sync now ask you which version to keep.

#### New
- Swimlanes: tasks in a lane × time matrix; rows by project, label, priority or parent task, columns by day, week or month.
- Project plan: projects × time, with a planning horizon (0–52 periods), one column for overdue tasks, an optional column for undated tasks and optional completed tasks.
- Heatmap: one cell per day, counting tasks due or tasks completed.
- Calendar with tasks: the day's events as chips next to its tasks, in a day or week mode.
- Smart Views have their own folder in the sidebar, with a count badge, sorted by name.
- Merge conflict dialog: when a task was changed in Kurrent and elsewhere at the same time, Kurrent goes through the differing fields one at a time and lets you pick the Kurrent or the Akonadi value.
- Settings › Views: options for Swimlanes (row and column axis) and the Project plan (time grouping, horizon, undated and completed tasks).
- Task rows show their project when no project filter is active.

#### Improved
- The Smart View editor offers drop-downs for project, label, status, due date and priority instead of free-text fields.
- Entering a date without a time ticks "All day" automatically.
- Clicking the Quick Add button with an empty field opens the full editor.
- Calendar view: a steady toolbar, an icon-only Today button and an animated Day/Week switch.
- Smoother animations when the list changes; the sidebar highlight slides instead of dimming.

#### Fixed
- Smart Views showed no tasks when they had no project rule, and their sidebar counts only appeared after a click.
- A stale sync echo could overwrite a task you had just edited; Kurrent now ignores it and refetches before saving.
- The Views settings dialog did not fill its space.

#### Note
- The merge conflict dialog, multi-select bulk actions, KRunner, the global shortcuts and the offline/syncing banner are covered by tests but were not yet checked by hand in a live session.

All changes: https://github.com/shrippen/Kurrent/compare/v0.3.1...v0.4.0

### Deutsch

Vier neue Ansichten auf die Aufgaben: Swimlanes, ein Projektplan, eine Heatmap und Kalender mit Aufgaben. Intelligente Ansichten zeigen endlich ihre Treffer und Zähler, und Änderungen, die mit einer Synchronisation kollidieren, fragen jetzt, welche Fassung bleiben soll.

#### Neu
- Swimlanes: Aufgaben in einer Matrix aus Bahnen × Zeit; Zeilen nach Projekt, Label, Priorität oder übergeordneter Aufgabe, Spalten nach Tag, Woche oder Monat.
- Projektplan: Projekte × Zeit, mit Planungshorizont (0–52 Zeiträume), einer Spalte für Überfälliges, wahlweise einer Spalte für Aufgaben ohne Datum und erledigten Aufgaben.
- Heatmap: eine Zelle je Tag, gezählt nach fälligen oder erledigten Aufgaben.
- Kalender mit Aufgaben: die Termine des Tages als Chips neben seinen Aufgaben, als Tag oder Woche.
- Intelligente Ansichten haben einen eigenen Ordner in der Seitenleiste, mit Zähler und nach Namen sortiert.
- Dialog für Konflikte: Wurde eine Aufgabe zugleich in Kurrent und anderswo geändert, geht Kurrent die abweichenden Felder einzeln durch und lässt den Wert aus Kurrent oder aus Akonadi wählen.
- Einstellungen › Ansichten: Optionen für Swimlanes (Zeilen- und Spaltenachse) und den Projektplan (Zeiteinteilung, Horizont, Aufgaben ohne Datum und erledigte).
- Aufgabenzeilen zeigen ihr Projekt, solange kein Projektfilter aktiv ist.

#### Verbessert
- Der Editor für intelligente Ansichten bietet Auswahllisten für Projekt, Label, Status, Fälligkeit und Priorität statt Freitextfeldern.
- Ein Datum ohne Uhrzeit setzt „Ganztägig“ von selbst.
- Ein Klick auf den Schnelleingabe-Knopf bei leerem Feld öffnet den vollen Editor.
- Kalenderansicht: eine ruhige Werkzeugleiste, ein Heute-Knopf nur mit Symbol und ein animierter Tag/Woche-Schalter.
- Flüssigere Animationen, wenn sich die Liste ändert; die Markierung in der Seitenleiste gleitet, statt abzudunkeln.

#### Behoben
- Intelligente Ansichten ohne Projektregel zeigten keine Aufgaben, und ihre Zähler erschienen erst nach einem Klick.
- Ein veraltetes Echo der Synchronisation konnte eine gerade bearbeitete Aufgabe überschreiben; Kurrent ignoriert es jetzt und lädt vor dem Speichern neu.
- Der Einstellungsdialog für Ansichten füllte seinen Platz nicht aus.

#### Hinweis
- Konfliktdialog, Mehrfachauswahl mit Sammelaktionen, KRunner, die globalen Kürzel und das Offline-/Synchronisierungsbanner sind durch Tests abgedeckt, aber noch nicht von Hand in einer echten Sitzung geprüft.

## [0.3.1] — 2026-08-29

### English

A translation release: every string of the widget is now translated.

#### Fixed
- All 304 interface strings are translated into German, Spanish, French, Japanese and Simplified Chinese; before, about 158 of them fell back to English.

All changes: https://github.com/shrippen/Kurrent/compare/v0.3...v0.3.1

### Deutsch

Eine Übersetzungsversion: Jeder Text im Widget ist jetzt übersetzt.

#### Behoben
- Alle 304 Texte der Oberfläche sind ins Deutsche, Spanische, Französische, Japanische und vereinfachte Chinesisch übersetzt; vorher fielen etwa 158 davon auf Englisch zurück.

## [0.3] — 2026-08-29

### English

Sorting you can shape and keep, a faster panel start, and a long list of fixes from daily use. The installer now checks your system before it touches anything.

#### New
- Multi-level sorting (default Priority › Due › A–Z) that is kept globally or per view; new sort keys: due latest first, start date, reminder or recurring first/last, progress.
- Pick any task of the same project as the parent in the full editor.
- Reminders can stay quiet during ongoing calendar events, for the calendars you choose.
- More panel badge modes (tomorrow, high priority), a dot instead of a number, the overdue badge colour, and a configurable panel tooltip.
- A warning with a reinstall command when the widget and the installed backend have different versions.

#### Improved
- Search and sidebar filters keep the whole open task tree; completed tasks only appear in Completed.
- The panel icon and flyout appear at once and show a loading indicator while Akonadi connects; the badge no longer flashes empty.
- Today's "Still open" shows every overdue task, the same set as the Overdue view.
- Due date and time sit right-aligned in the task row; Quick Add wraps long text (Enter adds, Shift+Enter starts a new line).
- Scrolling in the task list and the sort menu works like in other Kirigami apps, with overshoot on touchpads; the scroll bar matches the visible rows when subtasks are collapsed.
- Sidebar sections share their height better and can be reordered across several positions by dragging.

#### Fixed
- Due dates were missing in the task row and the editor (#2).
- The sort menu stuck on "None" for the second and third level.
- The inline editor stayed open after changing the view, filter, search or sort.
- `install-linux.sh` asked for a wrong Kirigami package on Debian/Ubuntu (#1), could leave root-owned files in `~/.local`, and missed Akonadi runtime packages on Debian/Ubuntu and Fedora.

#### Note
- `install-linux.sh` now stops on systems without Plasma 6 / Qt 6 / KF6, asks before continuing on unknown distributions and explains the options on immutable systems (rpm-ostree, transactional-update, Toolbx/Distrobox).

All changes: https://github.com/shrippen/Kurrent/compare/v0.2.2...v0.3

### Deutsch

Sortierung, die sich formen und behalten lässt, ein schnellerer Start im Panel und eine lange Liste von Korrekturen aus dem Alltag. Das Installationsskript prüft jetzt das System, bevor es etwas anfasst.

#### Neu
- Mehrstufige Sortierung (Standard Priorität › Fälligkeit › A–Z), global oder je Ansicht gespeichert; neue Sortierschlüssel: späteste Fälligkeit zuerst, Startdatum, Erinnerung oder Wiederholung zuerst/zuletzt, Fortschritt.
- Im vollen Editor lässt sich jede Aufgabe desselben Projekts als übergeordnete wählen.
- Erinnerungen können während laufender Kalendertermine schweigen, für die gewählten Kalender.
- Mehr Modi für das Panel-Abzeichen (morgen, hohe Priorität), ein Punkt statt einer Zahl, die Farbe für Überfälliges und ein einstellbarer Panel-Tooltip.
- Eine Warnung mit Befehl zur Neuinstallation, wenn Widget und installiertes Backend verschiedene Versionen haben.

#### Verbessert
- Suche und Filter der Seitenleiste behalten den ganzen offenen Aufgabenbaum; erledigte Aufgaben erscheinen nur unter Erledigt.
- Panel-Symbol und Ausklappfenster erscheinen sofort und zeigen eine Ladeanzeige, solange Akonadi verbindet; das Abzeichen blinkt nicht mehr leer.
- „Noch offen“ unter Heute zeigt alle überfälligen Aufgaben, dieselben wie die Ansicht Überfällig.
- Fälligkeit und Uhrzeit stehen rechtsbündig in der Aufgabenzeile; die Schnelleingabe bricht lange Texte um (Enter fügt hinzu, Umschalt+Enter beginnt eine neue Zeile).
- Scrollen in der Aufgabenliste und im Sortiermenü verhält sich wie in anderen Kirigami-Apps, mit Nachfedern auf dem Touchpad; die Bildlaufleiste passt zu den sichtbaren Zeilen, wenn Unteraufgaben eingeklappt sind.
- Die Abschnitte der Seitenleiste teilen sich die Höhe besser und lassen sich per Ziehen über mehrere Positionen umsortieren.

#### Behoben
- Fälligkeiten fehlten in der Aufgabenzeile und im Editor (#2).
- Das Sortiermenü blieb für die zweite und dritte Stufe auf „Keine“ hängen.
- Der Inline-Editor blieb nach einem Wechsel von Ansicht, Filter, Suche oder Sortierung offen.
- `install-linux.sh` verlangte unter Debian/Ubuntu ein falsches Kirigami-Paket (#1), konnte Dateien in `~/.local` root gehörend hinterlassen und vergaß Akonadi-Laufzeitpakete unter Debian/Ubuntu und Fedora.

#### Hinweis
- `install-linux.sh` bricht jetzt auf Systemen ohne Plasma 6 / Qt 6 / KF6 ab, fragt bei unbekannten Distributionen nach und erklärt auf unveränderlichen Systemen die Wege (rpm-ostree, transactional-update, Toolbx/Distrobox).

## [0.2.2] — 2026-08-22

### English

An installer fix: updating no longer removes the widget.

#### Fixed
- Updating with `install-linux.sh` deleted the widget; updates now copy the files in place.
- Installing with `sudo bash` left files under `~/.local` owned by root.

All changes: https://github.com/shrippen/Kurrent/compare/v0.2.1...v0.2.2

### Deutsch

Eine Korrektur am Installationsskript: Ein Update entfernt das Widget nicht mehr.

#### Behoben
- Ein Update mit `install-linux.sh` löschte das Widget; Updates kopieren die Dateien jetzt an Ort und Stelle.
- Eine Installation mit `sudo bash` hinterließ Dateien unter `~/.local`, die root gehörten.

## [0.2.1] — 2026-08-19

### English

A bug-fix release for Quick Add.

#### Fixed
- The highlighting in Quick Add shifted left while typing.
- Selecting text in Quick Add (Ctrl+A) showed the text twice.

All changes: https://github.com/shrippen/Kurrent/compare/v0.2.0...v0.2.1

### Deutsch

Eine Fehlerkorrektur für die Schnelleingabe.

#### Behoben
- Die Hervorhebung in der Schnelleingabe verrutschte beim Tippen nach links.
- Markierter Text in der Schnelleingabe (Strg+A) erschien doppelt.

## [0.2.0] — 2026-08-18

### English

A planner-style task flow, a full settings dialog, reminders and a faster panel start.

#### New
- Today no longer mixes in overdue tasks; a "Still open" catch-up and an Overdue view in the sidebar take them.
- Reschedule from the task row (15 min, 1 h, 4 h, tomorrow, next week) and one-step undo for complete, reschedule, move and delete.
- Morning, afternoon and evening groups, and a list section field in the editor.
- Quick Add understands dates, priorities and labels (`tomorrow 18:00 !high #tag`); a Join button opens meeting links.
- Reminders (VALARM) in the editor and as Plasma notifications with snooze, with optional quiet hours.
- A settings dialog with pages for appearance, sidebar, tasks, editor, panel, notifications, projects and labels, each with its own reset; the sidebar order is set by dragging.
- Panel badge (open, today or overdue), a default due date, colours per project and label, renaming labels, collapsible subtask trees.
- Keyboard control in the widget, plus the global shortcuts Meta+Shift+K and Meta+Shift+N.
- Empty states when Akonadi is offline, no calendar exists or a view is empty.
- GitHub releases carry `kurrent-linux-x86_64.tar.gz` and `install-linux.sh`; the one-line installer puts the plugin into `~/.local` (`--from-source` builds it when the binary does not match the distribution).

#### Improved
- Completing a recurring task moves the series on and keeps its recurrence rule.
- The panel starts without waiting for Akonadi and fills the badge and list from the cache at once.

All changes: https://github.com/shrippen/Kurrent/compare/v0.1.0...v0.2.0

### Deutsch

Ein Aufgabenfluss wie in einem Planer, ein vollständiger Einstellungsdialog, Erinnerungen und ein schnellerer Start im Panel.

#### Neu
- Heute mischt keine überfälligen Aufgaben mehr hinein; dafür gibt es „Noch offen“ und eine Ansicht Überfällig in der Seitenleiste.
- Verschieben direkt aus der Aufgabenzeile (15 Min., 1 Std., 4 Std., morgen, nächste Woche) und Rückgängig in einem Schritt für Erledigen, Verschieben, Umhängen und Löschen.
- Gruppen für Morgen, Nachmittag und Abend sowie ein Feld für den Listenabschnitt im Editor.
- Die Schnelleingabe versteht Datum, Priorität und Labels (`tomorrow 18:00 !high #tag`); ein Beitreten-Knopf öffnet Meeting-Links.
- Erinnerungen (VALARM) im Editor und als Plasma-Benachrichtigungen mit Schlummern, wahlweise mit Ruhezeiten.
- Ein Einstellungsdialog mit Seiten für Darstellung, Seitenleiste, Aufgaben, Editor, Panel, Benachrichtigungen, Projekte und Labels, jede mit eigenem Zurücksetzen; die Reihenfolge der Seitenleiste wird per Ziehen festgelegt.
- Panel-Abzeichen (offen, heute oder überfällig), ein Standard-Fälligkeitsdatum, Farben je Projekt und Label, Labels umbenennen, einklappbare Unteraufgaben.
- Tastatursteuerung im Widget und die globalen Kürzel Meta+Umschalt+K und Meta+Umschalt+N.
- Hinweise, wenn Akonadi offline ist, kein Kalender existiert oder eine Ansicht leer ist.
- GitHub-Releases enthalten `kurrent-linux-x86_64.tar.gz` und `install-linux.sh`; der Einzeiler installiert das Plugin nach `~/.local` (`--from-source` baut es, wenn die Binärdatei nicht zur Distribution passt).

#### Verbessert
- Das Erledigen einer wiederkehrenden Aufgabe rückt die Serie weiter und behält ihre Wiederholungsregel.
- Das Panel startet, ohne auf Akonadi zu warten, und füllt Abzeichen und Liste sofort aus dem Zwischenspeicher.

## [0.1.0] — 2026-08-17

### English

The first public release of Kurrent, a task manager for KDE Plasma 6 on your Akonadi tasks.

#### New
- Inbox, Today, Tomorrow, Scheduled, Anytime, Recurring, Unlabeled and Completed views.
- Projects, labels and priorities from Akonadi, for example a Nextcloud CalDAV account.
- Create, edit, complete and delete tasks, with subtasks and drag and drop.
- A full editor inside the widget and a compact inline editor.
- The desktop widget and the panel flyout share their settings.
- Optional wallpaper blur behind the widget.
- Translations into German, Spanish, French, Japanese and Simplified Chinese.

### Deutsch

Die erste öffentliche Version von Kurrent, einer Aufgabenverwaltung für KDE Plasma 6 auf deinen Akonadi-Aufgaben.

#### Neu
- Ansichten Eingang, Heute, Morgen, Geplant, Jederzeit, Wiederkehrend, Ohne Label und Erledigt.
- Projekte, Labels und Prioritäten aus Akonadi, etwa aus einem Nextcloud-CalDAV-Konto.
- Aufgaben anlegen, bearbeiten, erledigen und löschen, mit Unteraufgaben und Ziehen und Ablegen.
- Ein voller Editor im Widget und ein kompakter Inline-Editor.
- Desktop-Widget und Panel-Ausklappfenster teilen sich ihre Einstellungen.
- Wahlweise unscharfer Hintergrundbild-Effekt hinter dem Widget.
- Übersetzungen ins Deutsche, Spanische, Französische, Japanische und vereinfachte Chinesisch.
