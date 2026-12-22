"""Texts of the terminal program (tui/) and the KRunner plugin (krunner/)."""

_LANGS = ["de", "es", "fr", "ja", "zh_CN"]

# (English, de, es, fr, ja, zh_CN)
_ROWS = [
    # Terminal program: sections, prompts, key line.
    ('Now', 'Jetzt', 'Ahora', 'Maintenant', '今', '现在'),
    ('Soon', 'Bald', 'Pronto', 'Bientôt', '近いうち', '近期'),
    ('Someday', 'Irgendwann', 'Algún día', 'Un jour', 'いつか', '将来'),
    ('New task:', 'Neue Aufgabe:', 'Tarea nueva:', 'Nouvelle tâche :', '新しいタスク:', '新任务：'),
    ('Search:', 'Suche:', 'Buscar:', 'Recherche :', '検索:', '搜索：'),
    ('Search: %1 (Esc clears)', 'Suche: %1 (Esc leert)', 'Búsqueda: %1 (Esc la borra)', 'Recherche : %1 (Échap efface)', '検索: %1 (Esc で解除)', '搜索：%1（Esc 清除）'),
    ('No open tasks. Press a to add one.', 'Keine offenen Aufgaben. Mit a eine anlegen.', 'No hay tareas abiertas. Pulsa a para añadir una.', 'Aucune tâche ouverte. Appuyez sur a pour en ajouter une.', '未完了のタスクはありません。a で追加します。', '没有未完成的任务。按 a 添加。'),
    ('↑↓ move · x done · t today · m tomorrow · d someday · a add · / search · g go through overdue · q quit', '↑↓ bewegen · x erledigt · t heute · m morgen · d irgendwann · a neu · / suchen · g Überfällige durchgehen · q beenden', '↑↓ mover · x hecha · t hoy · m mañana · d algún día · a añadir · / buscar · g repasar vencidas · q salir', '↑↓ déplacer · x fait · t aujourd’hui · m demain · d un jour · a ajouter · / chercher · g passer les retards en revue · q quitter', '↑↓ 移動 · x 完了 · t 今日 · m 明日 · d いつか · a 追加 · / 検索 · g 期限切れを順に確認 · q 終了', '↑↓ 移动 · x 完成 · t 今天 · m 明天 · d 将来 · a 添加 · / 搜索 · g 逐个处理逾期 · q 退出'),
    ('Go through overdue', 'Überfällige durchgehen', 'Repasar vencidas', 'Passer les retards en revue', '期限切れを順に確認', '逐个处理逾期任务'),
    ('Nothing overdue.', 'Nichts überfällig.', 'Nada vencido.', 'Rien en retard.', '期限切れはありません。', '没有逾期任务。'),
    ('↑ done|← tomorrow          → today|↓ someday', '↑ erledigt|← morgen          → heute|↓ irgendwann', '↑ hecha|← mañana          → hoy|↓ algún día', '↑ fait|← demain          → aujourd’hui|↓ un jour', '↑ 完了|← 明日          → 今日|↓ いつか', '↑ 完成|← 明天          → 今天|↓ 将来'),
    ('Akonadi not running', 'Akonadi läuft nicht', 'Akonadi no está en ejecución', 'Akonadi n’est pas lancé', 'Akonadi が実行されていません', 'Akonadi 未运行'),
    # KRunner.
    ('Open Kurrent', 'Kurrent öffnen', 'Abrir Kurrent', 'Ouvrir Kurrent', 'Kurrent を開く', '打开 Kurrent'),
    ('Show the task widget', 'Das Aufgaben-Widget anzeigen', 'Mostrar el widget de tareas', 'Afficher le widget des tâches', 'タスクウィジェットを表示', '显示任务小部件'),
    ('Open “%1”', '„%1“ öffnen', 'Abrir «%1»', 'Ouvrir « %1 »', '「%1」を開く', '打开“%1”'),
    ('Switch Kurrent to the “%1” view', 'In Kurrent zur Ansicht „%1“ wechseln', 'Cambiar Kurrent a la vista «%1»', 'Passer Kurrent à la vue « %1 »', 'Kurrent を「%1」ビューに切り替え', '将 Kurrent 切换到“%1”视图'),
    ('Add or search tasks in Kurrent', 'Aufgaben in Kurrent anlegen oder suchen', 'Añadir o buscar tareas en Kurrent', 'Ajouter ou rechercher des tâches dans Kurrent', 'Kurrent でタスクを追加・検索', '在 Kurrent 中添加或搜索任务'),
    ('Add or search todos in Kurrent', 'Aufgaben in Kurrent anlegen oder suchen', 'Añadir o buscar tareas en Kurrent', 'Ajouter ou rechercher des tâches dans Kurrent', 'Kurrent でタスクを追加・検索', '在 Kurrent 中添加或搜索任务'),
    ('Search tasks for “%1”', 'Aufgaben nach „%1“ durchsuchen', 'Buscar «%1» en las tareas', 'Rechercher « %1 » dans les tâches', 'タスクから「%1」を検索', '在任务中搜索“%1”'),
    ('Open Kurrent with this search', 'Kurrent mit dieser Suche öffnen', 'Abrir Kurrent con esta búsqueda', 'Ouvrir Kurrent avec cette recherche', 'この検索で Kurrent を開く', '用此搜索打开 Kurrent'),
    ('Add task “%1”', 'Aufgabe „%1“ anlegen', 'Añadir la tarea «%1»', 'Ajouter la tâche « %1 »', 'タスク「%1」を追加', '添加任务“%1”'),
    ('Create a new task in Kurrent', 'Eine neue Aufgabe in Kurrent anlegen', 'Crear una tarea nueva en Kurrent', 'Créer une tâche dans Kurrent', 'Kurrent に新しいタスクを作成', '在 Kurrent 中创建新任务'),
]
PROGRAMS = {lang: {row[0]: row[column] for row in _ROWS} for column, lang in enumerate(_LANGS, start=1)}

PLURAL_PROGRAMS = {
    '1 day overdue': {
        'msgid_plural': '%1 days overdue',
        'de': ['1 Tag überfällig', '%1 Tage überfällig'],
        'es': ['Vencida hace 1 día', 'Vencida hace %1 días'],
        'fr': ['1 jour de retard', '%1 jours de retard'],
        'ja': ['%1 日超過'],
        'zh_CN': ['逾期 %1 天'],
    },
    # In the list's narrow last column (kDueWidth in tui/screens.cpp).
    '1 day late': {
        'msgid_plural': '%1 days late',
        'de': ['seit 1 Tag', 'seit %1 Tagen'],
        'es': ['hace 1 día', 'hace %1 días'],
        'fr': ['depuis 1 j', 'depuis %1 j'],
        'ja': ['%1 日超過'],
        'zh_CN': ['逾期 %1 天'],
    },
}
