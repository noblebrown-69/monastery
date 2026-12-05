#include <QPointer>
#include "MonasteryFrame.h"
#include "MonasteryEditor.h"
#include "Theme.h"
#include "DocumentIo.h"
#include <QApplication>
#include <algorithm>
#include <memory>
#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QActionGroup>
#include <QFontComboBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFile>
#include <QSaveFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDir>
#include <QCloseEvent>
#include <QPixmap>
#include <QIcon>
#include <QRegularExpression>
#include <QPrinter>
#include <QPrintDialog>
#include <QPrinterInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QMarginsF>
#include <QProcess>
#include <QTemporaryFile>
#include <QWebEnginePage>
#include <QWebEngineView>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QResizeEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFileInfo>
#include <QPainter>
#include <QEventLoop>
#include <QDialog>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QStringConverter>
#include <QSettings>
#include <QSignalBlocker>
#include <QColor>
#include <QFont>
#include <QCoreApplication>
#include <QList>
#include <QPlainTextEdit>
#include <QStackedWidget>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QDialogButtonBox>
#include <cstdio>
#include <QElapsedTimer>

// Embedded XPM icons for classic Word 6.0 look
static const char *bold_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"B c Black",
"BBBB............",
"B...B...........",
"B...B...........",
"BBBB............",
"B...B...........",
"B...B...........",
"BBBB............",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................","................",nullptr
};

static const char *italic_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"I c Black",
"........I.......",
".........I......",
"..........I.....",
"...........I....",
"............I...",
".............I..",
"..............I.",
"...............I",
"..............I.",
".............I..",
"............I...",
"...........I....",
"..........I.....",
".........I......",
"........I.......",
"................",
nullptr
};

static const char *underline_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"U c Black",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"UUUUUUUUUUUUUUUU",
nullptr
};

static const char *alignleft_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"L c Black",
"   L............",
"  L.............",
" L..............",
"L...............",
" L..............",
"  L.............",
"   L............",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
nullptr
};

static const char *aligncenter_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"C c Black",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
".....CCCCCCCC...",
nullptr
};

static const char *alignright_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"R c Black",
"............R   ",
".............R  ",
"..............R ",
"...............R",
"..............R ",
".............R  ",
"............R   ",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
nullptr
};

static const char *justify_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"J c Black",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"JJJJJJJJJJJJJJJJ",
nullptr
};

static const char *bullet_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"o c Black",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"......ooo.......",
nullptr
};

static const char *number_xpm[] = {
"16 16 3 1",
"  c None",
". c None",
"1 c Black",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"................",
"......1.........",
nullptr
};


static const QString kDocumentFilter =
    QStringLiteral("Documents (*.html *.md *.markdown *.txt *.docx);;HTML (*.html);;Markdown (*.md *.markdown *.txt);;Word (*.docx)");

static QString ensureDocumentSuffix(QString fileName)
{
    const QString lower = fileName.toLower();
    if (lower.endsWith(QLatin1String(".html"))
        || lower.endsWith(QLatin1String(".md"))
        || lower.endsWith(QLatin1String(".markdown"))
        || lower.endsWith(QLatin1String(".txt"))
        || lower.endsWith(QLatin1String(".docx")))
        return fileName;
    return fileName + QStringLiteral(".html");
}

class MarkdownHighlighter : public QSyntaxHighlighter {
public:
    explicit MarkdownHighlighter(QTextDocument *parent = nullptr)
        : QSyntaxHighlighter(parent)
    {
        m_heading.setForeground(QColor(QStringLiteral("#4E9A06")));
        m_heading.setFontWeight(QFont::Bold);
        m_bold.setForeground(QColor(QStringLiteral("#CC0000")));
        m_bold.setFontWeight(QFont::Bold);
        m_code.setForeground(QColor(QStringLiteral("#3465A4")));
    }

protected:
    void highlightBlock(const QString &text) override
    {
        static const QRegularExpression headingRe(QStringLiteral("^#{1,6}\\s+.*"));
        static const QRegularExpression boldRe(QStringLiteral("(\\*\\*[^*]+\\*\\*|__[^_]+__)"));
        static const QRegularExpression codeRe(QStringLiteral("`[^`]+`"));
        if (headingRe.match(text).hasMatch())
            setFormat(0, text.size(), m_heading);
        for (auto it = boldRe.globalMatch(text); it.hasNext(); ) {
            const auto mm = it.next();
            setFormat(mm.capturedStart(), mm.capturedLength(), m_bold);
        }
        for (auto it = codeRe.globalMatch(text); it.hasNext(); ) {
            const auto mm = it.next();
            setFormat(mm.capturedStart(), mm.capturedLength(), m_code);
        }
    }

private:
    QTextCharFormat m_heading;
    QTextCharFormat m_bold;
    QTextCharFormat m_code;
};

static bool listenModeEnabled()
{
    const QStringList args = QCoreApplication::arguments();
    if (args.contains(QStringLiteral("--listen"))
        || args.contains(QStringLiteral("--restore-no"))
        || args.contains(QStringLiteral("--restore-yes"))
        || args.contains(QStringLiteral("--save-as"))
        || args.contains(QStringLiteral("--print-info"))
        || args.contains(QStringLiteral("--print-to-file"))
        || args.contains(QStringLiteral("--print-lp")))
        return true;
    const QString env = QString::fromLocal8Bit(qgetenv("MONASTERY_RESTORE")).toLower();
    if (env == QLatin1String("no") || env == QLatin1String("yes")
        || env == QLatin1String("discard") || env == QLatin1String("restore"))
        return true;
    return qEnvironmentVariableIntValue("MONASTERY_LISTEN") != 0;
}

static void listenLog(const char *key, const QString &value)
{
    std::fprintf(stdout, "%s: %s\n", key, qPrintable(value));
    std::fflush(stdout);
}

static QString argValueAfter(const QString &flag)
{
    const QStringList args = QCoreApplication::arguments();
    const int i = args.indexOf(flag);
    if (i >= 0 && i + 1 < args.size() && !args.at(i + 1).startsWith(QLatin1Char('-')))
        return args.at(i + 1);
    return QString();
}

static QString listenPrintToFilePath()
{
    return argValueAfter(QStringLiteral("--print-to-file"));
}

static bool listenPrintLpRequested()
{
    return QCoreApplication::arguments().contains(QStringLiteral("--print-lp"));
}

static bool listenPrintLpExecute()
{
    return qEnvironmentVariableIntValue("MONASTERY_PRINT_LP") != 0
        || qEnvironmentVariableIntValue("SHOIN_PRINT_LP") != 0;
}

static QPageLayout defaultPrintPageLayout()
{
    return QPageLayout(QPageSize(QPageSize::Letter),
                       QPageLayout::Portrait,
                       QMarginsF(0.75, 0.75, 0.75, 0.75),
                       QPageLayout::Inch);
}

static QPageLayout pageLayoutFromPrinter(const QPrinter &printer)
{
    const QPageLayout layout = printer.pageLayout();
    return layout.isValid() ? layout : defaultPrintPageLayout();
}

static QStringList cupsLpArgv(const QString &printerName, int copies, const QString &pdfPath)
{
    QStringList args;
    if (!printerName.isEmpty())
        args << QStringLiteral("-d") << printerName;
    if (copies > 1)
        args << QStringLiteral("-n") << QString::number(copies);
    args << pdfPath;
    return args;
}

static QString formatCommandLine(const QString &program, const QStringList &args)
{
    QStringList parts;
    parts << program;
    parts += args;
    return parts.join(QLatin1Char(' '));
}

static void listenLogPrinters()
{
    const QList<QPrinterInfo> printers = QPrinterInfo::availablePrinters();
    const QString def = QPrinterInfo::defaultPrinterName();
    bool brother = false;
    for (const QPrinterInfo &info : printers) {
        if (info.printerName().contains(QStringLiteral("Brother"), Qt::CaseInsensitive)) {
            brother = true;
            break;
        }
    }
    listenLog("printers", QString::number(printers.size()));
    listenLog("default_printer", def.isEmpty() ? QStringLiteral("(none)") : def);
    listenLog("has_brother", brother ? QStringLiteral("yes") : QStringLiteral("no"));
#ifdef Q_OS_WIN
    listenLog("print_dialog", QStringLiteral("qt"));
#else
    listenLog("print_dialog", printers.isEmpty() ? QStringLiteral("qt") : QStringLiteral("cups"));
#endif
}


static void showFamilyInCombo(QFontComboBox *combo, const QString &family)
{
    if (!combo || family.isEmpty())
        return;
    QSignalBlocker block(combo);
    combo->setCurrentFont(QFont(family));
    if (QString::compare(combo->currentText(), family, Qt::CaseInsensitive) == 0)
        return;
    if (!combo->isEditable())
        combo->setEditable(true);
    combo->setEditText(family);
    if (QString::compare(combo->currentText(), family, Qt::CaseInsensitive) != 0)
        combo->setCurrentText(family);
}

static void showSizeInCombo(QComboBox *combo, int pt)
{
    if (!combo || pt <= 0)
        return;
    QSignalBlocker block(combo);
    const QString s = QString::number(pt);
    if (combo->findText(s) < 0) {
        int i = 0;
        for (; i < combo->count(); ++i) {
            if (combo->itemText(i).toInt() > pt)
                break;
        }
        combo->insertItem(i, s);
    }
    combo->setCurrentText(s);
}


static bool isDocxPath(const QString &path)
{
    return QFileInfo(path).suffix().toLower() == QLatin1String("docx");
}

static QString listenSaveAsPath()
{
    const QStringList args = QCoreApplication::arguments();
    const int i = args.indexOf(QStringLiteral("--save-as"));
    if (i >= 0 && i + 1 < args.size() && !args.at(i + 1).startsWith(QLatin1Char('-')))
        return args.at(i + 1);
    const QString env = QString::fromLocal8Bit(qgetenv("MONASTERY_SAVE_AS"));
    if (!env.isEmpty())
        return env;
    return QString::fromLocal8Bit(qgetenv("LISTEN_SAVE_AS"));
}

static void listenLogDocxPeek(const QString &path)
{
    bool hasCt = false;
    bool hasDoc = false;
    bool leftover = false;
    QString err;
    DocumentIo::docxPeek(path, &hasCt, &hasDoc, &leftover, &err);
    listenLog("has_content_types", hasCt ? QStringLiteral("yes") : QStringLiteral("no"));
    listenLog("has_document_xml", hasDoc ? QStringLiteral("yes") : QStringLiteral("no"));
    listenLog("leftover_html", leftover ? QStringLiteral("yes") : QStringLiteral("no"));
}

// Proof-only: MONASTERY_RESTORE=no or --restore-no. Not the GUI default.
static int scriptedRestoreChoice()
{
    const QString env = QString::fromLocal8Bit(qgetenv("MONASTERY_RESTORE")).toLower();
    if (env == QLatin1String("no") || env == QLatin1String("discard"))
        return 0;
    if (env == QLatin1String("yes") || env == QLatin1String("restore"))
        return 1;
    const QStringList args = QCoreApplication::arguments();
    if (args.contains(QStringLiteral("--restore-no"))
        || args.contains(QStringLiteral("--bench"))
        || args.contains(QStringLiteral("--self-test")))
        return 0;
    if (args.contains(QStringLiteral("--restore-yes")))
        return 1;
    return -1;
}

static bool isSourceDocumentPath(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QLatin1String("md")
        || ext == QLatin1String("markdown")
        || ext == QLatin1String("txt");
}

MonasteryFrame::MonasteryFrame(QWidget *parent) : QWidget(parent), m_currentTheme(themeForId(ThemeId::Leather)) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setMouseTracking(true);  // Enable mouse tracking for cursor changes
    setStyleSheet("QWidget { background-color: #3C2F2F; }");  // Match title bar color for borders
    setFont(QFont("Noto Serif", 12));
    setGeometry(80, 40, 1100, 850);

    createDocsFolder();
    m_currentFilePath.clear();
    m_dragging = false;
    m_resizing = false;
    m_resizeDirection = None;

    createActions();

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0,0,0,0);
    mainLayout->setSpacing(0);

    // titleBar - dark leather like Aureus
    m_titleBar = new QWidget;
    m_titleBar->setStyleSheet("background-color: #3C2F2F;");
    m_titleBar->setFixedHeight(30);
    QHBoxLayout *titleLayout = new QHBoxLayout(m_titleBar);
    titleLayout->setContentsMargins(10,0,10,0);

    m_minBtn = new QPushButton("—");
    m_minBtn->setFixedSize(30,30);
    m_minBtn->setStyleSheet("border: none; background: transparent; color: white;");
    connect(m_minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);
    m_maxBtn = new QPushButton("□");
    m_maxBtn->setFixedSize(30,30);
    m_maxBtn->setStyleSheet("border: none; background: transparent; color: white;");
    connect(m_maxBtn, &QPushButton::clicked, this, [this]() {
        if (isMaximized()) {
            showNormal();
            setGeometry(m_normalGeometry);
        } else {
            m_normalGeometry = geometry();
            showMaximized();
        }
    });
    m_closeBtn = new QPushButton("×");
    m_closeBtn->setFixedSize(30,30);
    m_closeBtn->setStyleSheet("border: none; background: transparent; color: white;");
    connect(m_closeBtn, &QPushButton::clicked, this, [this]() {
        if (m_restoreDialogUp)
            return;
        close();
    });

    m_titleLabel = new QLabel("Monastery — Untitled");
    QFont titleFont("Noto Serif", 10, QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet("color: #D4AF37;");   // gold contrast like Aureus

    QWidget *leftSpacer = new QWidget();
    leftSpacer->setFixedWidth(90);

    titleLayout->addWidget(leftSpacer);
    titleLayout->addStretch();
    titleLayout->addWidget(m_titleLabel);
    titleLayout->addStretch();
    titleLayout->addWidget(m_minBtn);
    titleLayout->addWidget(m_maxBtn);
    titleLayout->addWidget(m_closeBtn);
    mainLayout->addWidget(m_titleBar);

    // menuBar - dark leather with readable menu items
    m_menuBar = new QMenuBar;
    m_menuBar->setStyleSheet("QMenuBar { background-color: #3C2F2F; color: #D4AF37; }"
                             "QMenuBar::item { background-color: transparent; color: #D4AF37; }"
                             "QMenuBar::item:selected { background-color: #5C4A3F; color: #F5E8C7; }"
                             "QMenu { background-color: #3C2F2F; color: #D4AF37; border: 1px solid #5C4A3F; }"
                             "QMenu::item { background-color: transparent; color: #D4AF37; }"
                             "QMenu::item:selected { background-color: #5C4A3F; color: #F5E8C7; }");
    QMenu *fileMenu = m_menuBar->addMenu("&File");
    fileMenu->addAction(m_newAction);
    fileMenu->addAction(m_openAction);
    fileMenu->addAction(m_saveAction);
    fileMenu->addAction(m_saveAsAction);
    fileMenu->addAction(m_printAction);
    fileMenu->addSeparator();
    fileMenu->addAction(m_exitAction);
    foreach (QAction *action, fileMenu->actions()) {
        action->setIconVisibleInMenu(false);
    }
    QMenu *editMenu = m_menuBar->addMenu("&Edit");
    editMenu->addAction(m_undoAction);
    editMenu->addAction(m_redoAction);
    editMenu->addSeparator();
    editMenu->addAction(m_cutAction);
    editMenu->addAction(m_copyAction);
    editMenu->addAction(m_pasteAction);
    editMenu->addSeparator();
    editMenu->addAction(m_findAction);
    editMenu->addAction(m_replaceAction);
    editMenu->addSeparator();
    editMenu->addAction(m_pageBreakAction);
    editMenu->addAction(m_checklistAction);
    QMenu *styleMenu = editMenu->addMenu("Paragraph &Style");
    styleMenu->addAction(m_styleNormalAction);
    styleMenu->addAction(m_styleH1Action);
    styleMenu->addAction(m_styleH2Action);
    styleMenu->addAction(m_styleH3Action);
    editMenu->addSeparator();
    editMenu->addAction(m_narrowMarginsAction);
    QMenu *tableMenu = m_menuBar->addMenu("&Table");
    tableMenu->addAction(m_insertTableAction);
    tableMenu->addSeparator();
    tableMenu->addAction(m_tableAddRowAboveAction);
    tableMenu->addAction(m_tableAddRowBelowAction);
    tableMenu->addAction(m_tableAddColLeftAction);
    tableMenu->addAction(m_tableAddColRightAction);
    tableMenu->addSeparator();
    tableMenu->addAction(m_tableDelRowAction);
    tableMenu->addAction(m_tableDelColAction);
    tableMenu->addAction(m_tableDelTableAction);

    QMenu *viewMenu = m_menuBar->addMenu("&View");
    viewMenu->addAction(m_focusModeAction);

    QMenu *themeMenu = m_menuBar->addMenu("&Theme");
    m_themeGroup = new QActionGroup(this);
    m_themeGroup->setExclusive(true);
    for (const Theme &th : allThemes()) {
        QAction *action = themeMenu->addAction(th.name);
        action->setCheckable(true);
        action->setData(th.id);
        m_themeGroup->addAction(action);
        const ThemeId id = th.themeId;
        connect(action, &QAction::triggered, this, [this, id](bool checked) {
            if (checked) {
                // A manual pick overrides "Follow BushidOS theme".
                QSettings s(QStringLiteral("Monastery"), QStringLiteral("Monastery"));
                s.setValue(QStringLiteral("followBushidos"), false);
                if (m_followBushidosAction) {
                    const QSignalBlocker b(m_followBushidosAction);
                    m_followBushidosAction->setChecked(false);
                }
                applyTheme(id);
            }
        });
    }
    themeMenu->addSeparator();
    m_followBushidosAction = themeMenu->addAction(QStringLiteral("Follow BushidOS theme"));
    m_followBushidosAction->setCheckable(true);
    m_followBushidosAction->setToolTip(QStringLiteral("Use BushidOS Neon automatically when the desktop theme is BushidOS-Neon"));
    connect(m_followBushidosAction, &QAction::toggled, this, [this](bool on) {
        QSettings s(QStringLiteral("Monastery"), QStringLiteral("Monastery"));
        s.setValue(QStringLiteral("followBushidos"), on);
        const ThemeId saved = themeIdFromString(s.value(QStringLiteral("theme"), QStringLiteral("leather")).toString());
        applyTheme(on && bushidosNeonActive() ? ThemeId::Neon : saved, false);
    });

    mainLayout->addWidget(m_menuBar);

    // toolBar - leather theme with readable elements
    m_toolBar = new QToolBar;
    m_toolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_toolBar->setIconSize(QSize(16, 16));
    m_toolBar->setStyleSheet("QToolBar {"
                             "  background-color: #6F5A4A;"
                             "  border-left: 8px solid #3C2F2F;"
                             "  border-right: 8px solid #3C2F2F;"
                             "  border-top: 0;"
                             "  border-bottom: 0;"
                             "  padding: 4px 0;"
                             "}"
                             "QToolButton { background-color: transparent; border: none; padding: 2px; }"
                             "QToolButton:hover { background-color: #8B7355; border-radius: 2px; }"
                             "QToolButton:pressed { background-color: #5C4A3F; }"
                             "QComboBox { background-color: #5C4A3F; color: #F5E8C7; border: 1px solid #8B7355; border-radius: 2px; padding: 2px; min-width: 60px; }"
                             "QComboBox:hover { background-color: #8B7355; }"
                             "QComboBox::drop-down { border: none; background-color: #5C4A3F; }"
                             "QComboBox::down-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-top: 4px solid #F5E8C7; margin-right: 4px; }"
                             "QComboBox QAbstractItemView { background-color: #3C2F2F; color: #F5E8C7; border: 1px solid #5C4A3F; selection-background-color: #8B7355; }");

    // Set icons (keep all the existing icon lines exactly as they are)
    m_boldAction->setIcon(QIcon(":/icons/bold.png"));
    m_italicAction->setIcon(QIcon(":/icons/italic.png"));
    m_underlineAction->setIcon(QIcon(":/icons/underline.png"));
    m_alignLeftAction->setIcon(QIcon(":/icons/alignleft.png"));
    m_alignCenterAction->setIcon(QIcon(":/icons/aligncenter.png"));
    m_alignRightAction->setIcon(QIcon(":/icons/alignright.png"));
    m_justifyAction->setIcon(QIcon(":/icons/justify.png"));
    m_bulletAction->setIcon(QIcon(":/icons/bullet.png"));
    m_numberAction->setIcon(QIcon(":/icons/numbered.png"));
    m_checklistAction->setIcon(QIcon(":/icons/checklist.png"));
    m_toolBar->addAction(m_newAction);
    m_toolBar->addAction(m_openAction);
    m_toolBar->addAction(m_saveAction);
    m_toolBar->addSeparator();
    m_styleCombo = new QComboBox();
    m_styleCombo->addItem(QStringLiteral("Normal"), QStringLiteral("p"));
    m_styleCombo->addItem(QStringLiteral("Heading 1"), QStringLiteral("h1"));
    m_styleCombo->addItem(QStringLiteral("Heading 2"), QStringLiteral("h2"));
    m_styleCombo->addItem(QStringLiteral("Heading 3"), QStringLiteral("h3"));
    m_styleCombo->setToolTip(QStringLiteral("Paragraph Style"));
    connect(m_styleCombo, QOverload<int>::of(&QComboBox::activated), this, &MonasteryFrame::onStyleChanged);
    m_toolBar->addWidget(m_styleCombo);
    m_fontCombo = new QFontComboBox();
    m_fontCombo->setEditable(true);
    m_fontCombo->setCurrentFont(QFont("Noto Serif"));
    connect(m_fontCombo, &QComboBox::textActivated, this, &MonasteryFrame::onFontChanged);
    m_toolBar->addWidget(m_fontCombo);
    m_sizeCombo = new QComboBox();
    m_sizeCombo->addItems({"8", "10", "12", "14", "16", "18", "20", "24", "28", "32"});
    m_sizeCombo->setCurrentText("12");
    connect(m_sizeCombo, &QComboBox::textActivated, this, &MonasteryFrame::onSizeChanged);
    m_toolBar->addWidget(m_sizeCombo);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_boldAction);
    m_toolBar->addAction(m_italicAction);
    m_toolBar->addAction(m_underlineAction);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_alignLeftAction);
    m_toolBar->addAction(m_alignCenterAction);
    m_toolBar->addAction(m_alignRightAction);
    m_toolBar->addAction(m_justifyAction);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_bulletAction);
    m_toolBar->addAction(m_numberAction);
    m_toolBar->addAction(m_checklistAction);
    mainLayout->addWidget(m_toolBar);

    // editor: HTML parchment + markdown source (QStackedWidget; WebEngine stays)
    m_editorStack = new QStackedWidget(this);
    m_editor = new MonasteryEditor(m_editorStack);
    m_mdEdit = new QPlainTextEdit(m_editorStack);
    {
        QFont mono;
        mono.setFamilies({QStringLiteral("DejaVu Sans Mono"), QStringLiteral("Liberation Mono"),
                          QStringLiteral("Courier New"), QStringLiteral("monospace")});
        mono.setPointSize(12);
        m_mdEdit->setFont(mono);
    }
    m_mdEdit->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_mdEdit->setTabStopDistance(32);
    m_mdEdit->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background-color: #1e1a17; color: #F5E8C7; border: none;"
        " selection-background-color: #5C4A3F; }"));
    new MarkdownHighlighter(m_mdEdit->document());
    connect(m_mdEdit, &QPlainTextEdit::modificationChanged, this, [this](bool) {
        updateTitleBar();
    });
    connect(m_mdEdit, &QPlainTextEdit::textChanged, this, [this]() {
        if (isMarkdownMode())
            updateWordCount();
    });
    m_editorStack->addWidget(m_editor);
    m_editorStack->addWidget(m_mdEdit);
    m_editorStack->setCurrentWidget(m_editor);
    mainLayout->addWidget(m_editorStack, 1);
    connect(m_editor, &MonasteryEditor::wordCountChanged, this, [this](int count) {
        m_wordCountLabel->setText(QString("Words: %1").arg(count));
    });
    connect(m_editor, &MonasteryEditor::selectionFontChanged, this, &MonasteryFrame::onSelectionFontChanged);
    connect(m_editor, &MonasteryEditor::selectionStyleChanged, this, &MonasteryFrame::onSelectionStyleChanged);
    connect(m_editor, &MonasteryEditor::dirtyChanged, this, [this](bool) {
        updateTitleBar();
    });
    connect(m_editor, &MonasteryEditor::ready, this, [this](bool ok) {
        if (ok) {
            m_editor->applyTheme(m_currentTheme);
            if (m_narrowMargins) {
                m_editor->webView()->page()->runJavaScript(
                    QStringLiteral("var p = document.querySelector('.page'); if (p) p.style.padding = '0.5in 0.5in';"));
            }
            const bool hasAutosave = QFileInfo::exists(m_docsDir + QStringLiteral("/Monastery_AutoSave.html"));
            QTimer::singleShot(hasAutosave ? 150 : 0, this, &MonasteryFrame::maybeRestoreAutosave);
        }
    });
    connect(m_editor->webView()->page(), &QWebEnginePage::pdfPrintingFinished,
            this, &MonasteryFrame::onPdfPrintingFinished);

    // statusBar - dark leather + permanent word count
    m_statusBar = new QStatusBar;
    m_statusBar->setSizeGripEnabled(true);
    m_statusBar->setStyleSheet("background-color: #3C2F2F; color: #D4AF37;");
    m_statusBar->setFont(QFont("Noto Serif", 8));
    m_wordCountLabel = new QLabel("Words: 0");
    m_wordCountLabel->setAlignment(Qt::AlignRight);
    m_statusBar->addPermanentWidget(m_wordCountLabel);
    mainLayout->addWidget(m_statusBar);

    setLayout(mainLayout);

    // Global stylesheet and widget styling are applied once by applyTheme() below.
    setWindowIcon(QIcon(":/icons/monastery.png"));

    setMinimumSize(680, 460);  // lets us shrink freely while keeping UI usable
    m_normalGeometry = geometry();

    m_autoSaveTimer = new QTimer(this);
    connect(m_autoSaveTimer, &QTimer::timeout, this, &MonasteryFrame::onAutoSave);
    m_autoSaveTimer->start(30000);  // 30 seconds

    // Route everything through the web editor
    connect(m_undoAction, &QAction::triggered, this, [this]() {
        if (isMarkdownMode()) { m_mdEdit->undo(); return; }
        m_editor->execCommand("undo");
    });
    connect(m_redoAction, &QAction::triggered, this, [this]() {
        if (isMarkdownMode()) { m_mdEdit->redo(); return; }
        m_editor->execCommand("redo");
    });
    connect(m_cutAction, &QAction::triggered, this, [this]() {
        if (isMarkdownMode()) { m_mdEdit->cut(); return; }
        m_editor->execCommand("cut");
    });
    connect(m_copyAction, &QAction::triggered, this, [this]() {
        if (isMarkdownMode()) { m_mdEdit->copy(); return; }
        m_editor->execCommand("copy");
    });
    connect(m_pasteAction, &QAction::triggered, this, [this]() {
        if (isMarkdownMode()) { m_mdEdit->paste(); return; }
        m_editor->execCommand("paste");
    });

    // Label refresh is callback-only; the editor polls JS without QEventLoop.
    m_wordCountPollTimer = new QTimer(this);
    m_wordCountPollTimer->setInterval(1500);
    connect(m_wordCountPollTimer, &QTimer::timeout, this, [this]() { if (isMarkdownMode()) updateWordCount(); });  // lite: markdown only; rich-text count comes from wordCountChanged
    m_wordCountPollTimer->start();

    // Install event filter on child widgets for cursor updates
    m_titleBar->installEventFilter(this);
    m_menuBar->installEventFilter(this);
    m_toolBar->installEventFilter(this);
    m_statusBar->installEventFilter(this);

    m_statusBar->showMessage("Ready");
    updateWordCount();

    QSettings settings(QStringLiteral("Monastery"), QStringLiteral("Monastery"));
    const bool followBushidos = settings.value(QStringLiteral("followBushidos"), true).toBool();
    if (m_followBushidosAction) {
        const QSignalBlocker blocker(m_followBushidosAction);
        m_followBushidosAction->setChecked(followBushidos);
    }
    const ThemeId savedTheme = themeIdFromString(settings.value(QStringLiteral("theme"), QStringLiteral("leather")).toString());
    if (followBushidos && bushidosNeonActive())
        applyTheme(ThemeId::Neon, false);   // auto: never overwrite the saved manual theme
    else
        applyTheme(savedTheme);
}

MonasteryFrame::~MonasteryFrame() {
    // Qt handles cleanup
}

QString MonasteryFrame::getRealAppDir() {
    QByteArray appImage = qgetenv("APPIMAGE");
    if (!appImage.isEmpty()) {
        return QFileInfo(QString::fromUtf8(appImage)).absolutePath();
    } else {
        return QApplication::applicationDirPath();
    }
}

void MonasteryFrame::createDocsFolder() {
    const QStringList args = QCoreApplication::arguments();
    const bool isolatedMode = args.contains(QStringLiteral("--self-test"))
                              || args.contains(QStringLiteral("--bench"));
    const QString envDocs = QString::fromLocal8Bit(qgetenv("MONASTERY_DOCS_DIR")).trimmed();
    if (!envDocs.isEmpty()) {
        m_docsDir = envDocs;
    } else if (isolatedMode) {
        m_tempDocsDir = std::make_unique<QTemporaryDir>(
            QDir::tempPath() + QStringLiteral("/monastery-isolated-docs-XXXXXX"));
        if (m_tempDocsDir->isValid()) {
            m_docsDir = m_tempDocsDir->path();
        } else {
            m_docsDir = QDir::tempPath() + QStringLiteral("/monastery-isolated-docs-")
                        + QString::number(QCoreApplication::applicationPid());
        }
    } else {
        m_docsDir = getRealAppDir() + QStringLiteral("/Docs");
    }
    QDir().mkpath(m_docsDir);
}

void MonasteryFrame::createActions() {
    m_newAction = new QAction("&New", this);
    m_newAction->setIcon(QIcon(":/icons/new.png"));
    m_newAction->setShortcut(QKeySequence::New);
    connect(m_newAction, &QAction::triggered, this, &MonasteryFrame::onNew);

    m_openAction = new QAction("&Open", this);
    m_openAction->setIcon(QIcon(":/icons/open.png"));
    m_openAction->setShortcut(QKeySequence::Open);
    connect(m_openAction, &QAction::triggered, this, &MonasteryFrame::onOpen);

    m_saveAction = new QAction("&Save", this);
    m_saveAction->setIcon(QIcon(":/icons/save.png"));
    m_saveAction->setShortcut(QKeySequence::Save);
    connect(m_saveAction, &QAction::triggered, this, &MonasteryFrame::onSave);

    m_saveAsAction = new QAction("Save &As...", this);
    m_saveAsAction->setIcon(QIcon::fromTheme("document-save-as"));
    m_saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(m_saveAsAction, &QAction::triggered, this, &MonasteryFrame::onSaveAs);

    m_printAction = new QAction("&Print", this);
    m_printAction->setShortcut(QKeySequence::Print);
    connect(m_printAction, &QAction::triggered, this, &MonasteryFrame::onPrint);

    m_exitAction = new QAction("E&xit", this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    connect(m_exitAction, &QAction::triggered, this, &MonasteryFrame::onExit);

    m_boldAction = new QAction(this);
    m_boldAction->setCheckable(true);
    m_boldAction->setToolTip("Bold");
    m_boldAction->setShortcut(QKeySequence("Ctrl+B"));
    connect(m_boldAction, &QAction::triggered, this, &MonasteryFrame::onBold);

    m_italicAction = new QAction(this);
    m_italicAction->setCheckable(true);
    m_italicAction->setToolTip("Italic");
    m_italicAction->setShortcut(QKeySequence("Ctrl+I"));
    connect(m_italicAction, &QAction::triggered, this, &MonasteryFrame::onItalic);

    m_underlineAction = new QAction(this);
    m_underlineAction->setCheckable(true);
    m_underlineAction->setToolTip("Underline");
    m_underlineAction->setShortcut(QKeySequence("Ctrl+U"));
    connect(m_underlineAction, &QAction::triggered, this, &MonasteryFrame::onUnderline);

    QActionGroup *alignGroup = new QActionGroup(this);

    m_alignLeftAction = new QAction(this);
    m_alignLeftAction->setCheckable(true);
    m_alignLeftAction->setToolTip("Align Left");
    connect(m_alignLeftAction, &QAction::triggered, this, &MonasteryFrame::onAlignLeft);
    alignGroup->addAction(m_alignLeftAction);

    m_alignCenterAction = new QAction(this);
    m_alignCenterAction->setCheckable(true);
    m_alignCenterAction->setToolTip("Align Center");
    connect(m_alignCenterAction, &QAction::triggered, this, &MonasteryFrame::onAlignCenter);
    alignGroup->addAction(m_alignCenterAction);

    m_alignRightAction = new QAction(this);
    m_alignRightAction->setCheckable(true);
    m_alignRightAction->setToolTip("Align Right");
    connect(m_alignRightAction, &QAction::triggered, this, &MonasteryFrame::onAlignRight);
    alignGroup->addAction(m_alignRightAction);

    m_justifyAction = new QAction(this);
    m_justifyAction->setCheckable(true);
    m_justifyAction->setToolTip("Justify");
    connect(m_justifyAction, &QAction::triggered, this, &MonasteryFrame::onJustify);
    alignGroup->addAction(m_justifyAction);

    m_bulletAction = new QAction(this);
    m_bulletAction->setToolTip("Bulleted List");
    connect(m_bulletAction, &QAction::triggered, this, &MonasteryFrame::onBulletList);

    m_numberAction = new QAction(this);
    m_numberAction->setToolTip("Numbered List");
    connect(m_numberAction, &QAction::triggered, this, &MonasteryFrame::onNumberedList);

    m_checklistAction = new QAction(this);
    m_checklistAction->setToolTip("Checklist");
    connect(m_checklistAction, &QAction::triggered, this, &MonasteryFrame::onChecklist);

    m_undoAction = new QAction("Undo", this);
    m_undoAction->setShortcut(QKeySequence::Undo);

    m_redoAction = new QAction("Redo", this);
    m_redoAction->setShortcut(QKeySequence::Redo);

    m_cutAction = new QAction("Cu&t", this);
    m_cutAction->setShortcut(QKeySequence::Cut);

    m_copyAction = new QAction("&Copy", this);
    m_copyAction->setShortcut(QKeySequence::Copy);

    m_pasteAction = new QAction("&Paste", this);
    m_pasteAction->setShortcut(QKeySequence::Paste);

    m_pageBreakAction = new QAction("Insert Page &Break", this);
    connect(m_pageBreakAction, &QAction::triggered, this, &MonasteryFrame::onInsertPageBreak);

    m_insertTableAction = new QAction("&Insert Table...", this);
    connect(m_insertTableAction, &QAction::triggered, this, &MonasteryFrame::onInsertTable);

    m_tableAddRowAboveAction = new QAction("Add Row &Above", this);
    connect(m_tableAddRowAboveAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("addRowAbove")); });

    m_tableAddRowBelowAction = new QAction("Add Row &Below", this);
    connect(m_tableAddRowBelowAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("addRowBelow")); });

    m_tableAddColLeftAction = new QAction("Add Column &Left", this);
    connect(m_tableAddColLeftAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("addColLeft")); });

    m_tableAddColRightAction = new QAction("Add Column &Right", this);
    connect(m_tableAddColRightAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("addColRight")); });

    m_tableDelRowAction = new QAction("Delete &Row", this);
    connect(m_tableDelRowAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("deleteRow")); });

    m_tableDelColAction = new QAction("Delete &Column", this);
    connect(m_tableDelColAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("deleteCol")); });

    m_tableDelTableAction = new QAction("Delete &Table", this);
    connect(m_tableDelTableAction, &QAction::triggered, this, [this]() { onTableOp(QStringLiteral("deleteTable")); });

    m_styleNormalAction = new QAction("&Normal", this);
    m_styleNormalAction->setShortcut(QKeySequence("Ctrl+Alt+0"));
    connect(m_styleNormalAction, &QAction::triggered, this, [this]() {
        if (!isMarkdownMode()) {
            m_editor->applyBlockStyle(QStringLiteral("p"));
            onSelectionStyleChanged(QStringLiteral("p"));
        }
    });

    m_styleH1Action = new QAction("Heading &1", this);
    m_styleH1Action->setShortcut(QKeySequence("Ctrl+Alt+1"));
    connect(m_styleH1Action, &QAction::triggered, this, [this]() {
        if (!isMarkdownMode()) {
            m_editor->applyBlockStyle(QStringLiteral("h1"));
            onSelectionStyleChanged(QStringLiteral("h1"));
        }
    });

    m_styleH2Action = new QAction("Heading &2", this);
    m_styleH2Action->setShortcut(QKeySequence("Ctrl+Alt+2"));
    connect(m_styleH2Action, &QAction::triggered, this, [this]() {
        if (!isMarkdownMode()) {
            m_editor->applyBlockStyle(QStringLiteral("h2"));
            onSelectionStyleChanged(QStringLiteral("h2"));
        }
    });

    m_styleH3Action = new QAction("Heading &3", this);
    m_styleH3Action->setShortcut(QKeySequence("Ctrl+Alt+3"));
    connect(m_styleH3Action, &QAction::triggered, this, [this]() {
        if (!isMarkdownMode()) {
            m_editor->applyBlockStyle(QStringLiteral("h3"));
            onSelectionStyleChanged(QStringLiteral("h3"));
        }
    });

    m_narrowMarginsAction = new QAction("Narrow Margins", this);
    m_narrowMarginsAction->setCheckable(true);
    m_narrowMarginsAction->setChecked(false);
    connect(m_narrowMarginsAction, &QAction::triggered, this, &MonasteryFrame::onToggleNarrowMargins);

    m_findAction = new QAction("&Find...", this);
    m_findAction->setShortcut(QKeySequence::Find);
    m_findAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_findAction, &QAction::triggered, this, &MonasteryFrame::onFind);
    addAction(m_findAction);

    m_replaceAction = new QAction("Find && &Replace...", this);
    m_replaceAction->setShortcut(QKeySequence("Ctrl+H"));
    m_replaceAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_replaceAction, &QAction::triggered, this, &MonasteryFrame::onReplace);
    addAction(m_replaceAction);

    m_focusModeAction = new QAction("&Focus Mode", this);
    m_focusModeAction->setCheckable(true);
    m_focusModeAction->setShortcut(QKeySequence(Qt::Key_F11));
    m_focusModeAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(m_focusModeAction, &QAction::triggered, this, &MonasteryFrame::onToggleFocusMode);
    addAction(m_focusModeAction);
}

void MonasteryFrame::createMenus() {
    // Menus are created in constructor
}

void MonasteryFrame::createToolBar() {
    // Toolbar is created in constructor
}

void MonasteryFrame::createStatusBar() {
    // Status bar is created in constructor
}

void MonasteryFrame::onNew() {
    if (!confirmProceedIfDirty())
        return;
    setMarkdownMode(false);
    m_editor->setHtml("<p></p>");
    m_currentFilePath.clear();
    m_lastAutosavedRev = -1;
    m_editor->markClean();
    if (m_mdEdit) {
        QSignalBlocker block(m_mdEdit);
        m_mdEdit->clear();
        m_mdEdit->document()->setModified(false);
    }
    updateTitleBar();
    m_statusBar->showMessage("New document created");
    updateWordCount();
}

void MonasteryFrame::onOpen() {
    if (!confirmProceedIfDirty())
        return;

    QString fileName = QFileDialog::getOpenFileName(this, "Open", m_docsDir, kDocumentFilter, nullptr, QFileDialog::DontUseNativeDialog);
    if (fileName.isEmpty()) return;
    openPath(fileName);
}

void MonasteryFrame::onSave() {
    saveNow();
}

void MonasteryFrame::onExit() {
    if (m_restoreDialogUp)
        return;
    close();
}

void MonasteryFrame::onAutoSave() {
    if (isMarkdownMode()) {
        if (!m_mdEdit || !m_mdEdit->document()->isModified())
            return;
        const int rev = m_mdEdit->document()->revision();
        if (rev == m_lastAutosavedMdRev)
            return;
        const QString dest = hasNamedDocument()
            ? (QFileInfo(m_currentFilePath).absolutePath() + "/"
               + QFileInfo(m_currentFilePath).completeBaseName() + "_autosave.md")
            : (m_docsDir + "/Monastery_AutoSave.md");
        QString err;
        if (DocumentIo::writeTextAtomic(dest, m_mdEdit->toPlainText().toUtf8(), &err)) {
            m_lastAutosavedMdRev = rev;
            m_statusBar->showMessage("Auto-saved to " + dest);
        }
        return;
    }
    m_editor->fetchHtmlIfDirtySince(m_lastAutosavedRev, [this, guard = QPointer<MonasteryFrame>(this)](bool changed, qint64 rev, const QString &html) {
        if (!guard || !changed)
            return;
        if (wouldClobberManuscript(html)) {
            m_statusBar->showMessage("Autosave skipped — empty or incomplete editor content");
            return;
        }
        const QString fileName = hasNamedDocument()
            ? autosaveSidecarPath()
            : (m_docsDir + "/Monastery_AutoSave.html");
        if (writeHtmlFile(fileName, html)) {
            m_lastAutosavedRev = rev;
            m_statusBar->showMessage("Auto-saved to " + fileName);
        }
    });
}

void MonasteryFrame::onPrint() {
    // Heap-owned so the Windows path can hand it to the async WebEngine print job.
    auto printerOwner = std::make_unique<QPrinter>(QPrinter::HighResolution);
    QPrinter &printer = *printerOwner;
    const QString defName = QPrinterInfo::defaultPrinterName();
    if (!defName.isEmpty())
        printer.setPrinterName(defName);
    printer.setPageLayout(defaultPrintPageLayout());

    QPrintDialog dialog(&printer, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    if (isMarkdownMode()) {
        if (m_mdEdit)
            m_mdEdit->print(&printer);
        m_statusBar->showMessage("Printed");
        return;
    }

    const QPageLayout layout = pageLayoutFromPrinter(printer);
    const bool toFile = printer.outputFormat() == QPrinter::PdfFormat
                        || !printer.outputFileName().isEmpty();
    if (toFile) {
        QString fileName = printer.outputFileName();
        if (fileName.isEmpty())
            return;
        if (!fileName.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
            fileName += QStringLiteral(".pdf");
        m_editor->webView()->page()->printToPdf(fileName, layout);
        m_statusBar->showMessage("Printing to file: " + fileName);
        return;
    }

#ifdef Q_OS_WIN
    // Windows has no CUPS/lp: render the page straight to the chosen printer.
    {
        QWebEngineView *view = m_editor->webView();
        QPrinter *winPrinter = printerOwner.release();
        auto conn = std::make_shared<QMetaObject::Connection>();
        *conn = connect(view, &QWebEngineView::printFinished, this,
                        [this, winPrinter, conn](bool ok) {
            QObject::disconnect(*conn);
            delete winPrinter;
            if (ok) {
                m_statusBar->showMessage("Sent to printer");
            } else {
                m_statusBar->showMessage("Print failed");
                QMessageBox::warning(this, "Print Failed", "Could not print the document.");
            }
        });
        view->print(winPrinter);
        m_statusBar->showMessage("Printing...");
        return;
    }
#endif

    if (m_printTemp) {
        m_printTemp->deleteLater();
        m_printTemp = nullptr;
    }
    auto *tmp = new QTemporaryFile(QDir::tempPath() + QStringLiteral("/monastery-print-XXXXXX.pdf"), this);
    tmp->setAutoRemove(true);
    if (!tmp->open()) {
        delete tmp;
        QMessageBox::warning(this, "Print Failed", "Could not create a temporary PDF.");
        return;
    }
    const QString tmpPath = tmp->fileName();
    tmp->close();
    m_printTemp = tmp;
    m_pendingLpPdf = tmpPath;
    m_pendingLpPrinter = printer.printerName();
    m_pendingLpCopies = qMax(1, printer.copyCount());
    m_editor->webView()->page()->printToPdf(tmpPath, layout);
    m_statusBar->showMessage("Printing...");
}

void MonasteryFrame::onPdfPrintingFinished(const QString &path, bool success)
{
    if (listenModeEnabled())
        listenLog("pdf_print", success ? QStringLiteral("success") : QStringLiteral("fail"));

    const bool cupsJob = !m_pendingLpPdf.isEmpty() && path == m_pendingLpPdf;
    if (cupsJob) {
        const QString pdf = m_pendingLpPdf;
        const QString printerName = m_pendingLpPrinter;
        const int copies = m_pendingLpCopies;
        m_pendingLpPdf.clear();
        m_pendingLpPrinter.clear();
        m_pendingLpCopies = 1;

        auto cleanupTemp = [this]() {
            if (m_printTemp) {
                m_printTemp->deleteLater();
                m_printTemp = nullptr;
            }
        };

        if (!success) {
            cleanupTemp();
            if (!listenModeEnabled())
                QMessageBox::warning(this, "Print Failed",
                                     "Could not render the page for printing.");
            if (m_listenPrintPending)
                requestListenQuit();
            return;
        }

        const QStringList args = cupsLpArgv(printerName, copies, pdf);
        if (listenModeEnabled())
            listenLog("lp_argv", formatCommandLine(QStringLiteral("lp"), args));

        const bool allowLp = !listenModeEnabled() || listenPrintLpExecute();
        if (!allowLp) {
            listenLog("lp_dry_run", QStringLiteral("yes"));
            cleanupTemp();
            if (m_listenPrintPending)
                requestListenQuit();
            return;
        }

        QProcess *lp = new QProcess(this);
        connect(lp, &QProcess::finished, this,
                [this, lp](int code, QProcess::ExitStatus st) {
            const QByteArray err = lp->readAllStandardError();
            lp->deleteLater();
            if (m_printTemp) {
                m_printTemp->deleteLater();
                m_printTemp = nullptr;
            }
            if (code != 0 || st != QProcess::NormalExit) {
                if (!listenModeEnabled()) {
                    const QString msg = err.isEmpty()
                        ? QStringLiteral("lp failed")
                        : QString::fromLocal8Bit(err);
                    QMessageBox::warning(this, "Print Failed", msg);
                } else {
                    listenLog("lp_error", err.isEmpty() ? QStringLiteral("lp failed")
                                                        : QString::fromLocal8Bit(err));
                }
            } else {
                m_statusBar->showMessage("Sent to printer");
                if (listenModeEnabled())
                    listenLog("lp_sent", QStringLiteral("yes"));
            }
            if (m_listenPrintPending)
                requestListenQuit();
        });
        lp->start(QStringLiteral("lp"), args);
        if (!lp->waitForStarted(3000)) {
            if (!listenModeEnabled())
                QMessageBox::warning(this, "Print Failed", "Could not start lp.");
            else
                listenLog("lp_error", QStringLiteral("could not start lp"));
            lp->deleteLater();
            if (m_printTemp) {
                m_printTemp->deleteLater();
                m_printTemp = nullptr;
            }
            if (m_listenPrintPending)
                requestListenQuit();
        }
        return;
    }

    if (!success) {
        if (!listenModeEnabled())
            QMessageBox::warning(this, "Print Failed",
                                 "Could not write the print file:\n" + path);
    } else {
        m_statusBar->showMessage("Printed to: " + path);
    }

    if (m_listenPrintPending)
        requestListenQuit();
}

bool MonasteryFrame::maybeStartListenPrint()
{
    if (listenPrintLpRequested()) {
        const QString def = QPrinterInfo::defaultPrinterName();
        const QStringList args = cupsLpArgv(def, 1, QStringLiteral("/tmp/monastery-print.pdf"));
        listenLog("lp_argv", formatCommandLine(QStringLiteral("lp"), args));
        listenLog("lp_dry_run", QStringLiteral("yes"));
    }

    const QString dest = listenPrintToFilePath();
    if (dest.isEmpty())
        return false;

    if (isMarkdownMode()) {
        if (!m_mdEdit)
            return false;
        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(dest);
        printer.setPageLayout(defaultPrintPageLayout());
        m_mdEdit->print(&printer);
        const bool ok = QFileInfo(dest).exists() && QFileInfo(dest).size() > 0;
        listenLog("pdf_print", ok ? QStringLiteral("success") : QStringLiteral("fail"));
        return false;
    }
    if (!m_editor || !m_editor->webView() || !m_editor->webView()->page())
        return false;
    m_listenPrintPending = true;
    m_editor->webView()->page()->printToPdf(dest, defaultPrintPageLayout());
    m_statusBar->showMessage("Printing to file: " + dest);
    return true;
}


void MonasteryFrame::onInsertPageBreak() {
    if (isMarkdownMode())
        return;
    m_editor->execCommand("insertHTML",
        "<div class=\"page-break\" style=\"page-break-after: always; border: none; border-top: 1px dashed #8B7355; margin: 30px 0;\"></div>");
}

void MonasteryFrame::onInsertTable() {
    if (isMarkdownMode())
        return;
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Insert Table"));
    QVBoxLayout *lay = new QVBoxLayout(&dlg);

    QHBoxLayout *rowRow = new QHBoxLayout;
    rowRow->addWidget(new QLabel(QStringLiteral("Rows:")));
    QSpinBox *rowsSpin = new QSpinBox(&dlg);
    rowsSpin->setRange(1, 30);
    rowsSpin->setValue(3);
    rowRow->addWidget(rowsSpin);
    lay->addLayout(rowRow);

    QHBoxLayout *colRow = new QHBoxLayout;
    colRow->addWidget(new QLabel(QStringLiteral("Columns:")));
    QSpinBox *colsSpin = new QSpinBox(&dlg);
    colsSpin->setRange(1, 12);
    colsSpin->setValue(3);
    colRow->addWidget(colsSpin);
    lay->addLayout(colRow);

    QCheckBox *headerCheck = new QCheckBox(QStringLiteral("Include header row"), &dlg);
    headerCheck->setChecked(true);
    lay->addWidget(headerCheck);

    QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return;
    m_editor->insertTable(rowsSpin->value(), colsSpin->value(), headerCheck->isChecked());
    m_statusBar->showMessage(QStringLiteral("Inserted %1x%2 table").arg(rowsSpin->value()).arg(colsSpin->value()));
}

void MonasteryFrame::onTableOp(const QString &op) {
    if (isMarkdownMode())
        return;
    if (op == QLatin1String("deleteTable") && !listenModeEnabled()) {
        const auto reply = QMessageBox::question(
            this,
            QStringLiteral("Delete Table"),
            QStringLiteral("Delete the entire table?"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (reply != QMessageBox::Yes)
            return;
    }
    m_editor->tableOperation(op, [this, guard = QPointer<MonasteryFrame>(this)](bool ok) {
        if (!guard) return;
        if (!ok)
            m_statusBar->showMessage(QStringLiteral("Place the cursor inside a table first"));
    });
}

void MonasteryFrame::onBold() { if (!isMarkdownMode()) m_editor->execCommand("bold"); }

void MonasteryFrame::onItalic()        { if (!isMarkdownMode()) m_editor->execCommand("italic"); }
void MonasteryFrame::onUnderline()     { if (!isMarkdownMode()) m_editor->execCommand("underline"); }

void MonasteryFrame::onAlignLeft()   { if (!isMarkdownMode()) m_editor->execCommand("justifyLeft"); }
void MonasteryFrame::onAlignCenter() { if (!isMarkdownMode()) m_editor->execCommand("justifyCenter"); }
void MonasteryFrame::onAlignRight()  { if (!isMarkdownMode()) m_editor->execCommand("justifyRight"); }
void MonasteryFrame::onJustify()     { if (!isMarkdownMode()) m_editor->execCommand("justifyFull"); }

void MonasteryFrame::onBulletList()    { if (!isMarkdownMode()) m_editor->execCommand("insertUnorderedList"); }
void MonasteryFrame::onNumberedList()  { if (!isMarkdownMode()) m_editor->execCommand("insertOrderedList"); }
void MonasteryFrame::onChecklist() { if (!isMarkdownMode()) m_editor->insertChecklist(); }

void MonasteryFrame::onFontChanged(const QString &font) {
    if (isMarkdownMode())
        return;
    m_editor->applyFontFamily(font);
}

void MonasteryFrame::onStyleChanged(int index) {
    if (isMarkdownMode() || !m_styleCombo || index < 0)
        return;
    const QString tag = m_styleCombo->itemData(index).toString();
    if (!tag.isEmpty()) {
        m_editor->applyBlockStyle(tag, [this, guard = QPointer<MonasteryFrame>(this)](bool applied) {
            if (!guard || applied) return;
            onSelectionStyleChanged(QStringLiteral("p"));
            m_statusBar->showMessage(QStringLiteral("Exit the list before applying a heading style"));
        });
    }
}

void MonasteryFrame::onSelectionStyleChanged(const QString &blockTag) {
    if (isMarkdownMode() || !m_styleCombo || m_styleCombo->hasFocus())
        return;
    const int idx = m_styleCombo->findData(blockTag.toLower());
    if (idx >= 0) {
        const QSignalBlocker block(m_styleCombo);
        m_styleCombo->setCurrentIndex(idx);
    }
}


void MonasteryFrame::onSelectionFontChanged(const QString &family, int pt)
{
    if (isMarkdownMode())
        return;
    if ((m_fontCombo && m_fontCombo->hasFocus()) || (m_sizeCombo && m_sizeCombo->hasFocus()))
        return;
    showFamilyInCombo(m_fontCombo, family);
    showSizeInCombo(m_sizeCombo, pt);
}

void MonasteryFrame::dumpListenSelectionFont()
{
    if (!listenModeEnabled() || !m_editor || isMarkdownMode())
        return;

    auto family = std::make_shared<QString>();
    auto pt = std::make_shared<int>(0);
    auto caretFam = std::make_shared<QString>();
    auto caretPt = std::make_shared<int>(0);
    auto found = std::make_shared<bool>(false);
    auto done = std::make_shared<bool>(false);

    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < 4000) {
        *done = false;
        m_editor->requestHeadingFont([=](const QString &f, int p, const QString &cf, int cp, bool hit) {
            *family = f;
            *pt = p;
            *caretFam = cf;
            *caretPt = cp;
            *found = hit;
            *done = true;
        });
        QElapsedTimer wait;
        wait.start();
        while (!*done && wait.elapsed() < 400) {
            QEventLoop loop;
            QTimer::singleShot(40, &loop, &QEventLoop::quit);
            loop.exec();
        }
        if (*found && (!family->isEmpty() || !caretFam->isEmpty()))
            break;
        QEventLoop pause;
        QTimer::singleShot(80, &pause, &QEventLoop::quit);
        pause.exec();
    }

    const QString heading = family->isEmpty() ? *caretFam : *family;
    const int headingPt = *pt > 0 ? *pt : *caretPt;
    const QString caret = caretFam->isEmpty() ? *family : *caretFam;
    const int cpt = *caretPt > 0 ? *caretPt : *pt;
    if (!heading.isEmpty())
        listenLog("heading_font", heading);
    if (headingPt > 0)
        listenLog("heading_size", QString::number(headingPt));
    if (!caret.isEmpty())
        listenLog("caret_font", caret);
    if (cpt > 0)
        listenLog("caret_size", QString::number(cpt));
    onSelectionFontChanged(caret.isEmpty() ? heading : caret, cpt > 0 ? cpt : headingPt);
    if (m_fontCombo)
        listenLog("toolbar_font", m_fontCombo->currentText());
    if (m_sizeCombo)
        listenLog("toolbar_size", m_sizeCombo->currentText());
}


void MonasteryFrame::onSizeChanged(const QString &size) {
    if (isMarkdownMode())
        return;
    bool ok = false;
    const int pt = size.toInt(&ok);
    if (!ok || pt <= 0)
        return;
    m_editor->applyFontSize(pt);
}

void MonasteryFrame::updateWordCount() {
    if (isMarkdownMode()) {
        if (!m_wordCountLabel || !m_mdEdit)
            return;
        const QString t = m_mdEdit->toPlainText().trimmed();
        int count = 0;
        if (!t.isEmpty())
            count = t.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size();
        m_wordCountLabel->setText(QString("Words: %1").arg(count));
        return;
    }
    m_editor->requestWordCount([this](int count) {
        m_wordCountLabel->setText(QString("Words: %1").arg(count));
    });
}

void MonasteryFrame::closeEvent(QCloseEvent *event) {
    if (m_restoreDialogUp) {
        event->ignore();
        return;
    }
    if (m_listenQuitArmed) {
        event->accept();
        return;
    }
    if (!confirmProceedIfDirty()) {
        event->ignore();
        return;
    }
    event->accept();
}

void MonasteryFrame::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        // Check for resize areas first (8-pixel border)
        const int border = 8;
        QRect rect = this->rect();
        QPoint pos = event->pos();

        if (pos.x() <= border && pos.y() <= border) {
            m_resizeDirection = TopLeft;
        } else if (pos.x() >= rect.width() - border && pos.y() <= border) {
            m_resizeDirection = TopRight;
        } else if (pos.x() <= border && pos.y() >= rect.height() - border) {
            m_resizeDirection = BottomLeft;
        } else if (pos.x() >= rect.width() - border && pos.y() >= rect.height() - border) {
            m_resizeDirection = BottomRight;
        } else if (pos.x() <= border) {
            m_resizeDirection = Left;
        } else if (pos.x() >= rect.width() - border) {
            m_resizeDirection = Right;
        } else if (pos.y() <= border) {
            m_resizeDirection = Top;
        } else if (pos.y() >= rect.height() - border) {
            m_resizeDirection = Bottom;
        } else {
            m_resizeDirection = None;
        }

        if (m_resizeDirection != None) {
            m_resizing = true;
            m_resizeStartPos = this->pos();  // Window position when resize started
            m_resizeStartSize = size();  // Window size when resize started
            m_resizeStartMousePos = event->globalPosition().toPoint();  // Mouse position when resize started
            event->accept();
        } else if (m_titleBar->geometry().contains(event->pos())) {
            // Only start dragging if not in resize area and in title bar
            m_dragging = true;
            m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
            event->accept();
        } else {
            QWidget::mousePressEvent(event);
        }
    } else {
        QWidget::mousePressEvent(event);
    }
}

void MonasteryFrame::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging) {
        move(event->globalPosition().toPoint() - m_dragPosition);
        event->accept();
    } else if (m_resizing) {
        QPoint delta = event->globalPosition().toPoint() - m_resizeStartMousePos;
        QPoint newPos = m_resizeStartPos;
        QSize newSize = m_resizeStartSize;

        switch (m_resizeDirection) {
            case Left:
                newPos.setX(m_resizeStartPos.x() + delta.x());
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() - delta.x()));
                break;
            case Right:
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() + delta.x()));
                break;
            case Top:
                newPos.setY(m_resizeStartPos.y() + delta.y());
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() - delta.y()));
                break;
            case Bottom:
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() + delta.y()));
                break;
            case TopLeft:
                newPos.setX(m_resizeStartPos.x() + delta.x());
                newPos.setY(m_resizeStartPos.y() + delta.y());
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() - delta.x()));
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() - delta.y()));
                break;
            case TopRight:
                newPos.setY(m_resizeStartPos.y() + delta.y());
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() + delta.x()));
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() - delta.y()));
                break;
            case BottomLeft:
                newPos.setX(m_resizeStartPos.x() + delta.x());
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() - delta.x()));
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() + delta.y()));
                break;
            case BottomRight:
                newSize.setWidth(std::max(minimumWidth(), m_resizeStartSize.width() + delta.x()));
                newSize.setHeight(std::max(minimumHeight(), m_resizeStartSize.height() + delta.y()));
                break;
            default:
                break;
        }

        setGeometry(QRect(newPos, newSize));
        event->accept();
    } else {
        // Update cursor based on position
        const int border = 8;
        QRect rect = this->rect();
        QPoint pos = event->pos();

        if (pos.x() <= border && pos.y() <= border) {
            setCursor(Qt::SizeFDiagCursor);
        } else if (pos.x() >= rect.width() - border && pos.y() <= border) {
            setCursor(Qt::SizeBDiagCursor);
        } else if (pos.x() <= border && pos.y() >= rect.height() - border) {
            setCursor(Qt::SizeBDiagCursor);
        } else if (pos.x() >= rect.width() - border && pos.y() >= rect.height() - border) {
            setCursor(Qt::SizeFDiagCursor);
        } else if (pos.x() <= border || pos.x() >= rect.width() - border) {
            setCursor(Qt::SizeHorCursor);
        } else if (pos.y() <= border || pos.y() >= rect.height() - border) {
            setCursor(Qt::SizeVerCursor);
        } else {
            setCursor(Qt::ArrowCursor);
        }

        QWidget::mouseMoveEvent(event);
    }
}

void MonasteryFrame::mouseReleaseEvent(QMouseEvent *event) {
    m_dragging = false;
    m_resizing = false;
    m_resizeDirection = None;
    QWidget::mouseReleaseEvent(event);
}

void MonasteryFrame::mouseDoubleClickEvent(QMouseEvent *event) {
    if (m_titleBar->geometry().contains(event->pos())) {
        if (isMaximized()) {
            showNormal();
            setGeometry(m_normalGeometry);
        } else {
            m_normalGeometry = geometry();
            showMaximized();
        }
    } else {
        QWidget::mouseDoubleClickEvent(event);
    }
}

void MonasteryFrame::resizeEvent(QResizeEvent *event) {
    m_titleBar->setFixedWidth(width());
    QWidget::resizeEvent(event);
}

bool MonasteryFrame::eventFilter(QObject *obj, QEvent *event) {
    if (event->type() == QEvent::MouseMove) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        // Update cursor based on global position relative to main window
        QPoint globalPos = mouseEvent->globalPosition().toPoint();
        QPoint localPos = mapFromGlobal(globalPos);

        const int border = 8;
        QRect rect = this->rect();

        if (localPos.x() >= 0 && localPos.x() < rect.width() &&
            localPos.y() >= 0 && localPos.y() < rect.height()) {
            if (localPos.x() <= border && localPos.y() <= border) {
                setCursor(Qt::SizeFDiagCursor);
            } else if (localPos.x() >= rect.width() - border && localPos.y() <= border) {
                setCursor(Qt::SizeBDiagCursor);
            } else if (localPos.x() <= border && localPos.y() >= rect.height() - border) {
                setCursor(Qt::SizeBDiagCursor);
            } else if (localPos.x() >= rect.width() - border && localPos.y() >= rect.height() - border) {
                setCursor(Qt::SizeFDiagCursor);
            } else if (localPos.x() <= border || localPos.x() >= rect.width() - border) {
                setCursor(Qt::SizeHorCursor);
            } else if (localPos.y() <= border || localPos.y() >= rect.height() - border) {
                setCursor(Qt::SizeVerCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void MonasteryFrame::onSaveAs() {
    QString fileName = QFileDialog::getSaveFileName(this, "Save As", m_docsDir, kDocumentFilter, nullptr, QFileDialog::DontUseNativeDialog);
    if (fileName.isEmpty()) return;
    fileName = ensureDocumentSuffix(fileName);
    const QString prevPath = m_currentFilePath;
    m_currentFilePath = fileName;
    if (saveNow()) {
        updateTitleBar();
    } else {
        m_currentFilePath = prevPath;
        updateTitleBar();
    }
}

QIcon MonasteryFrame::createToolbarIcon(const QString &symbol) {
    QPixmap pix(16, 16);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setPen(QColor(40, 40, 40));
    p.setFont(QFont("Noto Sans", 11, QFont::Bold));
    p.drawText(pix.rect(), Qt::AlignCenter, symbol);
    return QIcon(pix);
}

void MonasteryFrame::onToggleNarrowMargins() {
    m_narrowMargins = m_narrowMarginsAction->isChecked();

    // Change padding on the .page element live in the web view
    QString padding;
    if (m_currentTheme.pageAsObject)
        padding = m_narrowMargins ? "0.5in 0.5in" : "1in 0.85in";
    else
        padding = m_narrowMargins ? "0.5in 0.5in" : "0.75in";

    QString js = QString("var p = document.querySelector('.page'); if (p) p.style.padding = '%1';").arg(padding);
    m_editor->webView()->page()->runJavaScript(js);

    m_statusBar->showMessage(m_narrowMargins ? "Narrow margins enabled" : "Standard margins");
}

bool MonasteryFrame::hasNamedDocument() const {
    return !m_currentFilePath.isEmpty() && !m_currentFilePath.contains("Monastery_AutoSave.html");
}

QString MonasteryFrame::documentDisplayName() const {
    if (!hasNamedDocument())
        return QStringLiteral("Untitled");
    return QFileInfo(m_currentFilePath).fileName();
}

QString MonasteryFrame::autosaveSidecarPath() const {
    const QFileInfo info(m_currentFilePath);
    return info.absolutePath() + "/" + info.completeBaseName() + "_autosave.html";
}

void MonasteryFrame::updateTitleBar() {
    const bool dirty = documentIsDirtyFast();
    QString title = QStringLiteral("Monastery — ") + documentDisplayName();
    if (dirty)
        title += QStringLiteral(" *");
    if (m_titleLabel)
        m_titleLabel->setText(title);
    setWindowTitle(title);
}

bool MonasteryFrame::htmlLooksEmpty(const QString &html) const {
    return MonasteryEditor::htmlIsEmpty(html);
}

bool MonasteryFrame::wouldClobberManuscript(const QString &incoming) const {
    if (htmlLooksEmpty(incoming))
        return true;
    const QString lastGood = m_editor ? m_editor->lastGoodHtml() : QString();
    if (lastGood.size() > 200 && incoming.trimmed().size() * 10 < lastGood.size())
        return true;
    return false;
}

bool MonasteryFrame::writeHtmlFile(const QString &path, const QString &html) {
    QString err;
    if (!DocumentIo::writeFromHtml(path, html, &err)) {
        if (listenModeEnabled())
            listenLog("save_error", err.isEmpty() ? QStringLiteral("write failed") : err);
        else
            QMessageBox::warning(this, "Save Failed",
                                 "Could not write:\n" + path + "\n" + err);
        return false;
    }
    return true;
}

bool MonasteryFrame::persistDocument(const QString &path, const QString &html, bool markCleanAfter) {
    QString body = html;
    if (htmlLooksEmpty(body) && m_editor && !isMarkdownMode() && !htmlLooksEmpty(m_editor->lastGoodHtml()))
        body = m_editor->lastGoodHtml();
    if (wouldClobberManuscript(body)) {
        if (listenModeEnabled())
            listenLog("save_error", QStringLiteral("wouldClobber empty or incomplete html"));
        m_statusBar->showMessage("Save skipped — empty or incomplete editor content. Last good copy kept.");
        return false;
    }
    if (!writeHtmlFile(path, body))
        return false;
    m_statusBar->showMessage("Saved to " + path);
    if (markCleanAfter) {
        m_editor->markClean();
        m_lastAutosavedRev = -1;
        updateTitleBar();
    }
    return true;
}

bool MonasteryFrame::ensureSavePath() {
    if (hasNamedDocument())
        return true;
    QString fileName = QFileDialog::getSaveFileName(this, "Save As", m_docsDir, kDocumentFilter, nullptr, QFileDialog::DontUseNativeDialog);
    if (fileName.isEmpty())
        return false;
    fileName = ensureDocumentSuffix(fileName);
    m_currentFilePath = fileName;
    updateTitleBar();
    return true;
}

QString MonasteryFrame::waitForEditorHtml()
{
    QString captured;
    if (!m_editor)
        return captured;

    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < 8000) {
        // UAF fix (laptop crash 2026-10-30 18:15, Shoin+0x1d9b7 in this lambda):
        // the callback used to capture `done`/`captured` by reference and could fire
        // after this 400 ms wait (or the whole function) had returned, writing through
        // a dead stack slot. Capture a shared state object by value instead.
        struct HtmlWait { bool done = false; QString html; QPointer<QEventLoop> loop; };
        auto st = std::make_shared<HtmlWait>();
        m_editor->fetchHtml([st](const QString &html) {
            st->html = html;
            st->done = true;
            if (st->loop)
                st->loop->quit();
        });
        if (!st->done) {
            QEventLoop loop;
            st->loop = &loop;
            QTimer::singleShot(400, &loop, &QEventLoop::quit);
            loop.exec();
            st->loop = nullptr;
        }
        if (st->done)
            captured = st->html;
        if (!htmlLooksEmpty(captured))
            return captured;
        QEventLoop pause;
        QTimer::singleShot(80, &pause, &QEventLoop::quit);
        pause.exec();
    }
    if (htmlLooksEmpty(captured))
        captured = m_editor->lastGoodHtml();
    return captured;
}

bool MonasteryFrame::saveNow() {
    if (!ensureSavePath())
        return false;

    const bool destSource = isSourceDocumentPath(m_currentFilePath);
    if (isMarkdownMode() && destSource)
        return saveMarkdownNow();

    QString html;
    if (isMarkdownMode())
        html = DocumentIo::markdownToHtml(m_mdEdit ? m_mdEdit->toPlainText() : QString());
    else
        html = waitForEditorHtml();
    return persistDocument(m_currentFilePath, html, true);
}

bool MonasteryFrame::confirmProceedIfDirty() {
    const bool dirty = documentIsDirty();
    if (!dirty)
        return true;

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Unsaved Changes",
        "Document has unsaved changes. Save before continuing?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
    if (reply == QMessageBox::Cancel)
        return false;
    if (reply == QMessageBox::Yes)
        return saveNow();
    return true;
}

void MonasteryFrame::maybeRestoreAutosave() {
    if (m_didOfferRestore)
        return;
    m_didOfferRestore = true;

    const QString path = m_docsDir + "/Monastery_AutoSave.html";
    QFile file(path);
    QString html;
    const bool readable = file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text);
    if (readable)
        html = QString::fromUtf8(file.readAll());
    file.close();

    auto finishListen = [this](const QString &opened, const QString &recovery) {
        if (QCoreApplication::arguments().contains(QStringLiteral("--bench"))) {
            runBenchMode();
            return;
        }
        if (QCoreApplication::arguments().contains(QStringLiteral("--self-test"))) {
            runSelfTestMode();
            return;
        }
        if (listenModeEnabled()) {
            emitListenHealth(opened, recovery);
            if (!maybeStartListenPrint())
                requestListenQuit();
        }
    };

    if (!readable || htmlLooksEmpty(html)) {
        QString opened;
        if (!m_pendingOpenPath.isEmpty()) {
            opened = m_pendingOpenPath;
            const QString pending = m_pendingOpenPath;
            m_pendingOpenPath.clear();
            openPath(pending);
            if (!m_currentFilePath.isEmpty())
                opened = m_currentFilePath;
        }
        finishListen(opened, QString());
        return;
    }

    int choice = scriptedRestoreChoice();
    if (choice < 0) {
        m_restoreDialogUp = true;
        const bool prevQuit = qApp->quitOnLastWindowClosed();
        qApp->setQuitOnLastWindowClosed(false);
        show();
        raise();
        activateWindow();
        choice = askRestoreAutosave();
        qApp->setQuitOnLastWindowClosed(prevQuit);
        m_restoreDialogUp = false;
        show();
        raise();
        activateWindow();
    }

    if (choice == 1) {
        setMarkdownMode(false);
        m_editor->setHtml(html);
        m_currentFilePath.clear();
        m_editor->markDirty();
        updateTitleBar();
        m_statusBar->showMessage("Restored autosave");
        updateWordCount();
        m_pendingOpenPath.clear();
        finishListen(QString(), QStringLiteral("restored"));
        return;
    }

    QFile::remove(path);
    m_statusBar->showMessage("Autosave discarded");
    QString opened;
    if (!m_pendingOpenPath.isEmpty()) {
        opened = m_pendingOpenPath;
        const QString pending = m_pendingOpenPath;
        m_pendingOpenPath.clear();
        openPath(pending);
        if (!m_currentFilePath.isEmpty())
            opened = m_currentFilePath;
    }
    finishListen(opened, QStringLiteral("discarded"));
}

void MonasteryFrame::setupFindDialog() {
    if (m_findDialog)
        return;

    m_findDialog = new QDialog(this);
    m_findDialog->setWindowTitle("Find & Replace");
    m_findDialog->setModal(false);
    m_findDialog->setMinimumWidth(380);
    QVBoxLayout *layout = new QVBoxLayout(m_findDialog);

    QHBoxLayout *findRow = new QHBoxLayout;
    QLabel *findLabel = new QLabel("Find:");
    findLabel->setMinimumWidth(62);
    m_findEdit = new QLineEdit(m_findDialog);
    findRow->addWidget(findLabel);
    findRow->addWidget(m_findEdit, 1);
    layout->addLayout(findRow);

    m_replaceRow = new QWidget(m_findDialog);
    QHBoxLayout *repLayout = new QHBoxLayout(m_replaceRow);
    repLayout->setContentsMargins(0, 0, 0, 0);
    QLabel *repLabel = new QLabel("Replace:");
    repLabel->setMinimumWidth(62);
    m_replaceEdit = new QLineEdit(m_replaceRow);
    repLayout->addWidget(repLabel);
    repLayout->addWidget(m_replaceEdit, 1);
    layout->addWidget(m_replaceRow);

    QHBoxLayout *optRow = new QHBoxLayout;
    m_findCaseCheck = new QCheckBox("Match case", m_findDialog);
    m_findStatusLabel = new QLabel(QString(), m_findDialog);
    m_findStatusLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    optRow->addWidget(m_findCaseCheck);
    optRow->addStretch();
    optRow->addWidget(m_findStatusLabel);
    layout->addLayout(optRow);

    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *prevBtn = new QPushButton("Previous");
    QPushButton *nextBtn = new QPushButton("Next");
    m_replaceBtn = new QPushButton("Replace");
    m_replaceAllBtn = new QPushButton("Replace All");
    QPushButton *closeBtn = new QPushButton("Close");
    buttons->addWidget(prevBtn);
    buttons->addWidget(nextBtn);
    buttons->addWidget(m_replaceBtn);
    buttons->addWidget(m_replaceAllBtn);
    buttons->addWidget(closeBtn);
    layout->addLayout(buttons);

    connect(nextBtn, &QPushButton::clicked, this, &MonasteryFrame::onFindNext);
    connect(prevBtn, &QPushButton::clicked, this, &MonasteryFrame::onFindPrevious);
    connect(m_replaceBtn, &QPushButton::clicked, this, &MonasteryFrame::onReplaceCurrent);
    connect(m_replaceAllBtn, &QPushButton::clicked, this, &MonasteryFrame::onReplaceAll);
    connect(closeBtn, &QPushButton::clicked, m_findDialog, &QDialog::hide);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &MonasteryFrame::onFindNext);
    connect(m_replaceEdit, &QLineEdit::returnPressed, this, &MonasteryFrame::onReplaceCurrent);
}

void MonasteryFrame::runFind(bool backward) {
    if (!m_findEdit)
        return;
    const QString needle = m_findEdit->text();
    if (needle.isEmpty()) {
        if (m_findStatusLabel)
            m_findStatusLabel->clear();
        return;
    }
    const bool matchCase = m_findCaseCheck && m_findCaseCheck->isChecked();
    if (isMarkdownMode() && m_mdEdit) {
        QTextDocument::FindFlags flags;
        if (backward)
            flags |= QTextDocument::FindBackward;
        if (matchCase)
            flags |= QTextDocument::FindCaseSensitively;
        bool found = m_mdEdit->find(needle, flags);
        if (!found) {
            QTextCursor c = m_mdEdit->textCursor();
            c.movePosition(backward ? QTextCursor::End : QTextCursor::Start);
            m_mdEdit->setTextCursor(c);
            found = m_mdEdit->find(needle, flags);
        }
        if (m_findStatusLabel)
            m_findStatusLabel->setText(found ? QStringLiteral("Found") : QStringLiteral("Not found"));
        return;
    }
    m_editor->findText(needle, backward, matchCase,
                       [this, guard = QPointer<MonasteryFrame>(this)](bool found, int idx, int total) {
        if (!guard || !m_findStatusLabel)
            return;
        if (found)
            m_findStatusLabel->setText(QStringLiteral("Match %1 of %2").arg(idx).arg(total));
        else
            m_findStatusLabel->setText(QStringLiteral("Not found"));
    });
}

void MonasteryFrame::onFind() {
    setupFindDialog();
    m_findDialog->setWindowTitle("Find");
    if (m_replaceRow) m_replaceRow->setVisible(false);
    if (m_replaceBtn) m_replaceBtn->setVisible(false);
    if (m_replaceAllBtn) m_replaceAllBtn->setVisible(false);
    m_findDialog->adjustSize();
    m_findDialog->show();
    m_findDialog->raise();
    m_findEdit->setFocus();
    m_findEdit->selectAll();
}

void MonasteryFrame::onReplace() {
    setupFindDialog();
    m_findDialog->setWindowTitle("Find & Replace");
    if (m_replaceRow) m_replaceRow->setVisible(true);
    if (m_replaceBtn) m_replaceBtn->setVisible(true);
    if (m_replaceAllBtn) m_replaceAllBtn->setVisible(true);
    m_findDialog->adjustSize();
    m_findDialog->show();
    m_findDialog->raise();
    if (m_findEdit->text().isEmpty()) {
        m_findEdit->setFocus();
    } else {
        m_replaceEdit->setFocus();
        m_replaceEdit->selectAll();
    }
}

void MonasteryFrame::onFindNext() {
    runFind(false);
}

void MonasteryFrame::onFindPrevious() {
    runFind(true);
}

void MonasteryFrame::onReplaceCurrent() {
    if (!m_findEdit || !m_replaceEdit)
        return;
    const QString needle = m_findEdit->text();
    if (needle.isEmpty())
        return;
    const QString repl = m_replaceEdit->text();
    const bool matchCase = m_findCaseCheck && m_findCaseCheck->isChecked();

    if (isMarkdownMode() && m_mdEdit) {
        QTextCursor c = m_mdEdit->textCursor();
        const Qt::CaseSensitivity cs = matchCase ? Qt::CaseSensitive : Qt::CaseInsensitive;
        if (!c.hasSelection() || QString::compare(c.selectedText(), needle, cs) != 0) {
            runFind(false);
            c = m_mdEdit->textCursor();
            if (!c.hasSelection() || QString::compare(c.selectedText(), needle, cs) != 0)
                return;
        }
        c.insertText(repl);
        m_mdEdit->setTextCursor(c);
        runFind(false);
        if (m_findStatusLabel)
            m_findStatusLabel->setText(QStringLiteral("Replaced"));
        return;
    }

    m_editor->replaceCurrent(needle, repl, matchCase,
                             [this, guard = QPointer<MonasteryFrame>(this)](int replaced, int remaining, int idx) {
        if (!guard || !m_findStatusLabel)
            return;
        if (replaced <= 0)
            m_findStatusLabel->setText(QStringLiteral("Not found"));
        else if (remaining > 0)
            m_findStatusLabel->setText(QStringLiteral("Replaced (next %1 of %2)").arg(idx).arg(remaining));
        else
            m_findStatusLabel->setText(QStringLiteral("Replaced (no more matches)"));
    });
}

void MonasteryFrame::onReplaceAll() {
    if (!m_findEdit || !m_replaceEdit)
        return;
    const QString needle = m_findEdit->text();
    if (needle.isEmpty())
        return;
    const QString repl = m_replaceEdit->text();
    const bool matchCase = m_findCaseCheck && m_findCaseCheck->isChecked();

    if (isMarkdownMode() && m_mdEdit) {
        QTextDocument *doc = m_mdEdit->document();
        QTextDocument::FindFlags flags;
        if (matchCase)
            flags |= QTextDocument::FindCaseSensitively;
        QTextCursor editCursor(doc);
        editCursor.beginEditBlock();
        int count = 0;
        QTextCursor found(doc);
        found.movePosition(QTextCursor::Start);
        while (true) {
            found = doc->find(needle, found, flags);
            if (found.isNull())
                break;
            found.insertText(repl);
            ++count;
        }
        editCursor.endEditBlock();
        if (m_findStatusLabel)
            m_findStatusLabel->setText(count > 0
                ? QStringLiteral("Replaced %1").arg(count)
                : QStringLiteral("Not found"));
        return;
    }

    m_editor->replaceAll(needle, repl, matchCase,
                         [this, guard = QPointer<MonasteryFrame>(this)](int replaced) {
        if (!guard || !m_findStatusLabel)
            return;
        m_findStatusLabel->setText(replaced > 0
            ? QStringLiteral("Replaced %1").arg(replaced)
            : QStringLiteral("Not found"));
    });
}

void MonasteryFrame::onToggleFocusMode() {
    m_focusMode = m_focusModeAction->isChecked();
    if (m_menuBar)
        m_menuBar->setVisible(!m_focusMode);
    if (m_toolBar)
        m_toolBar->setVisible(!m_focusMode);
    if (m_statusBar)
        m_statusBar->setVisible(!m_focusMode);
}


void MonasteryFrame::applyUiFont(const Theme &theme)
{
    QFont ui;
    if (theme.themeId == ThemeId::WordPerfect)
        ui.setFamilies({"IBM Plex Mono", "Fixed", "Courier New", "DejaVu Sans Mono", "sans-serif"});
    else if (theme.themeId == ThemeId::Leather)
        ui.setFamilies({"Noto Serif", "Georgia", "serif"});
    else if (theme.themeId == ThemeId::Neon)
        ui.setFamilies({"Noto Sans", "DejaVu Sans", "sans-serif"});
    else
        ui.setFamilies({"Courier New", "Liberation Mono", "DejaVu Sans Mono", "monospace"});
    ui.setPointSize(10);
    setFont(ui);
    if (m_titleLabel) {
        QFont title = ui;
        title.setPointSize(10);
        title.setBold(true);
        m_titleLabel->setFont(title);
    }
    if (m_statusBar) {
        QFont status = ui;
        status.setPointSize(8);
        m_statusBar->setFont(status);
    }
    if (m_wordCountLabel)
        m_wordCountLabel->setFont(m_statusBar ? m_statusBar->font() : ui);
}

void MonasteryFrame::colorizeToolbarIcons(const Theme &theme)
{
    const QColor tint(theme.accent);
    auto tinted = [tint](const QString &path) {
        QPixmap src(path);
        if (src.isNull())
            return QIcon();
        QPixmap dest(src.size());
        dest.fill(Qt::transparent);
        QPainter p(&dest);
        p.drawPixmap(0, 0, src);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(dest.rect(), tint);
        p.end();
        return QIcon(dest);
    };

    m_newAction->setIcon(tinted(QStringLiteral(":/icons/new.png")));
    m_openAction->setIcon(tinted(QStringLiteral(":/icons/open.png")));
    m_saveAction->setIcon(tinted(QStringLiteral(":/icons/save.png")));
    m_boldAction->setIcon(tinted(QStringLiteral(":/icons/bold.png")));
    m_italicAction->setIcon(tinted(QStringLiteral(":/icons/italic.png")));
    m_underlineAction->setIcon(tinted(QStringLiteral(":/icons/underline.png")));
    m_alignLeftAction->setIcon(tinted(QStringLiteral(":/icons/alignleft.png")));
    m_alignCenterAction->setIcon(tinted(QStringLiteral(":/icons/aligncenter.png")));
    m_alignRightAction->setIcon(tinted(QStringLiteral(":/icons/alignright.png")));
    m_justifyAction->setIcon(tinted(QStringLiteral(":/icons/justify.png")));
    m_bulletAction->setIcon(tinted(QStringLiteral(":/icons/bullet.png")));
    m_numberAction->setIcon(tinted(QStringLiteral(":/icons/numbered.png")));
    m_checklistAction->setIcon(tinted(QStringLiteral(":/icons/checklist.png")));
}

void MonasteryFrame::applyTheme(ThemeId id, bool persist)
{
    const Theme t = themeForId(id);
    m_currentTheme = t;
    if (!m_chromeThemeApplied || m_appliedChromeTheme != id) {
        m_chromeThemeApplied = true;
        m_appliedChromeTheme = id;
        applyUiFont(t);

    const QString chromeFg = t.pageAsObject ? t.pageBg : t.textOnChrome;
    const QString btnCss = QStringLiteral("border: none; background: transparent; color: %1;").arg(t.textOnChrome);

    const QString neonQss = (t.themeId == ThemeId::Neon) ? neonExtraQss() : QString();
    setStyleSheet(QStringLiteral("QWidget { background-color: %1; }").arg(t.chromeBg) + neonQss);
    if (m_mdEdit) {
        if (t.themeId == ThemeId::Neon)
            m_mdEdit->setStyleSheet(QStringLiteral(
                "QPlainTextEdit { background-color: #0f0d18; color: #ecebf7; border: none;"
                " selection-background-color: #c0176e; selection-color: #ffffff; }"));
        else
            m_mdEdit->setStyleSheet(QStringLiteral(
                "QPlainTextEdit { background-color: #1e1a17; color: #F5E8C7; border: none;"
                " selection-background-color: #5C4A3F; }"));
    }

    if (m_titleBar)
        m_titleBar->setStyleSheet(QStringLiteral("background-color: %1;").arg(t.chromeBg));
    if (m_titleLabel)
        m_titleLabel->setStyleSheet(QStringLiteral("color: %1;").arg(t.textOnChrome));
    if (m_minBtn)
        m_minBtn->setStyleSheet(btnCss);
    if (m_maxBtn)
        m_maxBtn->setStyleSheet(btnCss);
    if (m_closeBtn)
        m_closeBtn->setStyleSheet(btnCss);

    if (m_menuBar) {
        m_menuBar->setStyleSheet(QStringLiteral(
            "QMenuBar { background-color: %1; color: %2; }"
            "QMenuBar::item { background-color: transparent; color: %2; padding: 4px 8px; }"
            "QMenuBar::item:selected { background-color: %3; color: %4; }"
            "QMenu { background-color: %5; color: %6; border: 1px solid %7; }"
            "QMenu::item { background-color: transparent; color: %6; }"
            "QMenu::item:selected { background-color: %3; color: %4; }"
            "QMenu::separator { height: 1px; background: %7; }")
            .arg(t.menuBarBg, t.menuBarText, t.menuSelectedBg, t.menuSelectedFg,
                 t.themeId == ThemeId::WordPerfect ? t.menuBarBg : t.chromeBg,
                 t.themeId == ThemeId::WordPerfect ? t.menuBarText : t.textOnChrome,
                 t.chromeLo));
    }

    if (m_toolBar) {
        m_toolBar->setStyleSheet(QStringLiteral(
            "QToolBar {"
            "  background-color: %1;"
            "  border-left: 8px solid %2;"
            "  border-right: 8px solid %2;"
            "  border-top: 0;"
            "  border-bottom: 0;"
            "  padding: 4px 0;"
            "}"
            "QToolButton { background-color: transparent; border: none; padding: 2px; }"
            "QToolButton:hover { background-color: %3; border-radius: 2px; }"
            "QToolButton:pressed { background-color: %4; }"
            "QComboBox { background-color: %4; color: %5; border: 1px solid %3; border-radius: 2px; padding: 2px; min-width: 60px; }"
            "QComboBox:hover { background-color: %3; }"
            "QComboBox::drop-down { border: none; background-color: %4; }"
            "QComboBox::down-arrow { image: none; border-left: 4px solid transparent; border-right: 4px solid transparent; border-top: 4px solid %5; margin-right: 4px; }"
            "QComboBox QAbstractItemView { background-color: %2; color: %5; border: 1px solid %4; selection-background-color: %3; selection-color: %5; }")
            .arg(t.chromeMid, t.chromeBg, t.chromeHi, t.chromeLo, chromeFg));
    }

    if (m_statusBar)
        m_statusBar->setStyleSheet(QStringLiteral("background-color: %1; color: %2;").arg(t.chromeBg, t.textOnChrome));
    if (m_wordCountLabel)
        m_wordCountLabel->setStyleSheet(QStringLiteral("color: %1;").arg(t.textOnChrome));

    const QString menuBg = (t.themeId == ThemeId::WordPerfect) ? t.menuBarBg : t.chromeMid;
    const QString menuFg = (t.themeId == ThemeId::WordPerfect) ? t.menuBarText : t.textOnChrome;
    QString dialogCss = QStringLiteral(
        "QMessageBox { background-color: __BG__; color: __FG__; }"
        "QMessageBox QLabel { color: __FG__; font-weight: bold; }"
        "QMessageBox QPushButton { background-color: __MID__; color: __FG__; border: 1px solid __BG__; padding: 5px; }"
        "QMessageBox QPushButton:hover { background-color: __HI__; }"
        "QFileDialog { background-color: __BG__; color: __FG__; }"
        "QFileDialog QLabel, QFileDialog QLineEdit, QFileDialog QTreeView, QFileDialog QListView, QFileDialog QComboBox, QFileDialog QHeaderView::section { color: __FG__; background-color: __BG__; }"
        "QFileDialog QPushButton { background-color: __MID__; color: __FG__; border: 1px solid __BG__; padding: 4px 8px; }"
        "QFileDialog QPushButton:hover { background-color: __HI__; }"
        "QMenu { background-color: __MENUBG__; color: __MENUFG__; border: 1px solid __BG__; }"
        "QMenu::item:selected { background-color: __SELBG__; color: __SELFG__; }"
        "QDialog { background-color: __BG__; color: __FG__; }"
        "QDialog QLabel, QDialog QCheckBox { color: __FG__; }"
        "QLineEdit, QSpinBox { background-color: __LO__; color: __CHROMEFG__; border: 1px solid __HI__; padding: 4px; }"
        "QDialog QPushButton { background-color: __MID__; color: __FG__; border: 1px solid __BG__; padding: 5px; }");
    dialogCss.replace(QStringLiteral("__BG__"), t.chromeBg);
    dialogCss.replace(QStringLiteral("__FG__"), t.textOnChrome);
    dialogCss.replace(QStringLiteral("__MID__"), t.chromeMid);
    dialogCss.replace(QStringLiteral("__HI__"), t.chromeHi);
    dialogCss.replace(QStringLiteral("__LO__"), t.chromeLo);
    dialogCss.replace(QStringLiteral("__MENUBG__"), menuBg);
    dialogCss.replace(QStringLiteral("__MENUFG__"), menuFg);
    dialogCss.replace(QStringLiteral("__SELBG__"), t.menuSelectedBg);
    dialogCss.replace(QStringLiteral("__SELFG__"), t.menuSelectedFg);
    dialogCss.replace(QStringLiteral("__CHROMEFG__"), chromeFg);
    dialogCss += neonQss;
    qApp->setStyleSheet(dialogCss);

    colorizeToolbarIcons(t);
    }

    if (m_themeGroup) {
        const QSignalBlocker blocker(m_themeGroup);
        for (QAction *action : m_themeGroup->actions())
            action->setChecked(action->data().toString() == t.id);
    }

    if (m_editor)
        m_editor->applyTheme(t);

    if (m_editor && m_narrowMargins) {
        const QString padding = QStringLiteral("0.5in 0.5in");
        m_editor->webView()->page()->runJavaScript(
            QStringLiteral("var p = document.querySelector('.page'); if (p) p.style.padding = '%1';").arg(padding));
    }

    if (persist) {
        QSettings settings(QStringLiteral("Monastery"), QStringLiteral("Monastery"));
        settings.setValue(QStringLiteral("theme"), t.id);
    }
}

bool MonasteryFrame::isMarkdownSourcePath(const QString &path) const
{
    return isSourceDocumentPath(path);
}

bool MonasteryFrame::isMarkdownMode() const
{
    return m_markdownMode;
}

void MonasteryFrame::setFormatActionsEnabled(bool on)
{
    const QList<QAction *> acts = {
        m_boldAction, m_italicAction, m_underlineAction,
        m_alignLeftAction, m_alignCenterAction, m_alignRightAction, m_justifyAction,
        m_bulletAction, m_numberAction, m_checklistAction, m_pageBreakAction,
        m_insertTableAction, m_tableAddRowAboveAction, m_tableAddRowBelowAction,
        m_tableAddColLeftAction, m_tableAddColRightAction,
        m_tableDelRowAction, m_tableDelColAction, m_tableDelTableAction,
        m_styleNormalAction, m_styleH1Action, m_styleH2Action, m_styleH3Action
    };
    for (QAction *a : acts) {
        if (a)
            a->setEnabled(on);
    }
    if (m_styleCombo)
        m_styleCombo->setEnabled(on);
    if (m_fontCombo)
        m_fontCombo->setEnabled(on);
    if (m_sizeCombo)
        m_sizeCombo->setEnabled(on);
    if (!on && m_mdEdit) {
        const QFont f = m_mdEdit->font();
        showFamilyInCombo(m_fontCombo, f.family());
        showSizeInCombo(m_sizeCombo, f.pointSize());
    }
}

void MonasteryFrame::setMarkdownMode(bool on)
{
    m_markdownMode = on;
    if (m_editorStack && m_mdEdit && m_editor)
        m_editorStack->setCurrentWidget(on ? static_cast<QWidget *>(m_mdEdit)
                                          : static_cast<QWidget *>(m_editor));
    setFormatActionsEnabled(!on);
}

bool MonasteryFrame::documentIsDirtyFast() const
{
    if (isMarkdownMode())
        return m_mdEdit && m_mdEdit->document()->isModified();
    if (!m_editor)
        return false;
    return m_editor->isDirty();
}

bool MonasteryFrame::documentIsDirty() const
{
    if (isMarkdownMode())
        return m_mdEdit && m_mdEdit->document()->isModified();
    if (!m_editor)
        return false;
    return m_editor->isDirty() || m_editor->queryDirtyNow();
}

bool MonasteryFrame::openPath(const QString &path)
{
    if (path.isEmpty())
        return false;
    const QString abs = QFileInfo(path).absoluteFilePath();
    if (!m_didOfferRestore) {
        m_pendingOpenPath = abs;
        return true;
    }
    if (isSourceDocumentPath(abs))
        return loadMarkdownDocument(abs);
    return loadHtmlDocument(abs);
}

bool MonasteryFrame::loadHtmlDocument(const QString &path)
{
    QString err;
    const QString html = DocumentIo::htmlFromFile(path, &err);
    if (!err.isEmpty()) {
        if (listenModeEnabled())
            listenLog("open_error", err);
        else
            QMessageBox::warning(this, "Open Failed",
                                 "Could not read:\n" + path + "\n" + err);
        return false;
    }
    setMarkdownMode(false);
    m_editor->setHtml(html);
    m_currentFilePath = path;
    m_lastAutosavedRev = -1;
    m_editor->markClean();
    updateTitleBar();
    m_statusBar->showMessage("File opened: " + path);
    updateWordCount();
    return true;
}

bool MonasteryFrame::loadMarkdownDocument(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Open Failed",
                             "Could not read:\n" + path);
        return false;
    }
    const QString text = QString::fromUtf8(file.readAll());
    file.close();
    setMarkdownMode(true);
    {
        QSignalBlocker block(m_mdEdit);
        m_mdEdit->setPlainText(text);
    }
    m_mdEdit->document()->setModified(false);
    m_currentFilePath = path;
    updateTitleBar();
    m_statusBar->showMessage("File opened: " + path);
    updateWordCount();
    return true;
}

bool MonasteryFrame::saveMarkdownNow()
{
    if (!ensureSavePath())
        return false;
    if (!isSourceDocumentPath(m_currentFilePath)) {
        const QString html = DocumentIo::markdownToHtml(m_mdEdit ? m_mdEdit->toPlainText() : QString());
        return persistDocument(m_currentFilePath, html, true);
    }
    if (!m_mdEdit) {
        m_statusBar->showMessage("No markdown buffer to save");
        return false;
    }
    QString err;
    if (!DocumentIo::writeTextAtomic(m_currentFilePath, m_mdEdit->toPlainText().toUtf8(), &err)) {
        QMessageBox::warning(this, "Save Failed",
                             "Could not commit atomic save:\n" + m_currentFilePath + "\n" + err);
        return false;
    }
    m_mdEdit->document()->setModified(false);
    m_lastAutosavedMdRev = -1;
    updateTitleBar();
    m_statusBar->showMessage("Saved to " + m_currentFilePath);
    return true;
}

int MonasteryFrame::askRestoreAutosave()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Restore Autosave"));
    dlg.setModal(true);
    dlg.setWindowModality(Qt::WindowModal);
    dlg.setAttribute(Qt::WA_QuitOnClose, false);
    dlg.setWindowFlags(Qt::Dialog | Qt::MSWindowsFixedSizeDialogHint);
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QLabel *msg = new QLabel(QStringLiteral("An autosaved document was found. Restore it?"));
    msg->setWordWrap(true);
    lay->addWidget(msg);
    QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Yes | QDialogButtonBox::No);
    lay->addWidget(box);
    QObject::connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    show();
    raise();
    const int rc = dlg.exec();
    show();
    raise();
    activateWindow();
    return rc == QDialog::Accepted ? 1 : 0;
}

void MonasteryFrame::emitListenHealth(const QString &openedPath, const QString &recovery)
{
    if (!listenModeEnabled())
        return;
    if (!recovery.isEmpty())
        listenLog("recovery", recovery);
    if (!openedPath.isEmpty())
        listenLog("opened", openedPath);

    const bool docx = isDocxPath(openedPath) || isDocxPath(m_currentFilePath);
    bool healthOk = true;
    if (isMarkdownMode() && m_mdEdit) {
        const QString buf = m_mdEdit->toPlainText();
        listenLog("mode", QStringLiteral("markdown-source"));
        listenLog("has_hash", buf.contains(QLatin1Char('#')) ? QStringLiteral("yes") : QStringLiteral("no"));
        listenLog("has_pipe", buf.contains(QLatin1Char('|')) ? QStringLiteral("yes") : QStringLiteral("no"));
        listenLog("html_preview", QStringLiteral("no"));
    } else if (!openedPath.isEmpty() || docx) {
        listenLog("mode", docx ? QStringLiteral("html-docx") : QStringLiteral("html"));
        listenLog("html_preview", QStringLiteral("yes"));
        if (docx) {
            QString herr;
            const bool ooxml = DocumentIo::docxLooksHealthy(openedPath.isEmpty() ? m_currentFilePath : openedPath, &herr);
            listenLog("ooxml", ooxml ? QStringLiteral("yes") : QStringLiteral("no"));
            if (!ooxml)
                healthOk = false;
        }
    }

    const QString dest = listenSaveAsPath();
    if (!dest.isEmpty()) {
        QString html;
        if (isMarkdownMode())
            html = DocumentIo::markdownToHtml(m_mdEdit ? m_mdEdit->toPlainText() : QString());
        else
            html = waitForEditorHtml();
        {
            const QString probe = html.isEmpty() && m_editor ? m_editor->lastGoodHtml() : html;
            listenLog("table_count", QString::number(probe.toLower().count(QStringLiteral("<table"))));
            const bool fontSpan = probe.contains(QLatin1String("font-family"), Qt::CaseInsensitive)
                || probe.contains(QLatin1String("font-size"), Qt::CaseInsensitive);
            listenLog("has_font_span", fontSpan ? QStringLiteral("yes") : QStringLiteral("no"));
        }
        if (htmlLooksEmpty(html)) {
            listenLog("save_error", QStringLiteral("empty editor html"));
            healthOk = false;
        } else {
            QString err;
            if (!DocumentIo::writeFromHtml(dest, html, &err)) {
                listenLog("save_error", err.isEmpty() ? QStringLiteral("writeFromHtml failed") : err);
                healthOk = false;
            } else {
                listenLog("saved", QFileInfo(dest).absoluteFilePath());
            }
        }
        if (isDocxPath(dest)) {
            listenLogDocxPeek(dest);
            QString herr;
            if (!DocumentIo::docxLooksHealthy(dest, &herr))
                healthOk = false;
        }
    } else {
        const QString probe = m_editor ? m_editor->lastGoodHtml() : QString();
        listenLog("table_count", QString::number(probe.toLower().count(QStringLiteral("<table"))));
        const bool fontSpan = probe.contains(QLatin1String("font-family"), Qt::CaseInsensitive)
            || probe.contains(QLatin1String("font-size"), Qt::CaseInsensitive);
        listenLog("has_font_span", fontSpan ? QStringLiteral("yes") : QStringLiteral("no"));
        if (docx)
            listenLogDocxPeek(openedPath);
    }

    dumpListenSelectionFont();

    listenLogPrinters();

    listenLog("version", QCoreApplication::applicationVersion());
    listenLog("still_running", QStringLiteral("yes"));
    listenLog("health", healthOk ? QStringLiteral("ok") : QStringLiteral("fail"));
}

void MonasteryFrame::runBenchMode()
{
    if (!m_editor || !m_editor->webView() || !m_editor->webView()->page()) {
        listenLog("health", QStringLiteral("fail"));
        QCoreApplication::quit();
        return;
    }
    QTimer::singleShot(120, this, [this, guard = QPointer<MonasteryFrame>(this)]() {
        if (!guard)
            return;
        const QString js = QStringLiteral(
            "(function(){"
            "  const ed = document.getElementById('editor');"
            "  if (!ed) return { ok: false };"
            "  const t0 = performance.now();"
            "  let legacyWc = 0;"
            "  for (let i = 0; i < 10; i++) { legacyWc = (ed.innerText || '').trim().split(/\\s+/).filter(Boolean).length; }"
            "  const legacyUs = ((performance.now() - t0) * 1000) / 10;"
            "  const t1 = performance.now();"
            "  let fastWc = 0;"
            "  for (let i = 0; i < 50; i++) { window._wordCountRev = -1; fastWc = getWordCount(); }"
            "  const fastDirtyUs = ((performance.now() - t1) * 1000) / 50;"
            "  const t2 = performance.now();"
            "  for (let i = 0; i < 1000; i++) { fastWc = getWordCount(); }"
            "  const fastIdleUs = ((performance.now() - t2) * 1000) / 1000;"
            "  const t3 = performance.now();"
            "  for (let i = 0; i < 50; i++) { getSelectionFont(); }"
            "  const selUs = ((performance.now() - t3) * 1000) / 50;"
            "  const t4 = performance.now();"
            "  const p = ed.querySelector('p') || ed;"
            "  const range = document.createRange();"
            "  range.selectNodeContents(p);"
            "  range.collapse(false);"
            "  const sel = window.getSelection();"
            "  sel.removeAllRanges(); sel.addRange(range);"
            "  for (let i = 0; i < 50; i++) {"
            "    document.execCommand('insertText', false, 'x');"
            "    bumpRevision(true);"
            "    pollEditorSnapshot(true);"
            "  }"
            "  const typeMs = performance.now() - t4;"
            "  const t5 = performance.now();"
            "  const htmlLen = ed.innerHTML.length;"
            "  const htmlPullMs = performance.now() - t5;"
            "  window.monasteryDirty = false;"
            "  return { ok: true, legacyWc: legacyWc, fastWc: fastWc, legacyUs: legacyUs, "
            "           fastDirtyUs: fastDirtyUs, fastIdleUs: fastIdleUs, selUs: selUs, "
            "           typeMs: typeMs, htmlPullMs: htmlPullMs, htmlLen: htmlLen };"
            "})()"
        );
        m_editor->webView()->page()->runJavaScript(
            js,
            [guard](const QVariant &v) {
                if (!guard)
                    return;
                const QVariantMap m = v.toMap();
                if (!m.value(QStringLiteral("ok")).toBool()) {
                    listenLog("health", QStringLiteral("fail"));
                    QCoreApplication::quit();
                    return;
                }
                listenLog("bench_legacy_wc", QString::number(m.value(QStringLiteral("legacyWc")).toInt()));
                listenLog("bench_fast_wc", QString::number(m.value(QStringLiteral("fastWc")).toInt()));
                listenLog("bench_legacy_wc_us", QString::number(m.value(QStringLiteral("legacyUs")).toDouble(), 'f', 1));
                listenLog("bench_fast_wc_dirty_us", QString::number(m.value(QStringLiteral("fastDirtyUs")).toDouble(), 'f', 1));
                listenLog("bench_fast_wc_idle_us", QString::number(m.value(QStringLiteral("fastIdleUs")).toDouble(), 'f', 2));
                listenLog("bench_sel_font_us", QString::number(m.value(QStringLiteral("selUs")).toDouble(), 'f', 1));
                listenLog("bench_typing_50_ms", QString::number(m.value(QStringLiteral("typeMs")).toDouble(), 'f', 2));
                listenLog("bench_html_pull_ms", QString::number(m.value(QStringLiteral("htmlPullMs")).toDouble(), 'f', 2));
                listenLog("bench_html_bytes", QString::number(m.value(QStringLiteral("htmlLen")).toInt()));
                guard->m_editor->markClean();
                guard->m_listenQuitArmed = true;
                listenLog("health", QStringLiteral("ok"));
                QCoreApplication::quit();
            });
    });
}

void MonasteryFrame::runSelfTestMode()
{
    if (!m_editor || !m_editor->webView() || !m_editor->webView()->page()) {
        listenLog("health", QStringLiteral("fail"));
        QCoreApplication::quit();
        return;
    }
    QTimer::singleShot(120, this, [this, guard = QPointer<MonasteryFrame>(this)]() {
        if (!guard)
            return;
        bool allOk = true;
        auto check = [&](const char *name, bool cond) {
            listenLog(name, cond ? QStringLiteral("pass") : QStringLiteral("FAIL"));
            if (!cond)
                allOk = false;
        };

        // 1. Clean initial state & no dirty asterisk
        check("selftest_clean_initial", !documentIsDirtyFast() && !windowTitle().endsWith(QLatin1String(" *")));

        // 2. Never-clobber guard on empty / whitespace / severe truncation
        check("selftest_clobber_empty", wouldClobberManuscript(QStringLiteral("<p></p>")));
        check("selftest_clobber_nbsp", wouldClobberManuscript(QStringLiteral("<p>&nbsp;  &#160;</p>")));
        const QString bigDoc = QStringLiteral("<p>") + QString(400, QLatin1Char('A')) + QStringLiteral("</p>");
        m_editor->setHtml(bigDoc);
        m_editor->markClean();
        check("selftest_clobber_trunc", wouldClobberManuscript(QStringLiteral("<p>tiny</p>")));

        // 3. Test live editing, bold, list, checklist, dirty flag, undo, and markClean inside Chromium
        const QString js = QStringLiteral(
            "(function(){"
            "  const ed = document.getElementById('editor');"
            "  if (!ed) return { ok: false };"
            "  setContent('<p>Alpha Beta Gamma</p>');"
            "  const cleanAfterLoad = !window.monasteryDirty;"
            "  ed.focus();"
            "  const p = ed.querySelector('p');"
            "  const r = document.createRange();"
            "  r.selectNodeContents(p);"
            "  const s = window.getSelection();"
            "  s.removeAllRanges(); s.addRange(r);"
            "  execCommand('bold');"
            "  const dirtyAfterBold = !!window.monasteryDirty;"
            "  const hasBold = /<(b|strong)\\b/i.test(ed.innerHTML);"
            "  execCommand('undo');"
            "  const undoneBold = !/<(b|strong)\\b/i.test(ed.innerHTML);"
            "  r.selectNodeContents(ed.querySelector('p') || ed);"
            "  r.collapse(false);"
            "  s.removeAllRanges(); s.addRange(r);"
            "  execCommand('insertText', ' Delta');"
            "  const hasDelta = ed.innerText.indexOf('Delta') >= 0;"
            "  execCommand('undo');"
            "  const undoneDelta = ed.innerText.indexOf('Delta') < 0;"
            "  execCommand('insertUnorderedList');"
            "  const hasList = !!ed.querySelector('ul');"
            "  execCommand('undo');"
            "  const undoneList = !ed.querySelector('ul');"
            "  insertChecklist();"
            "  const hasChecklist = !!ed.querySelector('ul.checklist li.task input[type=checkbox]');"
            "  execCommand('undo');"
            "  const undoneChecklist = !ed.querySelector('ul.checklist');"
            "  setContent('<p>Foo bar foo <strong>FOO</strong></p>');"
            "  const f1 = findAndSelect('foo', false, false);"
            "  const r1 = replaceCurrent('foo', 'baz', false);"
            "  const afterR1 = ed.innerText;"
            "  execCommand('undo');"
            "  const undoR1 = ed.innerText.indexOf('baz') < 0;"
            "  const ra = replaceAllText('foo', 'qux', false);"
            "  const afterRA = ed.innerText;"
            "  const keepStrong = !!ed.querySelector('strong');"
            "  execCommand('undo');"
            "  const undoRA = ed.innerText.indexOf('qux') < 0 && ed.innerText.indexOf('Foo') >= 0;"
            "  setContent('<h1>Chapter foo Title</h1><p>First paragraph with foo inside.</p>"
            "<table><tbody><tr><th>Header foo</th><th>Value</th></tr><tr><td>Cell foo one</td><td>Cell two</td></tr></tbody></table>"
            "<ul class=\"checklist\"><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Task foo open</span></li>"
            "<li class=\"task done\"><input type=\"checkbox\" checked contenteditable=\"false\"><span>Task foo done</span></li></ul>"
            "<ul><li>Outer foo item<ul><li>Nested foo subitem</li></ul></li></ul>');"
            "  const topTagsBefore = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const origText = ed.innerText;"
            "  const raStruct = replaceAllText('foo', 'bar', false);"
            "  const topTagsAfter = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const structReplacedAll = (raStruct.replaced === 8) && (ed.innerText.indexOf('foo') < 0) && (ed.innerText.indexOf('bar') >= 0);"
            "  const nestedListIntact = !!ed.querySelector('ul li ul li');"
            "  const tableIntact = ed.querySelectorAll('table tr').length === 2;"
            "  const checklistIntact = ed.querySelectorAll('ul.checklist li.task input[type=checkbox]').length === 2;"
            "  execCommand('undo');"
            "  const topTagsUndo = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const undoStructOneStep = (ed.innerText === origText) && (topTagsUndo === topTagsBefore);"
            "  const mkMany = function(n) { const arr = []; for (let i = 0; i < n; i++) arr.push('<p>item foo ' + i + '</p>'); return arr.join(''); };"
            "  setContent(mkMany(1500));"
            "  const ra1500 = replaceAllText('foo', 'bar', false);"
            "  const ra1500ReplacedAll = (ra1500.replaced === 1500) && (ed.textContent.indexOf('foo') < 0);"
            "  execCommand('undo');"
            "  const ra1500UndoneAll = (ed.textContent.indexOf('bar') < 0) && (ed.textContent.indexOf('foo') >= 0);"
            "  setContent(mkMany(2500));"
            "  const t2500Start = performance.now();"
            "  const ra2500 = replaceAllText('foo', 'baz', false);"
            "  const ra2500Ms = performance.now() - t2500Start;"
            "  const ra2500ReplacedAll = (ra2500.replaced === 2500) && (ed.textContent.indexOf('foo') < 0);"
            "  execCommand('undo');"
            "  const ra2500UndoneAll = (ed.textContent.indexOf('baz') < 0) && (ed.textContent.indexOf('foo') >= 0);"
            "  setContent('<p>one foo two foo three foo</p>');"
            "  const raLater = replaceAllText('foo', 'zap', false);"
            "  const pLater = ed.querySelector('p');"
            "  const rLater = document.createRange(); rLater.selectNodeContents(pLater); rLater.collapse(false);"
            "  s.removeAllRanges(); s.addRange(rLater);"
            "  execCommand('insertText', ' TAIL');"
            "  execCommand('undo');"
            "  const afterUndoTail = (ed.textContent.indexOf('TAIL') < 0) && (ed.textContent.indexOf('zap') >= 0);"
            "  execCommand('undo');"
            "  const afterUndoGroupPostEdit = (ed.textContent.indexOf('zap') < 0) && (ed.textContent.indexOf('foo') >= 0);"
            "  setContent('<p>First foo</p><p>Second foo here</p>');"
            "  const p2Text = ed.children[1].firstChild;"
            "  const caretR = document.createRange(); caretR.setStart(p2Text, 5); caretR.collapse(true);"
            "  s.removeAllRanges(); s.addRange(caretR);"
            "  replaceAllText('foo', 'bar', false);"
            "  execCommand('undo');"
            "  const sAfterUndo = window.getSelection();"
            "  const rAfterUndo = (sAfterUndo && sAfterUndo.rangeCount > 0) ? sAfterUndo.getRangeAt(0) : null;"
            "  const caretRestoredUndo = !!(rAfterUndo && rAfterUndo.startContainer === ed.children[1].firstChild && rAfterUndo.startOffset === 5);"
            "  execCommand('redo');"
            "  const sAfterRedo = window.getSelection();"
            "  const rAfterRedo = (sAfterRedo && sAfterRedo.rangeCount > 0) ? sAfterRedo.getRangeAt(0) : null;"
            "  const caretRestoredRedo = !!(rAfterRedo && ed.children[1].contains(rAfterRedo.startContainer) && rAfterRedo.startOffset === 5);"
            "  setContent('<p>foo </p>');"
            "  const pPre = ed.querySelector('p');"
            "  const rPre = document.createRange(); rPre.selectNodeContents(pPre); rPre.collapse(false);"
            "  s.removeAllRanges(); s.addRange(rPre);"
            "  execCommand('insertText', 'AA');"
            "  replaceAllText('foo', 'bar', false);"
            "  execCommand('undo');"
            "  const preUndo1 = ed.textContent.indexOf('foo') >= 0 && ed.textContent.indexOf('AA') >= 0;"
            "  execCommand('undo');"
            "  const preUndo2 = ed.textContent.indexOf('foo') >= 0 && ed.textContent.indexOf('AA') < 0;"
            "  setContent('<p>foo </p>');"
            "  replaceAllText('foo', 'bar', false);"
            "  const pPost = ed.querySelector('p');"
            "  const rPost = document.createRange(); rPost.selectNodeContents(pPost); rPost.collapse(false);"
            "  s.removeAllRanges(); s.addRange(rPost);"
            "  execCommand('insertText', 'BB');"
            "  execCommand('undo');"
            "  execCommand('undo');"
            "  const postAtOrig = ed.textContent.indexOf('foo') >= 0 && ed.textContent.indexOf('BB') < 0;"
            "  execCommand('redo');"
            "  execCommand('redo');"
            "  const postRedoBoth = ed.textContent.indexOf('bar') >= 0 && ed.textContent.indexOf('BB') >= 0;"
            "  setContent('<p>foo</p><ul class=\"checklist\"><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Task</span></li></ul>');"
            "  replaceAllText('foo', 'bar', false);"
            "  const cbox = ed.querySelector('input[type=checkbox]');"
            "  cbox.click();"
            "  const chkNativeZero = (getUndoHistoryStats().undoDepth === 2);"
            "  execCommand('undo');"
            "  const chkTickUndone = ed.querySelector('p').textContent === 'bar' && !ed.querySelector('input[type=checkbox]').checked;"
            "  execCommand('undo');"
            "  const chkUndoClean = chkTickUndone && ed.querySelector('p').textContent === 'foo';"
            "  const bigChunk = '<p>' + 'alpha '.repeat(50000) + 'TOKEN_A</p>';"
            "  setContent(bigChunk);"
            "  for (let bi = 0; bi < 35; bi++) {"
            "    if (bi % 2 === 0) replaceAllText('TOKEN_A', 'TOKEN_B', true);"
            "    else replaceAllText('TOKEN_B', 'TOKEN_A', true);"
            "  }"
            "  const memStats = (typeof getUndoHistoryStats === 'function') ? getUndoHistoryStats() : null;"
            "  execCommand('undo');"
            "  const memUndoWorks = ed.textContent.indexOf('TOKEN_A') >= 0;"
            "  setContent('<p>hello <b>world</b> again</p>');"
            "  const crossFind = findAndSelect('hello world', false, false);"
            "  const crossRep = replaceCurrent('hello world', 'greetings', false);"
            "  const crossAfter = ed.innerText;"
            "  execCommand('undo');"
            "  const crossUndo = ed.innerText.indexOf('hello world') >= 0;"
            "  setContent('<p>alpha</p><p>beta</p>');"
            "  const crossParaFind = findAndSelect('alpha beta', false, false);"
            "  setContent('<p>foo\\u00a0bar and foo\\u00a0 bar</p>');"
            "  const nbspSingleFind = findAndSelect('foo bar', false, false);"
            "  const nbspDoubleFind = findAndSelect('foo  bar', false, false);"
            "  setContent('<p>one two</p><p>three four</p><p>five</p>');"
            "  const ws1RA = replaceAllText(' ', '_', false);"
            "  const ws1Tags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const ws1Texts = Array.from(ed.children).map(function(el){ return el.textContent; }).join('|');"
            "  setContent('<p>one two</p><p>three four</p><p>five</p>');"
            "  const ws1RC1 = replaceCurrent(' ', '_', false);"
            "  const ws1RC2 = replaceCurrent(' ', '_', false);"
            "  const ws1RC3 = replaceCurrent(' ', '_', false);"
            "  const ws1RCTexts = Array.from(ed.children).map(function(el){ return el.textContent; }).join('|');"
            "  setContent('<p>a  b</p><p>c </p><p> d</p><p>e\\u00a0 f</p>');"
            "  const ws2RA = replaceAllText('  ', '_', false);"
            "  const ws2Tags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const ws2Texts = Array.from(ed.children).map(function(el){ return el.textContent; }).join('|');"
            "  setContent('<p>the</p><p>the cat</p><table><tbody><tr><td>the</td><td>the dog</td></tr></tbody></table>');"
            "  const wsTheRA = replaceAllText('the ', 'a ', false);"
            "  const wsTheTags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const wsTheTexts = [ed.children[0].textContent, ed.children[1].textContent,"
            "                      ed.querySelectorAll('td')[0].textContent, ed.querySelectorAll('td')[1].textContent].join('|');"
            "  setContent('<p>\\u0130foo and \\u0130FOO</p>');"
            "  const dottedFind = findAndSelect('foo', false, false);"
            "  const dottedRA = replaceAllText('foo', 'bar', false);"
            "  const dottedAfter = ed.innerText.trim();"
            "  execCommand('undo');"
            "  const dottedUndo = ed.innerText.trim();"
            "  setContent('<p>Table test</p>');"
            "  insertTable(3, 2, true);"
            "  const tbl = ed.querySelector('table');"
            "  const tRows0 = tbl ? tbl.rows.length : 0;"
            "  const tCols0 = (tbl && tbl.rows[0]) ? tbl.rows[0].cells.length : 0;"
            "  const tHasTh = !!(tbl && tbl.querySelector('th'));"
            "  let tRows1 = 0, tCols1 = 0, tRows2 = 0, tCols2 = 0, tDeleted = false;"
            "  if (tbl && tbl.rows[1] && tbl.rows[1].cells[0]) {"
            "    _focusCell(tbl.rows[1].cells[0]);"
            "    tableOp('addRowBelow');"
            "    let curT = ed.querySelector('table');"
            "    tRows1 = curT ? curT.rows.length : 0;"
            "    tableOp('addColRight');"
            "    curT = ed.querySelector('table');"
            "    tCols1 = (curT && curT.rows[1]) ? curT.rows[1].cells.length : 0;"
            "    tableOp('deleteRow');"
            "    curT = ed.querySelector('table');"
            "    tRows2 = curT ? curT.rows.length : 0;"
            "    if (curT && curT.rows[1] && curT.rows[1].cells[0]) _focusCell(curT.rows[1].cells[0]);"
            "    tableOp('deleteCol');"
            "    curT = ed.querySelector('table');"
            "    tCols2 = (curT && curT.rows[1]) ? curT.rows[1].cells.length : 0;"
            "    tableOp('deleteTable');"
            "    tDeleted = !ed.querySelector('table');"
            "  }"
            "  setContent('<p>UndoTable</p><table><tbody><tr><th colspan=\"2\">Merged</th><th>C</th></tr><tr><td>A1</td></tr><tr><td>A2</td><td>B2</td><td>C2</td></tr></tbody></table><p>End</p>');"
            "  const gTbl = ed.querySelector('table');"
            "  let tUndoRow = false, tUndoDelTable = false, tGridColspan = false, tGridUndo = false;"
            "  if (gTbl) {"
            "    _focusCell(gTbl.rows[2].cells[1]);"
            "    tableOp('addRowBelow');"
            "    const afterAddRow = ed.querySelector('table') ? ed.querySelector('table').rows.length : 0;"
            "    execCommand('undo');"
            "    tUndoRow = (afterAddRow === 4) && (ed.querySelector('table') && ed.querySelector('table').rows.length === 3);"
            "    const t2 = ed.querySelector('table');"
            "    if (t2 && t2.rows[2] && t2.rows[2].cells[1]) {"
            "      _focusCell(t2.rows[2].cells[1]);"
            "      tableOp('deleteCol');"
            "      const tDel = ed.querySelector('table');"
            "      const mergedSpan = (tDel && tDel.rows[0] && tDel.rows[0].cells[0]) ? tDel.rows[0].cells[0].colSpan : -1;"
            "      const raggedKept = (tDel && tDel.rows[1] && tDel.rows[1].cells.length === 1 && tDel.rows[1].cells[0].textContent.trim() === 'A1');"
            "      const row2Cells = (tDel && tDel.rows[2]) ? Array.from(tDel.rows[2].cells).map(function(c){ return c.textContent.trim(); }).join(',') : '';"
            "      tGridColspan = (mergedSpan === 1) && raggedKept && (row2Cells === 'A2,C2');"
            "      execCommand('undo');"
            "      const tRest = ed.querySelector('table');"
            "      tGridUndo = !!(tRest && tRest.rows[0].cells[0].colSpan === 2 && tRest.rows[2].cells.length === 3);"
            "      if (tRest && tRest.rows[2] && tRest.rows[2].cells[0]) {"
            "        _focusCell(tRest.rows[2].cells[0]);"
            "        tableOp('deleteTable');"
            "        const gone = !ed.querySelector('table');"
            "        execCommand('undo');"
            "        tUndoDelTable = gone && !!ed.querySelector('table');"
            "      }"
            "    }"
            "  }"
            "  setContent('<table style=\"border: 2px solid rgb(128, 0, 0); width: 80%;\"><tbody><tr>"
            "<td><ul class=\"checklist\"><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Cell task</span></li></ul></td>"
            "<td>Right</td></tr></tbody></table>');"
            "  const stTbl = ed.querySelector('table');"
            "  let tKeepStyleSpan = false, tDelNoBareBr = false, tDelUndoStyleSpan = false;"
            "  if (stTbl && stTbl.rows[0] && stTbl.rows[0].cells[1]) {"
            "    _focusCell(stTbl.rows[0].cells[1]);"
            "    tableOp('addRowBelow');"
            "    const stAfter = ed.querySelector('table');"
            "    const hasStyle = !!(stAfter && (stAfter.getAttribute('style') || '').indexOf('80%') >= 0);"
            "    const hasCellSpan = !!(stAfter && stAfter.querySelector('li.task span') && stAfter.querySelector('li.task span').textContent === 'Cell task');"
            "    tKeepStyleSpan = hasStyle && hasCellSpan;"
            "    if (stAfter && stAfter.rows[0] && stAfter.rows[0].cells[1]) {"
            "      _focusCell(stAfter.rows[0].cells[1]);"
            "      tableOp('deleteTable');"
            "      const hasBareBr = Array.from(ed.childNodes).some(function(n){ return n.nodeType === 1 && n.tagName === 'BR'; });"
            "      tDelNoBareBr = !ed.querySelector('table') && !hasBareBr && !!ed.querySelector('p');"
            "      execCommand('undo');"
            "      const stRest = ed.querySelector('table');"
            "      tDelUndoStyleSpan = !!(stRest && (stRest.getAttribute('style') || '').indexOf('80%') >= 0 && stRest.querySelector('li.task span'));"
            "    }"
            "  }"
            "  setContent('<p>Heading Sample Words</p>');"
            "  const wcBefore = getWordCount();"
            "  const hp = ed.querySelector('p');"
            "  const hr = document.createRange(); hr.selectNodeContents(hp); hr.collapse(true);"
            "  const hs = window.getSelection(); hs.removeAllRanges(); hs.addRange(hr);"
            "  applyBlockStyle('h1');"
            "  const styleH1 = !!ed.querySelector('h1') && getSelectionBlockTag() === 'h1' && getWordCount() === wcBefore;"
            "  applyBlockStyle('h2');"
            "  const styleH2 = !!ed.querySelector('h2') && getSelectionBlockTag() === 'h2' && getWordCount() === wcBefore;"
            "  applyBlockStyle('h3');"
            "  const styleH3 = !!ed.querySelector('h3') && getSelectionBlockTag() === 'h3' && getWordCount() === wcBefore;"
            "  applyBlockStyle('p');"
            "  const styleP = !!ed.querySelector('p') && getSelectionBlockTag() === 'p' && getWordCount() === wcBefore;"
            "  setContent('<ul><li>Item one</li><li>Item two</li></ul>');"
            "  const li1 = ed.querySelector('li');"
            "  const lr = document.createRange(); lr.selectNodeContents(li1); lr.collapse(true);"
            "  const ls = window.getSelection(); ls.removeAllRanges(); ls.addRange(lr);"
            "  const liStyleRes = applyBlockStyle('h1');"
            "  const liNoHeading = !liStyleRes && !ed.querySelector('h1') && ed.querySelectorAll('ul').length === 1 && ed.querySelectorAll('li').length === 2;"
            "  setContent('<ul class=\"checklist\"><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Task A</span></li></ul>');"
            "  const tsp = ed.querySelector('li.task span');"
            "  const cr = document.createRange(); cr.selectNodeContents(tsp); cr.collapse(true);"
            "  ls.removeAllRanges(); ls.addRange(cr);"
            "  const chkStyleRes = applyBlockStyle('h2');"
            "  const chkNoHeading = !chkStyleRes && !ed.querySelector('h2') && ed.querySelectorAll('ul.checklist li.task input[type=checkbox]').length === 1;"
            "  setContent('<p>Intro</p><ul><li>Bullet</li></ul><table><tbody><tr><td>Cell</td></tr></tbody></table><p>Outro</p>');"
            "  const saRange = document.createRange(); saRange.selectNodeContents(ed);"
            "  ls.removeAllRanges(); ls.addRange(saRange);"
            "  const saApplied = applyBlockStyle('h1');"
            "  const saTags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const saNoNestedList = !ed.querySelector('h1 ul') && !ed.querySelector('h1 table');"
            "  execCommand('undo');"
            "  const saUndoTags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  setContent('<p>First</p><p>Second</p><p>Third</p>');"
            "  const p3Range = document.createRange(); p3Range.selectNodeContents(ed);"
            "  ls.removeAllRanges(); ls.addRange(p3Range);"
            "  const p3Applied = applyBlockStyle('h2');"
            "  const p3Tags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const p3NoBr = !ed.querySelector('h2 br');"
            "  execCommand('undo');"
            "  const p3UndoTags = Array.from(ed.children).map(function(el){ return el.tagName; }).join(',');"
            "  const bigWords = 'the quick brown fox jumps over a lazy dog while monks copy manuscripts by candle light and'.split(' ');"
            "  let bigHtml = ''; let bigI = 0;"
            "  while (bigHtml.length < 3 * 1024 * 1024) { let para = ''; for (let w = 0; w < 60; w++) para += bigWords[(bigI * 7 + w) % bigWords.length] + ' '; bigHtml += (bigI % 40 === 0 ? '<h2>Chapter ' + bigI + '</h2>' : '') + '<p>' + para + 'para' + bigI + '.</p>'; bigI++; }"
            "  setContent(bigHtml);"
            "  const bigOrig = ed.innerHTML;"
            "  const caretAt = function(el, off) { const tn = el.firstChild; const rr = document.createRange(); rr.setStart(tn, Math.min(off, tn.nodeValue.length)); rr.collapse(true); s.removeAllRanges(); s.addRange(rr); };"
            "  for (let di = 0; di < 12; di++) { caretAt(ed.children[300 + di * 400], 4); execCommand('insertText', 'D' + di + ' '); }"
            "  const bigRaD = replaceAllText('lazy', 'sleepy', false);"
            "  const bigFinal = ed.innerHTML;"
            "  const bigDepthStats = getUndoHistoryStats();"
            "  for (let di = 0; di < 13; di++) execCommand('undo');"
            "  const bigUndoAllExact = ed.innerHTML === bigOrig;"
            "  for (let di = 0; di < 13; di++) execCommand('redo');"
            "  const bigRedoAllExact = ed.innerHTML === bigFinal;"
            "  setContent(bigHtml);"
            "  caretAt(ed.children[500], 5);"
            "  const bigKeyTimes = []; const bigBareTimes = [];"
            "  for (let ki = 0; ki < 40; ki++) {"
            "    const kt = performance.now();"
            "    ed.dispatchEvent(new InputEvent('beforeinput', { bubbles: true, cancelable: true, inputType: 'insertText', data: 'k' }));"
            "    document.execCommand('insertText', false, 'k');"
            "    bigKeyTimes.push(performance.now() - kt);"
            "  }"
            "  window._inExecCmd = true;"
            "  for (let ki = 0; ki < 40; ki++) { const kt = performance.now(); document.execCommand('insertText', false, 'b'); bigBareTimes.push(performance.now() - kt); }"
            "  window._inExecCmd = false;"
            "  bigKeyTimes.sort(function(a, b) { return a - b; }); bigBareTimes.sort(function(a, b) { return a - b; });"
            "  const bigKeyMedian = bigKeyTimes[20]; const bigBareMedian = bigBareTimes[20];"
            "  setContent(bigHtml);"
            "  caretAt(ed.children[500], 5);"
            "  for (let ki = 0; ki < 30; ki++) { ed.dispatchEvent(new InputEvent('beforeinput', { bubbles: true, cancelable: true, inputType: 'insertText', data: 'q' })); document.execCommand('insertText', false, 'q'); }"
            "  const bigTypedHasRun = ed.textContent.indexOf('q'.repeat(30)) >= 0;"
            "  const bigTypeDepth = getUndoHistoryStats().undoDepth;"
            "  execCommand('undo');"
            "  const bigTypeUndoExact = ed.innerHTML === bigOrig;"
            "  setContent(bigHtml);"
            "  const bigRaDepth0 = getUndoHistoryStats().undoDepth;"
            "  const bigRaStart = performance.now();"
            "  const bigRa = replaceAllText('lazy', 'sleepy', false);"
            "  const bigRaMs = performance.now() - bigRaStart;"
            "  const bigRaOneStep = getUndoHistoryStats().undoDepth === bigRaDepth0 + 1;"
            "  const bigRaAll = bigRa.replaced > 30000 && ed.textContent.indexOf('lazy') < 0;"
            "  execCommand('undo');"
            "  const bigRaUndoExact = ed.innerHTML === bigOrig;"
            "  setContent('<p></p>');"
            "  const tickHtml = '<p>foo</p><ul class=\"checklist\"><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>One</span></li><li class=\"task\"><input type=\"checkbox\" contenteditable=\"false\"><span>Two</span></li></ul><p>tail</p>';"
            "  setContent(tickHtml);"
            "  const tk0 = ed.innerHTML;"
            "  ed.querySelectorAll('input[type=checkbox]')[0].click();"
            "  const tk1 = ed.innerHTML;"
            "  const tkDepth = getUndoHistoryStats().undoDepth;"
            "  execCommand('undo');"
            "  const tkUndoExact = (ed.innerHTML === tk0) && !ed.querySelectorAll('input[type=checkbox]')[0].checked;"
            "  execCommand('redo');"
            "  const tkRedoExact = (ed.innerHTML === tk1) && ed.querySelectorAll('input[type=checkbox]')[0].checked;"
            "  ed.querySelectorAll('input[type=checkbox]')[1].click();"
            "  const tk2 = ed.innerHTML;"
            "  const tkTwoDepth = getUndoHistoryStats().undoDepth;"
            "  caretAt(ed.children[0], 1);"
            "  ed.dispatchEvent(new InputEvent('beforeinput', { bubbles: true, cancelable: true, inputType: 'insertText', data: 'Q' }));"
            "  document.execCommand('insertText', false, 'Q');"
            "  const tk3 = ed.innerHTML;"
            "  execCommand('undo'); const tkMixU1 = ed.innerHTML === tk2;"
            "  execCommand('undo'); const tkMixU2 = ed.innerHTML === tk1;"
            "  execCommand('undo'); const tkMixU3 = ed.innerHTML === tk0;"
            "  execCommand('redo'); execCommand('redo'); execCommand('redo');"
            "  const tkMixRedo = ed.innerHTML === tk3;"
            "  const midHtml = bigHtml.slice(0, bigHtml.indexOf('</p>', 1024 * 1024) + 4);"
            "  setContent(midHtml);"
            "  const pgOrig = ed.innerHTML;"
            "  const selTop = function(i) { const rr = document.createRange(); rr.selectNodeContents(ed.children[i]); s.removeAllRanges(); s.addRange(rr); };"
            "  selTop(100); const pgB0 = performance.now(); execCommand('bold'); const pgBoldMs = performance.now() - pgB0;"
            "  const pgLazy = !!(window._typingRun && window._typingRun.step);"
            "  const pgStatsEarly = window._undoStates.length;"
            "  selTop(110); const pgF0 = performance.now(); applyFontSize(14); const pgFontMs = performance.now() - pgF0;"
            "  selTop(120); applyFontFamily('Courier New');"
            "  selTop(130); execCommand('italic');"
            "  const pgFinal = ed.innerHTML;"
            "  const pgDepth = getUndoHistoryStats().undoDepth;"
            "  const pgBytes = getUndoHistoryStats().totalBytes;"
            "  for (let pi = 0; pi < 4; pi++) execCommand('undo');"
            "  const pgUndoExact = ed.innerHTML === pgOrig;"
            "  for (let pi = 0; pi < 4; pi++) execCommand('redo');"
            "  const pgRedoExact = ed.innerHTML === pgFinal;"
            "  const allR = document.createRange(); allR.selectNodeContents(ed); s.removeAllRanges(); s.addRange(allR);"
            "  const tsT0 = performance.now(); const tsN = topSelectionTargets().length; const tsMs = performance.now() - tsT0;"
            "  const tsAll = tsN === ed.children.length;"
            "  setContent('<p></p>');"
            "  setContent('<p>Input event probe</p>');"
            "  const cleanBeforeInput = !window.monasteryDirty;"
            "  const revBeforeInput = window._monasteryRev || 0;"
            "  ed.dispatchEvent(new KeyboardEvent('keyup', { key: 'ArrowRight', bubbles: true }));"
            "  const cleanAfterArrow = !window.monasteryDirty && (window._monasteryRev || 0) === revBeforeInput;"
            "  ed.dispatchEvent(new InputEvent('input', { bubbles: true, inputType: 'insertText', data: 'x' }));"
            "  const dirtyAfterInputEvent = !!window.monasteryDirty && (window._monasteryRev || 0) > revBeforeInput;"
            "  return { ok: true, cleanAfterLoad: cleanAfterLoad, dirtyAfterBold: dirtyAfterBold,"
            "           cleanBeforeInput: cleanBeforeInput, cleanAfterArrow: cleanAfterArrow, dirtyAfterInputEvent: dirtyAfterInputEvent,"
            "           hasBold: hasBold, undoneBold: undoneBold, hasDelta: hasDelta, undoneDelta: undoneDelta,"
            "           hasList: hasList, undoneList: undoneList, hasChecklist: hasChecklist, undoneChecklist: undoneChecklist,"
            "           findCount: f1.total, r1Replaced: r1.replaced, afterR1HasBaz: afterR1.indexOf('baz') >= 0,"
            "           undoR1: undoR1, raCount: ra.replaced, afterRAHasQux: afterRA.indexOf('qux') >= 0,"
            "           keepStrong: keepStrong, undoRA: undoRA,"
            "           topTagsBefore: topTagsBefore, topTagsAfter: topTagsAfter,"
            "           structReplacedAll: structReplacedAll, nestedListIntact: nestedListIntact,"
            "           tableIntact: tableIntact, checklistIntact: checklistIntact, undoStructOneStep: undoStructOneStep,"
            "           ra1500ReplacedAll: ra1500ReplacedAll, ra1500UndoneAll: ra1500UndoneAll,"
            "           ra2500ReplacedAll: ra2500ReplacedAll, ra2500UndoneAll: ra2500UndoneAll, ra2500Ms: ra2500Ms,"
            "           afterUndoTail: afterUndoTail, afterUndoGroupPostEdit: afterUndoGroupPostEdit,"
            "           caretRestoredUndo: caretRestoredUndo, caretRestoredRedo: caretRestoredRedo,"
            "           preUndo1: preUndo1, preUndo2: preUndo2, postAtOrig: postAtOrig, postRedoBoth: postRedoBoth,"
            "           chkNativeZero: chkNativeZero, chkUndoClean: chkUndoClean,"
            "           memDedup: !!(memStats && memStats.deduplicated),"
            "           memBytes: memStats ? memStats.totalBytes : 999999999,"
            "           memMaxBytes: memStats ? memStats.maxBytes : 0,"
            "           memUndoDepth: memStats ? memStats.undoDepth : 0,"
            "           memUndoWorks: memUndoWorks,"
            "           crossFindTotal: crossFind.total, crossRepCount: crossRep.replaced,"
            "           crossAfterHasGreetings: crossAfter.indexOf('greetings') >= 0, crossUndo: crossUndo,"
            "           crossParaTotal: crossParaFind.total,"
            "           nbspSingleTotal: nbspSingleFind.total, nbspDoubleTotal: nbspDoubleFind.total,"
            "           ws1Replaced: ws1RA.replaced, ws1Tags: ws1Tags, ws1Texts: ws1Texts,"
            "           ws1RC3Rep: ws1RC3.replaced, ws1RCTexts: ws1RCTexts,"
            "           ws2Replaced: ws2RA.replaced, ws2Tags: ws2Tags, ws2Texts: ws2Texts,"
            "           wsTheReplaced: wsTheRA.replaced, wsTheTags: wsTheTags, wsTheTexts: wsTheTexts,"
            "           dottedFindTotal: dottedFind.total, dottedRACount: dottedRA.replaced,"
            "           dottedAfter: dottedAfter, dottedUndo: dottedUndo,"
            "           tRows0: tRows0, tCols0: tCols0, tHasTh: tHasTh, tRows1: tRows1, tCols1: tCols1,"
            "           tRows2: tRows2, tCols2: tCols2, tDeleted: tDeleted,"
            "           tUndoRow: tUndoRow, tUndoDelTable: tUndoDelTable, tGridColspan: tGridColspan, tGridUndo: tGridUndo,"
            "           tKeepStyleSpan: tKeepStyleSpan, tDelNoBareBr: tDelNoBareBr, tDelUndoStyleSpan: tDelUndoStyleSpan,"
            "           styleH1: styleH1, styleH2: styleH2, styleH3: styleH3, styleP: styleP,"
            "           liNoHeading: liNoHeading, chkNoHeading: chkNoHeading,"
            "           saApplied: saApplied, saTags: saTags, saNoNestedList: saNoNestedList, saUndoTags: saUndoTags,"
            "           p3Applied: p3Applied, p3Tags: p3Tags, p3NoBr: p3NoBr, p3UndoTags: p3UndoTags,"
            "           bigMB: bigOrig.length / 1048576, bigRaD: bigRaD.replaced, bigDepth: bigDepthStats.undoDepth,"
            "           bigDepthBytes: bigDepthStats.totalBytes, bigDepthMaxBytes: bigDepthStats.maxBytes,"
            "           bigUndoAllExact: bigUndoAllExact, bigRedoAllExact: bigRedoAllExact,"
            "           bigKeyMedian: bigKeyMedian, bigBareMedian: bigBareMedian, bigTypedHasRun: bigTypedHasRun,"
            "           bigTypeDepth: bigTypeDepth, bigTypeUndoExact: bigTypeUndoExact,"
            "           bigRaMs: bigRaMs, bigRaCount: bigRa.replaced, bigRaOneStep: bigRaOneStep, bigRaAll: bigRaAll,"
            "           bigRaUndoExact: bigRaUndoExact,"
            "           tkDepth: tkDepth, tkUndoExact: tkUndoExact, tkRedoExact: tkRedoExact, tkTwoDepth: tkTwoDepth,"
            "           tkMixU1: tkMixU1, tkMixU2: tkMixU2, tkMixU3: tkMixU3, tkMixRedo: tkMixRedo,"
            "           pgBoldMs: pgBoldMs, pgFontMs: pgFontMs, pgLazy: pgLazy, pgStatesEarly: pgStatsEarly, pgDepth: pgDepth,"
            "           pgBytes: pgBytes, pgUndoExact: pgUndoExact, pgRedoExact: pgRedoExact,"
            "           tsMs: tsMs, tsAll: tsAll };"
            "})()"
        );
        m_editor->webView()->page()->runJavaScript(
            js,
            [guard, allOk](const QVariant &v) {
                if (!guard)
                    return;
                bool ok = allOk;
                auto chk = [&](const char *name, bool cond) {
                    listenLog(name, cond ? QStringLiteral("pass") : QStringLiteral("FAIL"));
                    if (!cond)
                        ok = false;
                };
                // The page can be torn down (watchdog quit, window closing) while the script is
                // still running; Qt then delivers an invalid result. Never touch the widgets then.
                if (!v.isValid() || QCoreApplication::closingDown()) {
                    listenLog("selftest_js_result", QStringLiteral("none (page torn down or script timed out)"));
                    listenLog("selftest_js_ok", QStringLiteral("FAIL"));
                    return;
                }
                const QVariantMap m = v.toMap();
                chk("selftest_js_ok", m.value(QStringLiteral("ok")).toBool());
                chk("selftest_clean_after_load", m.value(QStringLiteral("cleanAfterLoad")).toBool());
                chk("selftest_dirty_after_bold", m.value(QStringLiteral("dirtyAfterBold")).toBool());
                chk("selftest_bold_applied", m.value(QStringLiteral("hasBold")).toBool());
                chk("selftest_undo_bold", m.value(QStringLiteral("undoneBold")).toBool());
                chk("selftest_text_inserted", m.value(QStringLiteral("hasDelta")).toBool());
                chk("selftest_undo_text", m.value(QStringLiteral("undoneDelta")).toBool());
                chk("selftest_list_applied", m.value(QStringLiteral("hasList")).toBool());
                chk("selftest_undo_list", m.value(QStringLiteral("undoneList")).toBool());
                chk("selftest_checklist_applied", m.value(QStringLiteral("hasChecklist")).toBool());
                chk("selftest_undo_checklist", m.value(QStringLiteral("undoneChecklist")).toBool());
                chk("selftest_find_count", m.value(QStringLiteral("findCount")).toInt() == 3);
                chk("selftest_replace_one", m.value(QStringLiteral("r1Replaced")).toInt() == 1
                                            && m.value(QStringLiteral("afterR1HasBaz")).toBool());
                chk("selftest_undo_replace_one", m.value(QStringLiteral("undoR1")).toBool());
                chk("selftest_replace_all", m.value(QStringLiteral("raCount")).toInt() == 3
                                            && m.value(QStringLiteral("afterRAHasQux")).toBool()
                                            && m.value(QStringLiteral("keepStrong")).toBool());
                chk("selftest_undo_replace_all", m.value(QStringLiteral("undoRA")).toBool());
                chk("selftest_replace_all_struct_tags",
                    m.value(QStringLiteral("topTagsBefore")).toString() == m.value(QStringLiteral("topTagsAfter")).toString()
                    && m.value(QStringLiteral("topTagsBefore")).toString() == QStringLiteral("H1,P,TABLE,UL,UL"));
                chk("selftest_replace_all_struct_content",
                    m.value(QStringLiteral("structReplacedAll")).toBool()
                    && m.value(QStringLiteral("nestedListIntact")).toBool()
                    && m.value(QStringLiteral("tableIntact")).toBool()
                    && m.value(QStringLiteral("checklistIntact")).toBool());
                chk("selftest_replace_all_struct_undo_one",
                    m.value(QStringLiteral("undoStructOneStep")).toBool());
                chk("selftest_replace_all_1500_undo",
                    m.value(QStringLiteral("ra1500ReplacedAll")).toBool()
                    && m.value(QStringLiteral("ra1500UndoneAll")).toBool());
                chk("selftest_replace_all_2500_undo_fast",
                    m.value(QStringLiteral("ra2500ReplacedAll")).toBool()
                    && m.value(QStringLiteral("ra2500UndoneAll")).toBool()
                    && m.value(QStringLiteral("ra2500Ms")).toDouble() < 500.0);
                chk("selftest_replace_all_undo_after_later_edit",
                    m.value(QStringLiteral("afterUndoTail")).toBool()
                    && m.value(QStringLiteral("afterUndoGroupPostEdit")).toBool());
                chk("selftest_snapshot_undo_preserves_caret",
                    m.value(QStringLiteral("caretRestoredUndo")).toBool()
                    && m.value(QStringLiteral("caretRestoredRedo")).toBool());
                chk("selftest_undo_coherent_before_replace_all",
                    m.value(QStringLiteral("preUndo1")).toBool()
                    && m.value(QStringLiteral("preUndo2")).toBool());
                chk("selftest_undo_redo_coherent_after_replace_all",
                    m.value(QStringLiteral("postAtOrig")).toBool()
                    && m.value(QStringLiteral("postRedoBoth")).toBool());
                chk("selftest_checkbox_click_no_corrupt_undo",
                    m.value(QStringLiteral("chkNativeZero")).toBool()
                    && m.value(QStringLiteral("chkUndoClean")).toBool());
                listenLog("selftest_big_doc_mb", QString::number(m.value(QStringLiteral("bigMB")).toDouble(), 'f', 2));
                listenLog("selftest_big_undo_depth", QString::number(m.value(QStringLiteral("bigDepth")).toInt()));
                listenLog("selftest_big_undo_bytes", QString::number(m.value(QStringLiteral("bigDepthBytes")).toLongLong()));
                listenLog("selftest_big_key_median_ms", QString::number(m.value(QStringLiteral("bigKeyMedian")).toDouble(), 'f', 2));
                listenLog("selftest_big_key_bare_median_ms", QString::number(m.value(QStringLiteral("bigBareMedian")).toDouble(), 'f', 2));
                listenLog("selftest_big_replace_all_ms", QString::number(m.value(QStringLiteral("bigRaMs")).toDouble(), 'f', 0));
                listenLog("selftest_big_replace_all_count", QString::number(m.value(QStringLiteral("bigRaCount")).toInt()));
                // 3 MB book: 13 steps (12 typing runs + a 33k-match Replace All) all
                // undo and redo exactly; the old 16 MB full-copy cap kept only 2.
                chk("selftest_big_doc_undo_depth_exact",
                    m.value(QStringLiteral("bigMB")).toDouble() >= 2.9
                    && m.value(QStringLiteral("bigDepth")).toInt() >= 13
                    && m.value(QStringLiteral("bigUndoAllExact")).toBool()
                    && m.value(QStringLiteral("bigRedoAllExact")).toBool()
                    && m.value(QStringLiteral("bigDepthBytes")).toLongLong() < 8LL * 1024 * 1024
                    && m.value(QStringLiteral("bigDepthBytes")).toLongLong() <= m.value(QStringLiteral("bigDepthMaxBytes")).toLongLong());
                // Typing on a 3 MB book: the undo hooks must add almost nothing on
                // top of the browser's own insert (was ~12 ms per key in 2.1.0). The 8 ms cap
                // assumes a desktop CPU; on slower machines (e.g. a 1 GHz laptop where Chromium's
                // bare insert alone is ~14 ms) the cap follows the bare insert plus 2 ms.
                chk("selftest_big_doc_typing_fast",
                    m.value(QStringLiteral("bigKeyMedian")).toDouble()
                        < qMax(8.0, m.value(QStringLiteral("bigBareMedian")).toDouble() + 2.0)
                    && m.value(QStringLiteral("bigKeyMedian")).toDouble() - m.value(QStringLiteral("bigBareMedian")).toDouble() < 2.0
                    && m.value(QStringLiteral("bigTypedHasRun")).toBool()
                    && m.value(QStringLiteral("bigTypeDepth")).toInt() == 1
                    && m.value(QStringLiteral("bigTypeUndoExact")).toBool());
                // Replace All of ~33k matches: one pass, one undo step (was 7-8 s).
                chk("selftest_big_doc_replace_all_fast_one_step",
                    m.value(QStringLiteral("bigRaAll")).toBool()
                    && m.value(QStringLiteral("bigRaOneStep")).toBool()
                    && m.value(QStringLiteral("bigRaUndoExact")).toBool()
                    && m.value(QStringLiteral("bigRaMs")).toDouble() < 2500.0);
                // A checkbox tick with nothing typed after it is its own exact undo step.
                chk("selftest_checkbox_tick_own_undo_step",
                    m.value(QStringLiteral("tkDepth")).toInt() == 1
                    && m.value(QStringLiteral("tkUndoExact")).toBool()
                    && m.value(QStringLiteral("tkRedoExact")).toBool()
                    && m.value(QStringLiteral("tkTwoDepth")).toInt() == 2
                    && m.value(QStringLiteral("tkMixU1")).toBool()
                    && m.value(QStringLiteral("tkMixU2")).toBool()
                    && m.value(QStringLiteral("tkMixU3")).toBool()
                    && m.value(QStringLiteral("tkMixRedo")).toBool());
                listenLog("selftest_programmatic_bold_ms", QString::number(m.value(QStringLiteral("pgBoldMs")).toDouble(), 'f', 1));
                listenLog("selftest_programmatic_fontsize_ms", QString::number(m.value(QStringLiteral("pgFontMs")).toDouble(), 'f', 1));
                listenLog("selftest_select_all_targets_ms", QString::number(m.value(QStringLiteral("tsMs")).toDouble(), 'f', 1));
                // Scripted edits (bold, font size, font family) are lazy single steps: nothing is
                // serialized when they run, undo/redo of 4 of them on a 3 MB book is byte-exact, and
                // finding the blocks a selection touches no longer scans the whole document.
                chk("selftest_programmatic_edits_lazy_exact",
                    m.value(QStringLiteral("pgLazy")).toBool()
                    && m.value(QStringLiteral("pgStatesEarly")).toInt() == 1
                    && m.value(QStringLiteral("pgDepth")).toInt() == 4
                    && m.value(QStringLiteral("pgUndoExact")).toBool()
                    && m.value(QStringLiteral("pgRedoExact")).toBool()
                    && m.value(QStringLiteral("pgBytes")).toLongLong() < 2LL * 1024 * 1024
                    && m.value(QStringLiteral("pgFontMs")).toDouble() < 70.0
                    && m.value(QStringLiteral("tsAll")).toBool()
                    && m.value(QStringLiteral("tsMs")).toDouble() < 40.0);
                chk("selftest_undo_memory_dedup_and_cap",
                    m.value(QStringLiteral("memDedup")).toBool()
                    && m.value(QStringLiteral("memMaxBytes")).toLongLong() > 0
                    && m.value(QStringLiteral("memBytes")).toLongLong() <= m.value(QStringLiteral("memMaxBytes")).toLongLong()
                    && m.value(QStringLiteral("memUndoDepth")).toInt() >= 1
                    && m.value(QStringLiteral("memUndoWorks")).toBool());
                {
                    bool ctxOk = (guard->m_editor->webView()->contextMenuPolicy() == Qt::CustomContextMenu);
                    std::unique_ptr<QMenu> ctxMenu(guard->m_editor->createEditorContextMenu());
                    if (ctxOk && ctxMenu) {
                        QAction *rawUndo = guard->m_editor->webView()->pageAction(QWebEnginePage::Undo);
                        QAction *rawRedo = guard->m_editor->webView()->pageAction(QWebEnginePage::Redo);
                        bool hasCustomUndo = false, hasCustomRedo = false, hasRaw = false;
                        for (QAction *a : ctxMenu->actions()) {
                            if ((rawUndo && a == rawUndo) || (rawRedo && a == rawRedo))
                                hasRaw = true;
                            if (a->objectName() == QLatin1String("monasteryContextUndo"))
                                hasCustomUndo = true;
                            if (a->objectName() == QLatin1String("monasteryContextRedo"))
                                hasCustomRedo = true;
                        }
                        ctxOk = hasCustomUndo && hasCustomRedo && !hasRaw;
                    } else {
                        ctxOk = false;
                    }
                    chk("selftest_context_menu_undo_redo", ctxOk);
                }
                chk("selftest_find_cross_node",
                    m.value(QStringLiteral("crossFindTotal")).toInt() == 1
                    && m.value(QStringLiteral("crossRepCount")).toInt() == 1
                    && m.value(QStringLiteral("crossAfterHasGreetings")).toBool()
                    && m.value(QStringLiteral("crossUndo")).toBool());
                chk("selftest_find_cross_para",
                    m.value(QStringLiteral("crossParaTotal")).toInt() == 1);
                chk("selftest_find_nbsp",
                    m.value(QStringLiteral("nbspSingleTotal")).toInt() == 2
                    && m.value(QStringLiteral("nbspDoubleTotal")).toInt() == 1);
                chk("selftest_replace_ws_single_space",
                    m.value(QStringLiteral("ws1Replaced")).toInt() == 2
                    && m.value(QStringLiteral("ws1Tags")).toString() == QStringLiteral("P,P,P")
                    && m.value(QStringLiteral("ws1Texts")).toString() == QStringLiteral("one_two|three_four|five")
                    && m.value(QStringLiteral("ws1RC3Rep")).toInt() == 0
                    && m.value(QStringLiteral("ws1RCTexts")).toString() == QStringLiteral("one_two|three_four|five"));
                chk("selftest_replace_ws_double_space",
                    m.value(QStringLiteral("ws2Replaced")).toInt() == 2
                    && m.value(QStringLiteral("ws2Tags")).toString() == QStringLiteral("P,P,P,P")
                    && m.value(QStringLiteral("ws2Texts")).toString() == QStringLiteral("a_b|c | d|e_f"));
                chk("selftest_replace_ws_trailing_space_blocks_tables",
                    m.value(QStringLiteral("wsTheReplaced")).toInt() == 2
                    && m.value(QStringLiteral("wsTheTags")).toString() == QStringLiteral("P,P,TABLE")
                    && m.value(QStringLiteral("wsTheTexts")).toString() == QStringLiteral("the|a cat|the|a dog"));
                chk("selftest_find_unicode_dotted_i",
                    m.value(QStringLiteral("dottedFindTotal")).toInt() == 2
                    && m.value(QStringLiteral("dottedRACount")).toInt() == 2
                    && m.value(QStringLiteral("dottedAfter")).toString() == QString::fromUtf8("\xC4\xB0" "bar and " "\xC4\xB0" "bar")
                    && m.value(QStringLiteral("dottedUndo")).toString() == QString::fromUtf8("\xC4\xB0" "foo and " "\xC4\xB0" "FOO"));
                chk("selftest_table_insert", m.value(QStringLiteral("tRows0")).toInt() == 3
                                             && m.value(QStringLiteral("tCols0")).toInt() == 2
                                             && m.value(QStringLiteral("tHasTh")).toBool());
                chk("selftest_table_add_ops", m.value(QStringLiteral("tRows1")).toInt() == 4
                                              && m.value(QStringLiteral("tCols1")).toInt() == 3);
                chk("selftest_table_del_ops", m.value(QStringLiteral("tRows2")).toInt() == 3
                                              && m.value(QStringLiteral("tCols2")).toInt() == 2
                                              && m.value(QStringLiteral("tDeleted")).toBool());
                chk("selftest_table_undo_ops", m.value(QStringLiteral("tUndoRow")).toBool()
                                               && m.value(QStringLiteral("tUndoDelTable")).toBool());
                chk("selftest_table_grid_colspan", m.value(QStringLiteral("tGridColspan")).toBool()
                                                   && m.value(QStringLiteral("tGridUndo")).toBool());
                chk("selftest_table_preserve_span_style_no_br",
                    m.value(QStringLiteral("tKeepStyleSpan")).toBool()
                    && m.value(QStringLiteral("tDelNoBareBr")).toBool()
                    && m.value(QStringLiteral("tDelUndoStyleSpan")).toBool());
                chk("selftest_styles_h1_h3_p", m.value(QStringLiteral("styleH1")).toBool()
                                               && m.value(QStringLiteral("styleH2")).toBool()
                                               && m.value(QStringLiteral("styleH3")).toBool()
                                               && m.value(QStringLiteral("styleP")).toBool());
                chk("selftest_styles_noop_in_lists", m.value(QStringLiteral("liNoHeading")).toBool()
                                                     && m.value(QStringLiteral("chkNoHeading")).toBool());
                chk("selftest_styles_select_all_skips_list_table",
                    m.value(QStringLiteral("saApplied")).toBool()
                    && m.value(QStringLiteral("saTags")).toString() == QStringLiteral("H1,UL,TABLE,H1")
                    && m.value(QStringLiteral("saNoNestedList")).toBool()
                    && m.value(QStringLiteral("saUndoTags")).toString() == QStringLiteral("P,UL,TABLE,P"));
                chk("selftest_styles_three_paragraphs_no_merge",
                    m.value(QStringLiteral("p3Applied")).toBool()
                    && m.value(QStringLiteral("p3Tags")).toString() == QStringLiteral("H2,H2,H2")
                    && m.value(QStringLiteral("p3NoBr")).toBool()
                    && m.value(QStringLiteral("p3UndoTags")).toString() == QStringLiteral("P,P,P"));
                chk("selftest_input_event_dirty", m.value(QStringLiteral("cleanBeforeInput")).toBool()
                                                  && m.value(QStringLiteral("cleanAfterArrow")).toBool()
                                                  && m.value(QStringLiteral("dirtyAfterInputEvent")).toBool());

                // Verify markDirty -> title '*', then markClean -> no '*'
                guard->m_editor->markDirty();
                guard->updateTitleBar();
                chk("selftest_title_dirty_star", guard->windowTitle().endsWith(QLatin1String(" *")));
                guard->m_editor->markClean();
                guard->updateTitleBar();
                chk("selftest_title_clean_no_star", !guard->windowTitle().endsWith(QLatin1String(" *")));

                // Verify named document persistDocument refuses clobbering truncation without overwriting existing file
                const QString tmpNamed = QDir::tempPath() + QStringLiteral("/monastery_noclobber_test.html");
                const QString origBody = QStringLiteral("<p>Precious manuscript paragraph that must never be clobbered.</p>");
                QString err;
                const bool seeded = DocumentIo::writeFromHtml(tmpNamed, origBody, &err);
                guard->m_currentFilePath = tmpNamed;
                const bool refusedTrunc = !guard->persistDocument(tmpNamed, QStringLiteral("<p>tiny</p>"), false);
                QFile rf(tmpNamed);
                QString after;
                if (rf.open(QIODevice::ReadOnly))
                    after = QString::fromUtf8(rf.readAll());
                QFile::remove(tmpNamed);
                chk("selftest_named_no_clobber", seeded && refusedTrunc && after == origBody);

                // End-to-end real InputEvent -> JS 'input' listener -> C++ pollEditorState() -> dirtyChanged -> title '*'
                guard->m_editor->markClean();
                guard->updateTitleBar();
                const bool cleanBeforeRealInput = !guard->m_editor->isDirty()
                                                  && !guard->windowTitle().endsWith(QLatin1String(" *"));
                guard->m_editor->webView()->page()->runJavaScript(QStringLiteral(
                    "(function(){ const ed = document.getElementById('editor');"
                    " if (ed) ed.dispatchEvent(new InputEvent('input', { bubbles: true, inputType: 'insertText', data: 'z' })); })()"));
                QTimer::singleShot(1900, guard, [guard, ok, cleanBeforeRealInput]() {
                    if (!guard)
                        return;
                    bool finalOk = ok;
                    const bool qtDirty = cleanBeforeRealInput
                                         && guard->m_editor->isDirty()
                                         && guard->windowTitle().endsWith(QLatin1String(" *"));
                    listenLog("selftest_input_event_qt_dirty", qtDirty ? QStringLiteral("pass") : QStringLiteral("FAIL"));
                    if (!qtDirty)
                        finalOk = false;
                    // Real keyboard path: Qt key events -> Chromium -> beforeinput/input.
                    // Typing is snapshotted lazily, so this proves real keys open a
                    // run (beforeinput fires) and that the run is one exact undo step.
                    guard->m_editor->webView()->page()->runJavaScript(QStringLiteral(
                        "(function(){ const ed = document.getElementById('editor');"
                        " setContent('<p>keys</p>'); window._selftestBi = 0;"
                        " if (!window._selftestBiHooked) { ed.addEventListener('beforeinput', function(){ window._selftestBi++; }); window._selftestBiHooked = true; }"
                        " ed.focus(); const r = document.createRange(); r.selectNodeContents(ed.firstChild); r.collapse(false);"
                        " const s = window.getSelection(); s.removeAllRanges(); s.addRange(r); return true; })()"),
                        [guard, finalOk](const QVariant &) {
                            if (!guard)
                                return;
                            QWidget *target = guard->m_editor->webView()->focusProxy();
                            if (!target)
                                target = guard->m_editor->webView();
                            target->setFocus();
                            const QString keys = QStringLiteral("abc");
                            for (const QChar ch : keys) {
                                const int code = Qt::Key_A + (ch.unicode() - 'a');
                                QKeyEvent press(QEvent::KeyPress, code, Qt::NoModifier, QString(ch));
                                QKeyEvent release(QEvent::KeyRelease, code, Qt::NoModifier, QString(ch));
                                QCoreApplication::sendEvent(target, &press);
                                QCoreApplication::sendEvent(target, &release);
                            }
                            QTimer::singleShot(900, guard, [guard, finalOk]() {
                                if (!guard)
                                    return;
                                guard->m_editor->webView()->page()->runJavaScript(QStringLiteral(
                                    "(function(){ const ed = document.getElementById('editor');"
                                    " const typed = ed.textContent; const bi = window._selftestBi || 0;"
                                    " const depth = getUndoHistoryStats().undoDepth;"
                                    " execCommand('undo'); const undone = ed.textContent;"
                                    " execCommand('redo'); const redone = ed.textContent;"
                                    " return { typed: typed, bi: bi, depth: depth, undone: undone, redone: redone }; })()"),
                                    [guard, finalOk](const QVariant &kv) {
                                        if (!guard)
                                            return;
                                        bool okAll = finalOk;
                                        const QVariantMap km = kv.toMap();
                                        const bool keysOk = km.value(QStringLiteral("typed")).toString() == QStringLiteral("keysabc")
                                            && km.value(QStringLiteral("bi")).toInt() >= 3
                                            && km.value(QStringLiteral("depth")).toInt() == 1
                                            && km.value(QStringLiteral("undone")).toString() == QStringLiteral("keys")
                                            && km.value(QStringLiteral("redone")).toString() == QStringLiteral("keysabc");
                                        listenLog("selftest_real_keys_typed", km.value(QStringLiteral("typed")).toString());
                                        listenLog("selftest_real_keys_lazy_undo_step", keysOk ? QStringLiteral("pass") : QStringLiteral("FAIL"));
                                        if (!keysOk)
                                            okAll = false;
                                        guard->m_listenQuitArmed = true;
                                        listenLog("health", okAll ? QStringLiteral("ok") : QStringLiteral("fail"));
                                        QCoreApplication::exit(okAll ? 0 : 1);
                                    });
                            });
                        });
                });
            });
    });
}

void MonasteryFrame::requestListenQuit()
{
    if (!listenModeEnabled() || m_listenQuitArmed)
        return;
    m_listenQuitArmed = true;
    QTimer::singleShot(800, qApp, []() {
        QCoreApplication::quit();
    });
}
