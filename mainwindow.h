/* mainwindow.h */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QTreeWidget>
#include <QWidget>
// ============================================================================
// PROGRESSIVE ADDITION: C/C++ REGEX SYNTAX HIGHLIGHTER CLASS DEFINITIONS
// ============================================================================
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QVector>

class LineNumberArea;

class CodeEditor : public QPlainTextEdit
{
	Q_OBJECT
public:
	CodeEditor(QWidget *parent = nullptr);
	void lineNumberAreaPaintEvent(QPaintEvent *event);
	int lineNumberAreaWidth();

protected:
	void resizeEvent(QResizeEvent *event) override;

private slots:
	void updateLineNumberAreaWidth(int newBlockCount);
	void highlightCurrentLine();
	void updateLineNumberArea(const QRect &rect, int dy);

private:
	QWidget *lineNumberArea;
};

class LineNumberArea : public QWidget
{
public:
	LineNumberArea(CodeEditor *editor) : QWidget(editor), codeEditor(editor) {}
	QSize sizeHint() const override { return QSize(codeEditor->lineNumberAreaWidth(), 0); }

protected:
	void paintEvent(QPaintEvent *event) override { codeEditor->lineNumberAreaPaintEvent(event); }

private:
	CodeEditor *codeEditor;
};

class MainWindow : public QMainWindow
{
	Q_OBJECT
public:
	MainWindow(QWidget *parent = nullptr);

private slots:
	void runDesktopAnalysis();
	void runEmbeddedBuild();
	void executeFlashTarget(); // NEW: Target hardware flash programmer executor slot

private:
	void populateMockSfrTree(); // Helper function to populate the SfrTree with register definitions

	CodeEditor *editor;
	QComboBox *styleSelector;
	
	QPushButton *desktopAnalyzeBtn;
	QPushButton *embeddedBuildBtn;
	QPushButton *flashHardwareBtn; // NEW: Flash programmer control widget pointer
	
	QTabWidget *tabsContainer;
	QTreeWidget *sfrTreeWidget;    // NEW: Special Function Register layout view panel
	
	QTextEdit *outputExplanation;
	QTextEdit *outputSyntax;
	QTextEdit *outputSuggestions;
	QTextEdit *outputDisassembly;
	QTextEdit *outputHexDump;
	QTextEdit *outputMemoryMap;
};



class CComplianceHighlighter : public QSyntaxHighlighter
{
	Q_OBJECT
public:
	CComplianceHighlighter(QTextDocument *parent = nullptr);

protected:
	void highlightBlock(const QString &text) override;

private:
	struct HighlightingRule {
		QRegularExpression pattern;
		QTextCharFormat format;
	};
	QVector<HighlightingRule> highlightingRules;

	QTextCharFormat keywordFormat;
	QTextCharFormat typeFormat;
	QTextCharFormat macroFormat;
	QTextCharFormat commentFormat;
	QTextCharFormat stringFormat;
};

#endif // MAINWINDOW_H
