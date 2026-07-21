#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QCoreApplication>
#include <QTabWidget>
#include <QPainter>
#include <QTextBlock>

// ============================================================================
// SMART CODE EDITOR CUSTOM WIDGET IMPLEMENTATION CORE
// ============================================================================

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent)
{
	lineNumberArea = new LineNumberArea(this);

	connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
	connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
	connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);

	updateLineNumberAreaWidth(0);
	highlightCurrentLine();
}

int CodeEditor::lineNumberAreaWidth()
{
	int digits = 1;
	int max = qMax(1, blockCount());
	while (max >= 10) {
		max /= 10;
		digits++;
	}
	int space = 3 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
	return space;
}

void CodeEditor::updateLineNumberAreaWidth(int /* newBlockCount */)
{
	setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
	if (dy) {
		lineNumberArea->scroll(0, dy);
	} else {
		lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
	}

	if (rect.contains(viewport()->rect())) {
		updateLineNumberAreaWidth(0);
	}
}

void CodeEditor::resizeEvent(QResizeEvent *e)
{
	QPlainTextEdit::resizeEvent(e);
	QRect cr = contentsRect();
	lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::highlightCurrentLine()
{
	QList<QTextEdit::ExtraSelection> extraSelections;

	if (!isReadOnly()) {
		QTextEdit::ExtraSelection selection;
		QColor lineColor = QColor(Qt::yellow).lighter(160);
		selection.format.setBackground(lineColor);
		selection.format.setProperty(QTextFormat::FullWidthSelection, true);
		selection.cursor = textCursor();
		selection.cursor.clearSelection();
		extraSelections.append(selection);
	}
	setExtraSelections(extraSelections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
	QPainter painter(lineNumberArea);
	painter.fillRect(event->rect(), Qt::lightGray); // Sidebar background padding style

	QTextBlock block = firstVisibleBlock();
	int blockNumber = block.blockNumber();
	int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
	int bottom = top + qRound(blockBoundingRect(block).height());

	while (block.isValid() && top <= event->rect().bottom()) {
		if (block.isVisible() && bottom >= event->rect().top()) {
			QString number = QString::number(blockNumber + 1);
			painter.setPen(Qt::darkGray);
			painter.drawText(0, top, lineNumberArea->width() - 3, fontMetrics().height(),
			                 Qt::AlignRight, number);
		}

		block = block.next();
		top = bottom;
		bottom = top + qRound(blockBoundingRect(block).height());
		blockNumber++;
	}
}

// ============================================================================
// MAIN APPLICATION WORKBENCH WRAPPER
// ============================================================================

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
	QWidget *central = new QWidget();
	QVBoxLayout *layout = new QVBoxLayout();
	
	// NEW: Instantiating the Smart Code Editor with sidebar line numbers active natively
	editor = new CodeEditor();
	editor->setPlaceholderText("Write your C/C++ code here...");
	
	QHBoxLayout *styleLayout = new QHBoxLayout();
	QLabel *styleLabel = new QLabel("🎨 Select Code Compliance Style: ");
	styleSelector = new QComboBox();
	styleSelector->addItem("Linux Kernel");
	styleSelector->addItem("Google C++ Style");
	styleSelector->addItem("LLVM Style");
	styleLayout->addWidget(styleLabel);
	styleLayout->addWidget(styleSelector);
	styleLayout->addStretch();
	
	analyzeBtn = new QPushButton("Analyze with Mini LLM");
	
	QTabWidget *tabs = new QTabWidget();
	outputExplanation = new QTextEdit();
	outputExplanation->setReadOnly(true);
	outputSyntax = new QTextEdit();
	outputSyntax->setReadOnly(true);
	outputSuggestions = new QTextEdit();
	outputSuggestions->setReadOnly(true);
	
	tabs->addTab(outputExplanation, "📊 Code Knowledge");
	tabs->addTab(outputSyntax, "⚠️ Syntax Checker");
	tabs->addTab(outputSuggestions, "💡 Assistant Suggestions");
	
	layout->addWidget(editor, 3);
	layout->addLayout(styleLayout);
	layout->addWidget(analyzeBtn);
	layout->addWidget(tabs, 2);
	
	central->setLayout(layout);
	setCentralWidget(central);
	
	connect(analyzeBtn, &QPushButton::clicked, this, &MainWindow::runAnalysis);
}

void MainWindow::runAnalysis()
{
	QString rawCode = editor->toPlainText();
	if (rawCode.trimmed().isEmpty()) return;

	outputExplanation->setText("Analyzing token profiles...");
	outputSyntax->setText("Parsing tree nodes...");
	outputSuggestions->setText("Generating recommendations...");

	QString preFormatSnapshot = rawCode;
	bool codeWasFormatted = false;

	QString currentStyleName = styleSelector->currentText();
	QString formatStyleParam = "LLVM";

	if (currentStyleName == "Linux Kernel") {
		formatStyleParam = "{BasedOnStyle: LLVM, UseTab: Always, IndentWidth: 8, "
		                   "TabWidth: 8, BreakBeforeBraces: Linux, AllowShortBlocksOnASingleLine: false}";
	} else if (currentStyleName == "Google C++ Style") {
		formatStyleParam = "Google";
	} else if (currentStyleName == "LLVM Style") {
		formatStyleParam = "LLVM";
	}
	
	QProcess formatProcess;
	QString formatExe = "clang-format";
	QStringList formatArgs;
	formatArgs << "-style=" + formatStyleParam << "-assume-filename=main.cpp"; 
	
	formatProcess.start(formatExe, formatArgs);
	if (formatProcess.waitForStarted(1500)) {
		formatProcess.write(rawCode.toUtf8());
		formatProcess.closeWriteChannel();
		
		if (formatProcess.waitForFinished(1500)) {
			QString formattedCode = QString::fromUtf8(formatProcess.readAllStandardOutput());
			QString formatError = QString::fromUtf8(formatProcess.readAllStandardError());
			
			if (!formattedCode.isEmpty()) {
				if (formattedCode.trimmed() != preFormatSnapshot.trimmed()) {
					codeWasFormatted = true;
				}
				editor->setPlainText(formattedCode);
				rawCode = formattedCode; 
			} else if (!formatError.isEmpty()) {
				outputSyntax->setText("❌ Clang-Format Linter Error:\n" + formatError.trimmed());
				return;
			}
		}
	}

	QProcess analysisProcess;
	QString pythonExe = "python3";
	QString scriptPath = QCoreApplication::applicationDirPath() + "/llm_tutor.py";
	
	analysisProcess.start(pythonExe, QStringList() << scriptPath);
	if (!analysisProcess.waitForStarted(3000)) {
		outputExplanation->setText("❌ Failed to initiate Python script execution engine.");
		return;
	}
	
	analysisProcess.write(rawCode.toUtf8());
	analysisProcess.closeWriteChannel();
	
	if (!analysisProcess.waitForFinished(5000)) {
		outputExplanation->setText("❌ Analytical processing timeout error.");
		return;
	}
	
	QString stdoutData = QString::fromUtf8(analysisProcess.readAllStandardOutput());
	QString stderrData = QString::fromUtf8(analysisProcess.readAllStandardError());
	
	if (!stderrData.isEmpty()) {
		outputExplanation->setText("❌ Python Engine Runtime Trace Error:\n" + stderrData);
		return;
	}
	
	QStringList blocks = stdoutData.split("\n\n");
	QString explanationContent = "";
	QString syntaxContent = "";
	QString suggestionContent = "";

	for (const QString &block : blocks) {
		if (block.contains("=== FEATURES ===") || block.contains("=== FUNCTIONS ===") || block.contains("=== DATASET KNOWLEDGE ===")) {
			explanationContent += block + "\n\n";
		} else if (block.contains("=== SYNTAX CHECK ===")) {
			syntaxContent += block;
		} else if (block.contains("=== SUGGESTIONS ===")) {
			suggestionContent += block;
		}
	}

	if (codeWasFormatted) {
		QString formatBanner = QString("✨ <b>[SYSTEM NOTICE]:</b> Your source code layout has been automatically "
		                               "re-formatted to satisfy strict <b>%1</b> compliance standards!<br><br>")
		                               .arg(currentStyleName);
		explanationContent = formatBanner + explanationContent;
		suggestionContent = formatBanner + suggestionContent;
	}

	outputExplanation->setHtml(explanationContent.isEmpty() ? stdoutData : explanationContent.trimmed());
	outputSyntax->setText(syntaxContent.isEmpty() ? "✅ Passed validation." : syntaxContent.trimmed());
	outputSuggestions->setHtml(suggestionContent.isEmpty() ? "✅ Layout compliant." : suggestionContent.trimmed());
}
