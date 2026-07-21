/* mainwindow.h */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QComboBox>
#include <QWidget>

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
	void runDesktopAnalysis(); // NEW: Independent slot for the local C++ engine pipeline
	void runEmbeddedBuild();    // NEW: Dedicated slot handling the bare-metal firmware build pass

private:
	CodeEditor *editor;
	QComboBox *styleSelector;
	
	// FIXED: Split single button layout into two explicit workflow triggers
	QPushButton *desktopAnalyzeBtn;
	QPushButton *embeddedBuildBtn;
	
	QTabWidget *tabsContainer; // Tracking pointer to allow dynamic program-level tab selection
	QTextEdit *outputExplanation;
	QTextEdit *outputSyntax;
	QTextEdit *outputSuggestions;
	QTextEdit *outputDisassembly;
	QTextEdit *outputHexDump;
	QTextEdit *outputMemoryMap;
};

#endif // MAINWINDOW_H
